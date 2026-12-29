// Photos of pages made pages, as the Android app makes them (its PageFinder,
// PageCleaner and Dewarper, in C++):
//
// - the page found on the photo (the largest bright part against a darker
//   table, a convex quadrilateral along its edges) and drawn square on at
//   its true proportions (the camera's focal length from the corners, Zhang
//   and He, "Whiteboard scanning and image enhancement", 2007);
// - cleaned to black text on white paper: divided by the paper's own
//   brightness (the brightest near each point, smoothed), then one Otsu
//   threshold, for Cuneiform's threshold is made for evenly lit scans;
// - its text lines straightened where they curve (a book's spine, a bottle,
//   waves): each band of columns has its own shift, fitted down the page to
//   the lines near each height; kept only if the lines come out straighter;
// - widened where its letters are pressed together (a bottle's sides, the
//   spine), by how close the strokes are along the lines.
//
// And from a JPEG's EXIF: whether a camera took it, and how it is turned.
#include "rdoc_own.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>

namespace rdoc {

namespace {

const int kMaxSide = 6000;	// Cuneiform's coordinates are 16 bit
typedef std::vector<uint8_t> Grey;

// ------------------------------------------------------------------ EXIF

// IFD0 of the JPEG's EXIF: calls 'tag' with each entry (tag, type, count,
// the value or offset field, and the TIFF data to read it from).
template <class F>
bool ForExifTags(const Bytes &jpeg, F tag)
{
	size_t p = 2;
	if (jpeg.size() < 4 || jpeg[0] != 0xFF || jpeg[1] != 0xD8)
		return false;
	while (p + 4 <= jpeg.size() && jpeg[p] == 0xFF) {
		int marker = jpeg[p + 1];
		size_t len = (size_t)jpeg[p + 2] << 8 | jpeg[p + 3];
		if (marker == 0xDA || marker == 0xD9)
			break;
		if (marker == 0xE1 && len >= 16 && p + 2 + len <= jpeg.size() && memcmp(&jpeg[p + 4], "Exif\0\0", 6) == 0) {
			const uint8_t *t = &jpeg[p + 10];
			size_t n = len - 8;
			bool le = t[0] == 'I';
			auto u16 = [&](size_t at) -> uint32_t { return at + 2 > n ? 0 : le ? t[at] | t[at + 1] << 8 : t[at] << 8 | t[at + 1]; };
			auto u32 = [&](size_t at) -> uint32_t {
				return at + 4 > n ? 0 : le ? (uint32_t)t[at] | t[at + 1] << 8 | t[at + 2] << 16 | (uint32_t)t[at + 3] << 24
					: (uint32_t)t[at] << 24 | t[at + 1] << 16 | t[at + 2] << 8 | t[at + 3];
			};
			size_t ifd = u32(4);
			uint32_t count = u16(ifd);
			for (uint32_t i = 0; i < count && ifd + 2 + 12 * (i + 1) <= n; i++) {
				size_t e = ifd + 2 + 12 * i;
				tag(u16(e), u16(e + 2), u32(e + 4), e + 8, t, n, u16, u32);
			}
			return true;
		}
		p += 2 + len;
	}
	return false;
}

// ------------------------------------------------------------------ page

int Otsu(const int *hist)
{
	long long total = 0, sum = 0;
	for (int i = 0; i < 256; i++) {
		total += hist[i];
		sum += (long long)i * hist[i];
	}
	long long below = 0, sumBelow = 0;
	double best = -1;
	int threshold = 127;
	for (int t = 0; t < 255; t++) {
		below += hist[t];
		sumBelow += (long long)t * hist[t];
		long long above = total - below;
		if (below == 0 || above == 0)
			continue;
		double mb = (double)sumBelow / below, ma = (double)(sum - sumBelow) / above;
		double between = (double)below * above * (mb - ma) * (mb - ma);
		if (between > best) {
			best = between;
			threshold = t;
		}
	}
	return threshold;
}

std::vector<int> Blur3(const std::vector<int> &a, int w, int h)
{
	std::vector<int> out(a.size());
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			int s = 0, n = 0;
			for (int dy = -1; dy <= 1; dy++)
				for (int dx = -1; dx <= 1; dx++) {
					int xx = x + dx, yy = y + dy;
					if (xx < 0 || yy < 0 || xx >= w || yy >= h)
						continue;
					s += a[yy * w + xx];
					n++;
				}
			out[y * w + x] = s / n;
		}
	return out;
}

bool IsOutside(double x, double y, const std::vector<char> &outside, int sw, int sh)
{
	int ix = (int)std::lround(x), iy = (int)std::lround(y);
	return ix < 0 || iy < 0 || ix >= sw || iy >= sh || outside[iy * sw + ix];
}

// Every side runs along the page's edge: the page just inside, the table just outside.
bool OnEdges(const int *cx, const int *cy, const std::vector<char> &outside, int sw, int sh)
{
	double mx = 0, my = 0;
	for (int i = 0; i < 4; i++) {
		mx += cx[i] / 4.0;
		my += cy[i] / 4.0;
	}
	int gap = std::max(2, std::min(sw, sh) / 100);
	for (int i = 0; i < 4; i++) {
		int j = (i + 1) % 4;
		double dx = cx[j] - cx[i], dy = cy[j] - cy[i], length = std::hypot(dx, dy);
		if (length < 8)
			return false;
		double nx = dy / length, ny = -dx / length;
		if (((cx[i] + cx[j]) / 2.0 - mx) * nx + ((cy[i] + cy[j]) / 2.0 - my) * ny < 0) {
			nx = -nx;
			ny = -ny;
		}
		int good = 0, samples = 40;
		for (int s = 0; s < samples; s++) {
			double f = 0.1 + 0.8 * s / (samples - 1);
			double x = cx[i] + dx * f, y = cy[i] + dy * f;
			if (IsOutside(x + nx * gap, y + ny * gap, outside, sw, sh) && !IsOutside(x - nx * gap, y - ny * gap, outside, sw, sh))
				good++;
		}
		if (good < samples * 0.85)
			return false;
	}
	return true;
}

// A convex four-sided page covering its bright part, no angle far from square.
bool Plausible(const std::array<double, 8> &q, double area, int w, int h)
{
	double quadArea = 0;
	int sign = 0;
	for (int i = 0; i < 4; i++) {
		double ax = q[2 * i], ay = q[2 * i + 1];
		double bx = q[2 * ((i + 1) % 4)], by = q[2 * ((i + 1) % 4) + 1];
		double cx = q[2 * ((i + 2) % 4)], cy = q[2 * ((i + 2) % 4) + 1];
		quadArea += ax * by - bx * ay;
		double cross = (bx - ax) * (cy - by) - (by - ay) * (cx - bx);
		int s = cross > 0 ? 1 : cross < 0 ? -1 : 0;
		if (s == 0 || (sign != 0 && s != sign))
			return false;
		sign = s;
		double ux = ax - bx, uy = ay - by, vx = cx - bx, vy = cy - by;
		double cs = (ux * vx + uy * vy) / std::sqrt((ux * ux + uy * uy) * (vx * vx + vy * vy));
		if (std::fabs(cs) > std::cos(50 * M_PI / 180))
			return false;
	}
	quadArea = std::fabs(quadArea) / 2;
	return quadArea > 0.2 * w * h && area > 0.92 * quadArea && area < 1.08 * quadArea;
}

// The page's corners on the photo (top left, top right, bottom right, bottom left).
bool FindPage(const Grey &grey, int w, int h, std::array<double, 8> &q)
{
	const int side = 512;
	int step = std::max(1, (std::max(w, h) + side - 1) / side);
	int sw = w / step, sh = h / step;
	if (sw < 32 || sh < 32)
		return false;
	std::vector<int> small(sw * sh);
	for (int sy = 0; sy < sh; sy++)
		for (int sx = 0; sx < sw; sx++) {
			int sum = 0;
			for (int y = sy * step; y < (sy + 1) * step; y++)
				for (int x = sx * step; x < (sx + 1) * step; x++)
					sum += grey[(size_t)y * w + x];
			small[sy * sw + sx] = sum / (step * step);
		}
	small = Blur3(small, sw, sh);
	int hist[256] = {0};
	for (int v : small)
		hist[v]++;
	int threshold = Otsu(hist);
	std::vector<int> label(sw * sh, 0), queue(sw * sh);
	int best = 0, bestSize = 0, labels = 0;
	for (int start = 0; start < sw * sh; start++) {
		if (label[start] != 0 || small[start] <= threshold)
			continue;
		int id = ++labels, n = 0, head = 0;
		label[start] = id;
		queue[n++] = start;
		while (head < n) {
			int p = queue[head++], x = p % sw, y = p / sw;
			int next[4] = {x > 0 ? p - 1 : -1, x < sw - 1 ? p + 1 : -1, y > 0 ? p - sw : -1, y < sh - 1 ? p + sw : -1};
			for (int r : next)
				if (r >= 0 && label[r] == 0 && small[r] > threshold) {
					label[r] = id;
					queue[n++] = r;
				}
		}
		if (n > bestSize) {
			bestSize = n;
			best = id;
		}
	}
	if (bestSize < sw * sh / 5)
		return false;
	// the page with its letters' holes filled: what the outside does not reach
	std::vector<char> outside(sw * sh, 0);
	int n = 0, head = 0;
	auto edge = [&](int p) {
		if (!outside[p] && label[p] != best) {
			outside[p] = 1;
			queue[n++] = p;
		}
	};
	for (int x = 0; x < sw; x++) {
		edge(x);
		edge((sh - 1) * sw + x);
	}
	for (int y = 0; y < sh; y++) {
		edge(y * sw);
		edge(y * sw + sw - 1);
	}
	while (head < n) {
		int p = queue[head++], x = p % sw, y = p / sw;
		if (x > 0)
			edge(p - 1);
		if (x < sw - 1)
			edge(p + 1);
		if (y > 0)
			edge(p - sw);
		if (y < sh - 1)
			edge(p + sw);
	}
	double score[4] = {std::numeric_limits<double>::max(), -std::numeric_limits<double>::max(),
		-std::numeric_limits<double>::max(), std::numeric_limits<double>::max()};
	int cx[4] = {0}, cy[4] = {0};
	long long area = 0;
	int touches = 0;
	for (int y = 0; y < sh; y++)
		for (int x = 0; x < sw; x++) {
			if (outside[y * sw + x])
				continue;
			area++;
			if (x == 0 || y == 0 || x == sw - 1 || y == sh - 1)
				touches++;
			double sum = x + y, diff = x - y;
			if (sum < score[0]) { score[0] = sum; cx[0] = x; cy[0] = y; }
			if (diff > score[1]) { score[1] = diff; cx[1] = x; cy[1] = y; }
			if (sum > score[2]) { score[2] = sum; cx[2] = x; cy[2] = y; }
			if (diff < score[3]) { score[3] = diff; cx[3] = x; cy[3] = y; }
		}
	if (touches > (sw + sh) / 8)
		return false;	// cut by the frame
	if (!OnEdges(cx, cy, outside, sw, sh))
		return false;
	for (int i = 0; i < 4; i++) {
		q[2 * i] = (cx[i] + 0.5) * step;
		q[2 * i + 1] = (cy[i] + 0.5) * step;
	}
	return Plausible(q, (double)area * step * step, w, h);
}

typedef std::array<double, 3> V3;
V3 Cross(const V3 &a, const V3 &b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
double Dot(const V3 &a, const V3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// The page's width over its height from its corners (Zhang and He); 0 if none.
double TrueRatio(const std::array<double, 8> &q, int w, int h)
{
	double u0 = w / 2.0, v0 = h / 2.0;
	V3 m1 = {q[0] - u0, q[1] - v0, 1}, m2 = {q[2] - u0, q[3] - v0, 1};
	V3 m3 = {q[6] - u0, q[7] - v0, 1}, m4 = {q[4] - u0, q[5] - v0, 1};
	double k2 = Dot(Cross(m1, m4), m3) / Dot(Cross(m2, m4), m3);
	double k3 = Dot(Cross(m1, m4), m2) / Dot(Cross(m3, m4), m2);
	V3 n2 = {k2 * m2[0] - m1[0], k2 * m2[1] - m1[1], k2 * m2[2] - m1[2]};
	V3 n3 = {k3 * m3[0] - m1[0], k3 * m3[1] - m1[1], k3 * m3[2] - m1[2]};
	double f2 = -(n2[0] * n3[0] + n2[1] * n3[1]) / (n2[2] * n3[2]);
	if (!(f2 > 0) || std::isinf(f2))
		return 0;
	double f = std::sqrt(f2), side = std::max(w, h);
	if (f < 0.3 * side || f > 5 * side)
		return 0;
	double a = n2[0] * n2[0] / f2 + n2[1] * n2[1] / f2 + n2[2] * n2[2];
	double b = n3[0] * n3[0] / f2 + n3[1] * n3[1] / f2 + n3[2] * n3[2];
	double ratio = std::sqrt(a / b);
	return ratio > 0.2 && ratio < 5 ? ratio : 0;
}

double Dist(const std::array<double, 8> &q, int i, int j) { return std::hypot(q[2 * i] - q[2 * j], q[2 * i + 1] - q[2 * j + 1]); }

bool Rectangle(const std::array<double, 8> &q, int w, int h, int &rw, int &rh)
{
	double width = (Dist(q, 0, 1) + Dist(q, 3, 2)) / 2, height = (Dist(q, 0, 3) + Dist(q, 1, 2)) / 2;
	double ratio = TrueRatio(q, w, h);
	if (ratio > 0) {
		if (width / height > ratio)
			height = width / ratio;
		else
			width = height * ratio;
	}
	double scale = std::min(1.0, std::min(kMaxSide / std::max(width, height), std::sqrt((double)w * h / (width * height))));
	rw = (int)std::lround(width * scale);
	rh = (int)std::lround(height * scale);
	return rw >= 16 && rh >= 16;
}

std::array<double, 8> Homography(int rw, int rh, const std::array<double, 8> &q)
{
	double from[4][2] = {{0, 0}, {(double)rw, 0}, {(double)rw, (double)rh}, {0, (double)rh}};
	double a[8][9];
	for (int i = 0; i < 4; i++) {
		double x = from[i][0], y = from[i][1], u = q[2 * i], v = q[2 * i + 1];
		double r0[9] = {x, y, 1, 0, 0, 0, -u * x, -u * y, u}, r1[9] = {0, 0, 0, x, y, 1, -v * x, -v * y, v};
		memcpy(a[2 * i], r0, sizeof r0);
		memcpy(a[2 * i + 1], r1, sizeof r1);
	}
	for (int c = 0; c < 8; c++) {
		int pivot = c;
		for (int r = c + 1; r < 8; r++)
			if (std::fabs(a[r][c]) > std::fabs(a[pivot][c]))
				pivot = r;
		for (int k = 0; k < 9; k++)
			std::swap(a[c][k], a[pivot][k]);
		for (int r = 0; r < 8; r++) {
			if (r == c)
				continue;
			double f = a[r][c] / a[c][c];
			for (int k = c; k < 9; k++)
				a[r][k] -= f * a[c][k];
		}
	}
	std::array<double, 8> m;
	for (int i = 0; i < 8; i++)
		m[i] = a[i][8] / a[i][i];
	return m;
}

Grey Warp(const Grey &grey, int w, int h, const std::array<double, 8> &q, int rw, int rh)
{
	std::array<double, 8> m = Homography(rw, rh, q);
	Grey out((size_t)rw * rh);
	for (int v = 0; v < rh; v++) {
		double y0 = v + 0.5;
		for (int u = 0; u < rw; u++) {
			double x0 = u + 0.5;
			double d = m[6] * x0 + m[7] * y0 + 1;
			double x = (m[0] * x0 + m[1] * y0 + m[2]) / d - 0.5;
			double y = (m[3] * x0 + m[4] * y0 + m[5]) / d - 0.5;
			int ix = (int)std::floor(x), iy = (int)std::floor(y);
			if (ix < 0 || iy < 0 || ix >= w - 1 || iy >= h - 1) {
				out[(size_t)v * rw + u] = 255;
				continue;
			}
			double tx = x - ix, ty = y - iy;
			size_t p = (size_t)iy * w + ix;
			double top = grey[p] * (1 - tx) + grey[p + 1] * tx;
			double bottom = grey[p + w] * (1 - tx) + grey[p + w + 1] * tx;
			out[(size_t)v * rw + u] = (uint8_t)std::lround(top * (1 - ty) + bottom * ty);
		}
	}
	return out;
}

// ------------------------------------------------------------------ clean

std::vector<float> MaxFilter(const std::vector<float> &a, int w, int h, int k)
{
	std::vector<float> rows(a.size()), out(a.size());
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			float m = 0;
			for (int i = std::max(0, x - k), e = std::min(w - 1, x + k); i <= e; i++)
				m = std::max(m, a[y * w + i]);
			rows[y * w + x] = m;
		}
	for (int x = 0; x < w; x++)
		for (int y = 0; y < h; y++) {
			float m = 0;
			for (int i = std::max(0, y - k), e = std::min(h - 1, y + k); i <= e; i++)
				m = std::max(m, rows[i * w + x]);
			out[y * w + x] = m;
		}
	return out;
}

std::vector<float> BoxBlur(const std::vector<float> &a, int w, int h, int k)
{
	std::vector<float> rows(a.size()), out(a.size());
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			float s = 0;
			int b = std::max(0, x - k), e = std::min(w - 1, x + k);
			for (int i = b; i <= e; i++)
				s += a[y * w + i];
			rows[y * w + x] = s / (e - b + 1);
		}
	for (int x = 0; x < w; x++)
		for (int y = 0; y < h; y++) {
			float s = 0;
			int b = std::max(0, y - k), e = std::min(h - 1, y + k);
			for (int i = b; i <= e; i++)
				s += rows[i * w + x];
			out[y * w + x] = s / (e - b + 1);
		}
	return out;
}

// Black text on white paper: the page divided by its paper, then Otsu.
void Clean(Grey &grey, int w, int h)
{
	const int step = 8;
	if (w < 2 * step || h < 2 * step)
		return;
	int sw = (w + step - 1) / step, sh = (h + step - 1) / step;
	std::vector<float> small(sw * sh);
	for (int sy = 0; sy < sh; sy++) {
		int y0 = sy * step, y1 = std::min(h, y0 + step);
		for (int sx = 0; sx < sw; sx++) {
			int x0 = sx * step, x1 = std::min(w, x0 + step);
			int sum = 0;
			for (int y = y0; y < y1; y++)
				for (int x = x0; x < x1; x++)
					sum += grey[(size_t)y * w + x];
			small[sy * sw + sx] = (float)sum / ((y1 - y0) * (x1 - x0));
		}
	}
	int k = std::max(1, (int)(std::min(w, h) * 0.04) / step / 2);
	std::vector<float> paper = MaxFilter(small, sw, sh, k);
	for (int pass = 0; pass < 3; pass++)
		paper = BoxBlur(paper, sw, sh, k);
	int hist[256] = {0};
	for (int y = 0; y < h; y++) {
		float fy = std::max(0.f, std::min(sh - 1.f, (y + 0.5f) / step - 0.5f));
		int y0 = (int)fy, y1 = std::min(sh - 1, y0 + 1);
		float ty = fy - y0;
		for (int x = 0; x < w; x++) {
			size_t p = (size_t)y * w + x;
			float fx = std::max(0.f, std::min(sw - 1.f, (x + 0.5f) / step - 0.5f));
			int x0 = (int)fx, x1 = std::min(sw - 1, x0 + 1);
			float tx = fx - x0;
			float top = paper[y0 * sw + x0] * (1 - tx) + paper[y0 * sw + x1] * tx;
			float bottom = paper[y1 * sw + x0] * (1 - tx) + paper[y1 * sw + x1] * tx;
			float bg = std::max(1.f, top * (1 - ty) + bottom * ty);
			int v = std::min(255, (int)std::lround(grey[p] * 255.f / bg));
			grey[p] = (uint8_t)v;
			hist[v]++;
		}
	}
	int threshold = Otsu(hist);
	for (uint8_t &v : grey)
		v = v > threshold ? 255 : 0;
}

// ------------------------------------------------------------------ lines

struct Lines
{
	int step = 1, sw = 0, sh = 0;
	double letter = 0;	// usual letter height on the copy
	std::vector<std::array<int, 2>> spans;	// first and last column
	std::vector<std::vector<double>> course;	// middle at each column of the span
};

std::vector<double> Smooth(const std::vector<double> &a, int window)
{
	std::vector<double> filled = a;
	double last = NAN;
	for (double &v : filled) {
		if (std::isnan(v))
			v = last;
		else
			last = v;
	}
	last = NAN;
	for (size_t i = filled.size(); i-- > 0;) {
		if (std::isnan(filled[i]))
			filled[i] = last;
		else
			last = filled[i];
	}
	std::vector<double> out(filled.size());
	int half = window / 2, n = (int)filled.size();
	for (int i = 0; i < n; i++) {
		double s = 0;
		int c = 0;
		for (int k = std::max(0, i - half); k <= std::min(n - 1, i + half); k++) {
			s += filled[k];
			c++;
		}
		out[i] = s / c;
	}
	return out;
}

// The text lines of a page of 0 and 255; false when too few letters.
bool FindLines(const Grey &grey, int w, int h, Lines &lines)
{
	const int side = 1600;
	int step = std::max(1, (std::max(w, h) + side - 1) / side);
	int sw = w / step, sh = h / step;
	if (sw < 64 || sh < 64)
		return false;
	lines = Lines();
	lines.step = step;
	lines.sw = sw;
	lines.sh = sh;
	std::vector<char> ink(sw * sh);
	for (int sy = 0; sy < sh; sy++)
		for (int sx = 0; sx < sw; sx++) {
			int dark = 0;
			for (int y = sy * step; y < (sy + 1) * step; y++)
				for (int x = sx * step; x < (sx + 1) * step; x++)
					if (grey[(size_t)y * w + x] < 128)
						dark++;
			ink[sy * sw + sx] = dark * 4 >= step * step;
		}
	std::vector<int> label(sw * sh, 0), queue(sw * sh);
	std::vector<int> heights;
	int labels = 0;
	for (int start = 0; start < sw * sh; start++) {
		if (!ink[start] || label[start] != 0)
			continue;
		int id = ++labels, n = 0, head = 0, top = sh, bottom = -1, left = sw, right = -1;
		label[start] = id;
		queue[n++] = start;
		while (head < n) {
			int p = queue[head++], x = p % sw, y = p / sw;
			top = std::min(top, y); bottom = std::max(bottom, y); left = std::min(left, x); right = std::max(right, x);
			int next[4] = {x > 0 ? p - 1 : -1, x < sw - 1 ? p + 1 : -1, y > 0 ? p - sw : -1, y < sh - 1 ? p + sw : -1};
			for (int q : next)
				if (q >= 0 && ink[q] && label[q] == 0) {
					label[q] = id;
					queue[n++] = q;
				}
		}
		int ph = bottom - top + 1, pw = right - left + 1;
		if (ph >= 4 && ph <= sh / 20 && pw <= 4 * ph)
			heights.push_back(ph);
	}
	if (heights.size() < 60)
		return false;
	std::sort(heights.begin(), heights.end());
	double letter = heights[heights.size() / 2];
	lines.letter = letter;
	// the letters of a line run together: gaps shorter than a letter filled in
	std::vector<char> strip = ink;
	int gap = (int)std::ceil(1.2 * letter);
	for (int y = 0; y < sh; y++) {
		int last = -1;
		for (int x = 0; x < sw; x++) {
			if (!ink[y * sw + x])
				continue;
			if (last >= 0 && x - last - 1 <= gap)
				for (int k = last + 1; k < x; k++)
					strip[y * sw + k] = 1;
			last = x;
		}
	}
	std::fill(label.begin(), label.end(), 0);
	labels = 0;
	int minWidth = (int)std::max(8 * letter, sw * 0.25);
	for (int start = 0; start < sw * sh; start++) {
		if (!strip[start] || label[start] != 0)
			continue;
		int id = ++labels, n = 0, head = 0, left = sw, right = -1;
		label[start] = id;
		queue[n++] = start;
		while (head < n) {
			int p = queue[head++], x = p % sw, y = p / sw;
			left = std::min(left, x); right = std::max(right, x);
			int next[4] = {x > 0 ? p - 1 : -1, x < sw - 1 ? p + 1 : -1, y > 0 ? p - sw : -1, y < sh - 1 ? p + sw : -1};
			for (int q : next)
				if (q >= 0 && strip[q] && label[q] == 0) {
					label[q] = id;
					queue[n++] = q;
				}
		}
		int width = right - left + 1;
		if (width < minWidth)
			continue;
		std::vector<double> sum(width, 0);
		std::vector<int> count(width, 0);
		for (int i = 0; i < n; i++) {
			int p = queue[i], x = p % sw - left;
			sum[x] += p / sw;
			count[x]++;
		}
		std::vector<double> middle(width);
		int thick = 0, columns = 0;
		for (int x = 0; x < width; x++) {
			middle[x] = count[x] > 0 ? sum[x] / count[x] : NAN;
			if (count[x] > 0) {
				columns++;
				thick += count[x];
			}
		}
		if (columns < width * 0.8 || (double)thick / columns > 2.2 * letter)
			continue;	// two lines run together are no line
		lines.spans.push_back({left, right});
		lines.course.push_back(Smooth(middle, (int)std::max(3.0, 2 * letter)));
	}
	return true;
}

// d = a + b y (+ c y^2 when curved) by least squares: {a, b, c}.
std::array<double, 3> Parabola(const std::vector<std::array<double, 2>> &points, bool curved)
{
	int k = curved ? 3 : 2;
	double m[3][4] = {{0}};
	for (const auto &p : points) {
		double row[3] = {1, p[0], p[0] * p[0]};
		for (int i = 0; i < k; i++) {
			for (int j = 0; j < k; j++)
				m[i][j] += row[i] * row[j];
			m[i][k] += row[i] * p[1];
		}
	}
	for (int c = 0; c < k; c++) {
		int pivot = c;
		for (int r = c + 1; r < k; r++)
			if (std::fabs(m[r][c]) > std::fabs(m[pivot][c]))
				pivot = r;
		for (int j = 0; j <= k; j++)
			std::swap(m[c][j], m[pivot][j]);
		if (std::fabs(m[c][c]) < 1e-9)
			return {0, 0, 0};
		for (int r = 0; r < k; r++) {
			if (r == c)
				continue;
			double f = m[r][c] / m[c][c];
			for (int j = c; j <= k; j++)
				m[r][j] -= f * m[c][j];
		}
	}
	return {m[0][k] / m[0][0], m[1][k] / m[1][1], curved ? m[2][k] / m[2][2] : 0};
}

// The shift at each row of the copy from the lines' shifts at their heights.
std::vector<float> Course(std::vector<std::array<double, 2>> points, int rows)
{
	std::vector<float> out(rows);
	std::sort(points.begin(), points.end(), [](const std::array<double, 2> &a, const std::array<double, 2> &b) { return a[0] < b[0]; });
	int n = (int)points.size();
	double low = points[0][0], high = points[n - 1][0];
	if (n < 6) {
		std::array<double, 3> f = Parabola(points, false);
		for (int y = 0; y < rows; y++) {
			double yy = std::max(low, std::min(high, (double)y));
			out[y] = (float)(f[0] + f[1] * yy + f[2] * yy * yy);
		}
		return out;
	}
	double near = 2.0 * (high - low) / (n - 1);	// about two lines up and down
	for (int y = 0; y < rows; y++) {
		double yy = std::max(low, std::min(high, (double)y));
		double sw = 0, sx = 0, sd = 0, sxx = 0, sxd = 0;
		for (const auto &p : points) {
			double t = (p[0] - yy) / near;
			if (std::fabs(t) > 3)
				continue;
			double wgt = std::exp(-t * t / 2), x = p[0] - yy;
			sw += wgt; sx += wgt * x; sd += wgt * p[1]; sxx += wgt * x * x; sxd += wgt * x * p[1];
		}
		double det = sw * sxx - sx * sx;
		out[y] = (float)(det > 1e-9 * sw * sw ? (sd * sxx - sx * sxd) / det : sd / sw);
	}
	return out;
}

// Each band's shift at each row of the copy; false when straight enough.
bool Shifts(const Lines &lines, std::vector<std::vector<float>> &out)
{
	int sw = lines.sw;
	std::vector<int> cover(sw, 0);
	for (const auto &s : lines.spans)
		for (int x = s[0]; x <= s[1]; x++)
			cover[x]++;
	int ref = sw / 2;
	for (int x = sw / 4; x < 3 * sw / 4; x++)
		if (cover[x] > cover[ref])
			ref = x;
	std::vector<size_t> use;
	std::vector<double> heights;
	for (size_t i = 0; i < lines.course.size(); i++) {
		const auto &s = lines.spans[i];
		if (ref < s[0] || ref > s[1])
			continue;
		use.push_back(i);
		heights.push_back(lines.course[i][ref - s[0]]);
	}
	if (use.size() < 4)
		return false;
	int band = (int)std::max(2.0, lines.letter);
	int bands = (sw + band - 1) / band;
	std::vector<std::vector<float>> fit(bands);
	double most = 0;
	for (int b = 0; b < bands; b++) {
		int x = std::min(sw - 1, b * band + band / 2);
		std::vector<std::array<double, 2>> points;
		for (size_t k = 0; k < use.size(); k++) {
			const auto &s = lines.spans[use[k]];
			if (x < s[0] || x > s[1])
				continue;
			double y = heights[k], d = lines.course[use[k]][x - s[0]] - y;
			points.push_back({y, d});
			most = std::max(most, std::fabs(d));
		}
		if (points.size() >= 3)
			fit[b] = Course(points, lines.sh);
	}
	if (most < lines.letter / 3)
		return false;
	int known = -1;
	for (int b = 0; b < bands; b++)
		if (!fit[b].empty()) {
			known = b;
			break;
		}
	if (known < 0)
		return false;
	for (int b = 0; b < bands; b++)
		if (fit[b].empty())
			fit[b] = b < known ? fit[known] : fit[b - 1];
	int rows = lines.sh;
	out.assign(bands, std::vector<float>(rows, 0));
	for (int b = 0; b < bands; b++) {
		int lo = std::max(0, b - 2), hi = std::min(bands - 1, b + 2);
		for (int k = lo; k <= hi; k++)
			for (int y = 0; y < rows; y++)
				out[b][y] += fit[k][y];
		for (int y = 0; y < rows; y++)
			out[b][y] /= hi - lo + 1;
	}
	return true;
}

Grey WarpLines(const Grey &grey, int w, int h, const Lines &lines, const std::vector<std::vector<float>> &shift)
{
	int step = lines.step;
	int band = (int)std::max(2.0, lines.letter);
	int bands = (int)shift.size(), rows = (int)shift[0].size();
	Grey out((size_t)w * h);
	std::vector<double> d(bands);
	for (int y = 0; y < h; y++) {
		double sy = std::max(0.0, std::min(rows - 1.0, (y + 0.5) / step - 0.5));
		int r0 = (int)sy, r1 = std::min(rows - 1, r0 + 1);
		double tr = sy - r0;
		for (int b = 0; b < bands; b++)
			d[b] = (shift[b][r0] * (1 - tr) + shift[b][r1] * tr) * step;
		for (int x = 0; x < w; x++) {
			double bx = ((x + 0.5) / step - 0.5 - band / 2.0) / band;
			int b0 = (int)std::floor(bx);
			double t = bx - b0;
			double dy = b0 < 0 ? d[0] : b0 >= bands - 1 ? d[bands - 1] : d[b0] * (1 - t) + d[b0 + 1] * t;
			double from = y + dy;
			int iy = (int)std::floor(from);
			if (iy < 0 || iy >= h - 1) {
				out[(size_t)y * w + x] = 255;
				continue;
			}
			double ty = from - iy;
			double v = grey[(size_t)iy * w + x] * (1 - ty) + grey[(size_t)(iy + 1) * w + x] * ty;
			out[(size_t)y * w + x] = v < 128 ? 0 : 255;
		}
	}
	return out;
}

double Curvature(const Lines &lines)
{
	if (lines.course.empty())
		return std::numeric_limits<double>::max();
	double total = 0;
	for (const auto &c : lines.course) {
		int n = (int)c.size();
		double sx = 0, sy = 0, sxx = 0, sxy = 0;
		for (int x = 0; x < n; x++) {
			sx += x; sy += c[x]; sxx += (double)x * x; sxy += x * c[x];
		}
		double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx), at = (sy - slope * sx) / n;
		double s = 0;
		for (int x = 0; x < n; x++)
			s += std::fabs(c[x] - (at + slope * x));
		total += s / n;
	}
	return total / lines.course.size() / lines.letter;
}

bool Flatten(Grey &grey, int w, int h)
{
	Lines lines, again;
	if (!FindLines(grey, w, h, lines) || lines.course.size() < 4)
		return false;
	std::vector<std::vector<float>> shift;
	if (!Shifts(lines, shift))
		return false;
	Grey out = WarpLines(grey, w, h, lines, shift);
	double before = Curvature(lines);
	double after = FindLines(out, w, h, again) ? Curvature(again) : std::numeric_limits<double>::max();
	if (!(after < 0.7 * before))
		return false;
	grey.swap(out);
	return true;
}

// How much each column is pressed together (1: as the widest part); false when unknown.
bool Pressing(const Grey &grey, int w, int h, const Lines &lines, std::vector<double> &press)
{
	int step = lines.step;
	std::vector<double> ends(w, 0), seen(w, 0);
	double letter = lines.letter * step;
	for (size_t i = 0; i < lines.course.size(); i++) {
		const auto &span = lines.spans[i];
		const auto &c = lines.course[i];
		int x0 = span[0] * step, x1 = std::min(w - 2, (span[1] + 1) * step - 1);
		for (int x = x0; x <= x1; x++) {
			int sx = std::max(0, std::min((int)c.size() - 1, x / step - span[0]));
			double mid = (c[sx] + 0.5) * step;
			for (double off : {-0.25, 0.0, 0.25}) {
				int y = (int)std::lround(mid + off * letter);
				if (y < 0 || y >= h)
					continue;
				size_t p = (size_t)y * w + x;
				seen[x]++;
				if (grey[p] < 128 && grey[p + 1] >= 128)
					ends[x]++;
			}
		}
	}
	int half = std::max(1, w / 12);
	std::vector<double> se(w + 1, 0), ss(w + 1, 0);
	for (int x = 0; x < w; x++) {
		se[x + 1] = se[x] + ends[x];
		ss[x + 1] = ss[x] + seen[x];
	}
	double full = 0;
	for (int x = 0; x < w; x++)
		full = std::max(full, ss[std::min(w, x + half + 1)] - ss[std::max(0, x - half)]);
	std::vector<double> density(w);
	int covered = 0;
	for (int x = 0; x < w; x++) {
		int a = std::max(0, x - half), b = std::min(w, x + half + 1);
		double n = ss[b] - ss[a];
		density[x] = n >= 0.3 * full && n > 0 ? (se[b] - se[a]) / n : NAN;
		if (!std::isnan(density[x]))
			covered++;
	}
	if (covered < w / 2)
		return false;
	double last = NAN;
	for (double &v : density) {
		if (std::isnan(v))
			v = last;
		else
			last = v;
	}
	last = NAN;
	for (int x = w - 1; x >= 0; x--) {
		if (std::isnan(density[x]))
			density[x] = last;
		else
			last = density[x];
	}
	std::vector<double> sorted = density;
	std::sort(sorted.begin(), sorted.end());
	double widest = sorted[w / 10];
	if (!(widest > 0))
		return false;
	press.resize(w);
	for (int x = 0; x < w; x++)
		press[x] = std::max(1.0, std::min(3.0, density[x] / widest));
	return true;
}

bool Unroll(Grey &grey, int &w, int h)
{
	Lines lines, again;
	if (!FindLines(grey, w, h, lines) || lines.course.size() < 4)
		return false;
	std::vector<double> press;
	if (!Pressing(grey, w, h, lines, press))
		return false;
	double most = *std::max_element(press.begin(), press.end());
	if (most < 1.2)
		return false;
	std::vector<double> at(w + 1, 0);
	for (int x = 0; x < w; x++)
		at[x + 1] = at[x] + press[x];
	int nw = (int)std::lround(at[w]);
	if (nw > kMaxSide)
		return false;
	Grey out((size_t)nw * h);
	int x = 0;
	for (int nx = 0; nx < nw; nx++) {
		double want = nx + 0.5;
		while (x < w - 1 && at[x + 1] < want)
			x++;
		double from = x + (want - at[x]) / press[x] - 0.5;
		int x0 = (int)std::floor(from);
		double t = from - x0;
		int a = std::max(0, std::min(w - 1, x0)), b = std::max(0, std::min(w - 1, x0 + 1));
		for (int y = 0; y < h; y++) {
			double v = grey[(size_t)y * w + a] * (1 - t) + grey[(size_t)y * w + b] * t;
			out[(size_t)y * nw + nx] = v < 128 ? 0 : 255;
		}
	}
	std::vector<double> after;
	if (!FindLines(out, nw, h, again) || again.course.size() < 4 || !Pressing(out, nw, h, again, after))
		return false;
	double left = *std::max_element(after.begin(), after.end());
	if (!(left - 1 < 0.5 * (most - 1)))
		return false;
	grey.swap(out);
	w = nw;
	return true;
}

} // namespace

int OtsuThreshold(const int *hist) { return Otsu(hist); }
void LevelPaper(std::vector<uint8_t> &grey, int w, int h) { Clean(grey, w, h); }

bool IsCameraPhoto(const Image &img)
{
	bool camera = false;
	ForExifTags(img.jpeg, [&](uint32_t tag, uint32_t type, uint32_t count, size_t, const uint8_t *, size_t,
		const std::function<uint32_t(size_t)> &, const std::function<uint32_t(size_t)> &) {
		if ((tag == 0x010F || tag == 0x0110) && type == 2 && count > 1)	// Make, Model
			camera = true;
	});
	return camera;
}

int ExifTurn(const Image &img)
{
	int turn = 0;
	ForExifTags(img.jpeg, [&](uint32_t tag, uint32_t type, uint32_t, size_t value, const uint8_t *, size_t,
		const std::function<uint32_t(size_t)> &u16, const std::function<uint32_t(size_t)> &) {
		if (tag == 0x0112 && type == 3) {	// Orientation
			uint32_t o = u16(value);
			turn = o == 6 ? 90 : o == 3 ? 180 : o == 8 ? 270 : 0;
		}
	});
	return turn;
}

Image PreparePhoto(const Image &img, std::string &done)
{
	done.clear();
	int w = img.Width(), h = img.Height();
	if (img.Empty() || w < 64 || h < 64)
		return img;
	// grey, no larger than the most Cuneiform takes
	int step = std::max(1, (std::max(w, h) + kMaxSide - 1) / kMaxSide);
	int gw = w / step, gh = h / step;
	Grey grey((size_t)gw * gh);
	for (int y = 0; y < gh; y++) {
		const uint8_t *row = img.Row(y * step);
		for (int x = 0; x < gw; x++)
			grey[(size_t)y * gw + x] = (uint8_t)PixelGrey(img, row, x * step);
	}
	w = gw;
	h = gh;
	std::array<double, 8> q;
	int rw, rh;
	if (FindPage(grey, w, h, q) && Rectangle(q, w, h, rw, rh)) {
		grey = Warp(grey, w, h, q, rw, rh);
		w = rw;
		h = rh;
		done += "page squared, ";
	}
	Clean(grey, w, h);
	done += "light levelled";
	if (Flatten(grey, w, h))
		done += ", lines straightened";
	if (Unroll(grey, w, h))
		done += ", pressed letters widened";
	Image out = Image::Make(w, h, 8, 300, 300);	// as the app: Cuneiform sizes letters by it
	for (int y = 0; y < h; y++)
		memcpy(out.Row(y), &grey[(size_t)y * w], w);
	return out;
}

} // namespace rdoc
