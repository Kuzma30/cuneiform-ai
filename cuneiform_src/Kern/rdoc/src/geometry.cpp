/*
 * Page geometry: the skew of the text lines, turning a page by any angle,
 * and bands of rows.
 *
 * The skew is found with projection profiles: the ink, seen along a
 * direction, piles up into sharp peaks (the lines) and gaps (between them)
 * when the direction is that of the lines. For each angle the ink is
 * projected onto the perpendicular and the angle scores the sum of the
 * squared differences of neighbouring bins, which large dark areas
 * (pictures, black borders) disturb less than the variance does. Lines
 * running across (horizontal) and down the page (vertical: the page lies
 * on its side) are both tried, from -42 to 42 degrees (a halftone
 * picture lines up along the diagonals), then the best angle is refined. The score is divided by the sum of the squared bins,
 * so that the two edges of a narrow column, seen across its lines, do
 * not pass for lines. Too little ink (a page number, a heading) gives no
 * estimate.
 */

#include "rdoc_own.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rdoc {

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Points
{
	std::vector<float> x, y;
	int w = 0, h = 0;	// of the reduced page
};

// Ink of the letters, on the page reduced to about kSide pixels on its
// longer side: a cell is ink when a quarter of its pixels are dark. Only
// the connected pieces of ink about as large as letters count: the dots
// of a halftone picture (too small, or run together into one large
// blob), rules and frames do not run along the text lines. At most
// kMaxPoints points, spread evenly over the page.
Points InkPoints(const Image &img)
{
	constexpr int kSide = 1600;
	constexpr size_t kMaxPoints = 150000;
	Points p;
	int w = img.Width(), h = img.Height();
	if (img.Empty() || w <= 0 || h <= 0)
		return p;
	int f = std::max(1, (std::max(w, h) + kSide - 1) / kSide);
	p.w = (w + f - 1) / f;
	p.h = (h + f - 1) / f;
	std::vector<uint16_t> dark((size_t)p.w * p.h, 0);
	for (int y = 0; y < h; y++) {
		const uint8_t *row = img.Row(y);
		uint16_t *cells = &dark[(size_t)(y / f) * p.w];
		for (int x = 0; x < w; x++)
			if (PixelGrey(img, row, x) < 128)
				cells[x / f]++;
	}
	unsigned need = std::max(1, f * f / 4);
	std::vector<uint8_t> ink(dark.size());
	size_t inked = 0;
	for (size_t i = 0; i < dark.size(); i++)
		inked += ink[i] = dark[i] >= need;
	// a page that is mostly ink is a negative or a picture, not text
	if (inked == 0 || inked > dark.size() / 2)
		return p;

	// letter sizes in reduced pixels: 0.02 to 0.5 inch high, at most an
	// inch wide (letters run together into words in small print)
	int dpi = img.DpiY() >= 50 && img.DpiY() <= 2400 ? img.DpiY() : 300;
	double perInch = (double)dpi / f;
	int minSide = std::max(2, (int)(perInch * 0.02)), maxHeight = std::max(minSide + 1, (int)(perInch * 0.5));
	int maxWidth = std::max(maxHeight, (int)perInch);
	// 8-connected pieces, labelled with a stack; a piece that keeps is
	// marked 2, one that does not 3
	std::vector<int> stack, piece;
	for (int sy = 0; sy < p.h; sy++)
		for (int sx = 0; sx < p.w; sx++) {
			size_t start = (size_t)sy * p.w + sx;
			if (ink[start] != 1)
				continue;
			int left = sx, right = sx, top = sy, bottom = sy;
			piece.clear();
			stack.assign(1, (int)start);
			ink[start] = 4;
			while (!stack.empty()) {
				int c = stack.back();
				stack.pop_back();
				piece.push_back(c);
				int cx = c % p.w, cy = c / p.w;
				left = std::min(left, cx);
				right = std::max(right, cx);
				top = std::min(top, cy);
				bottom = std::max(bottom, cy);
				for (int dy = -1; dy <= 1; dy++)
					for (int dx = -1; dx <= 1; dx++) {
						int nx = cx + dx, ny = cy + dy;
						if (nx < 0 || ny < 0 || nx >= p.w || ny >= p.h)
							continue;
						size_t n = (size_t)ny * p.w + nx;
						if (ink[n] == 1) {
							ink[n] = 4;
							stack.push_back((int)n);
						}
					}
			}
			int pw = right - left + 1, ph = bottom - top + 1;
			// a letter on its side is as tall as it is wide otherwise
			int tall = std::max(pw, ph), small = std::min(pw, ph);
			bool letter = tall >= minSide && small <= maxHeight && tall <= maxWidth;
			for (int c : piece)
				ink[c] = letter ? 2 : 3;
		}
	size_t letters = 0;
	for (uint8_t v : ink)
		letters += v == 2;
	if (letters == 0)
		return p;
	size_t step = std::max<size_t>(1, letters / kMaxPoints), k = 0;
	for (int cy = 0; cy < p.h; cy++)
		for (int cx = 0; cx < p.w; cx++)
			if (ink[(size_t)cy * p.w + cx] == 2 && k++ % step == 0) {
				// somewhere in the cell, not at its corner: points of a
				// grid line up along diagonals and fake lines at 45 degrees
				// and other angles of small ratios
				uint32_t r = (uint32_t)(cx * 73856093u) ^ (uint32_t)(cy * 19349663u);
				r ^= r >> 13; r *= 0x5bd1e995u; r ^= r >> 15;
				p.x.push_back(cx + (r & 0xffff) / 65536.0f);
				p.y.push_back(cy + (r >> 16) / 65536.0f);
			}
	return p;
}

// The score of lines at 'degrees' counterclockwise, across the page or down it.
double Score(const Points &p, double degrees, bool vertical, std::vector<double> &bins)
{
	double a = degrees * kPi / 180, s = std::sin(a), c = std::cos(a);
	// the coordinate that stays the same along a line: x sin + y cos for
	// lines across, x cos - y sin for lines down (y grows downward)
	double ax = vertical ? c : s, ay = vertical ? -s : c;
	double extent = std::abs(ax) * p.w + std::abs(ay) * p.h;
	double offset = (ax < 0 ? -ax * p.w : 0) + (ay < 0 ? -ay * p.h : 0);
	bins.assign((size_t)extent + 3, 0.0);
	for (size_t i = 0; i < p.x.size(); i++) {
		double r = p.x[i] * ax + p.y[i] * ay + offset;
		size_t b = (size_t)std::max(0.0, r);
		if (b + 1 < bins.size())
			bins[b] += 1;
	}
	// lines and gaps alternate: the differences are as large as the bins;
	// a block of text seen across its lines (a column from the side) is
	// a plateau with two steps, which the bins outweigh
	double diffs = 0, mass = 0;
	for (size_t i = 1; i < bins.size(); i++) {
		double d = bins[i] - bins[i - 1];
		diffs += d * d;
		mass += bins[i] * bins[i];
	}
	return mass > 0 ? diffs / mass : 0;
}

// Bilinear sample of a grey or colour image; white outside it
inline void Sample(const Image &img, double x, double y, int channels, uint8_t *out, const uint8_t *greyOf)
{
	int w = img.Width(), h = img.Height();
	int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
	double fx = x - x0, fy = y - y0;
	double acc[3] = {0, 0, 0};
	for (int dy = 0; dy < 2; dy++)
		for (int dx = 0; dx < 2; dx++) {
			double wgt = (dx ? fx : 1 - fx) * (dy ? fy : 1 - fy);
			if (wgt == 0)
				continue;
			int sx = x0 + dx, sy = y0 + dy;
			if (sx < 0 || sy < 0 || sx >= w || sy >= h) {
				for (int c = 0; c < channels; c++)
					acc[c] += 255 * wgt;
				continue;
			}
			const uint8_t *row = img.Row(sy);
			if (channels == 3)
				for (int c = 0; c < 3; c++)
					acc[c] += row[3 * sx + c] * wgt;
			else
				acc[0] += (greyOf ? greyOf[row[sx]] : PixelGrey(img, row, sx)) * wgt;
		}
	for (int c = 0; c < channels; c++)
		out[c] = (uint8_t)std::lround(std::min(255.0, std::max(0.0, acc[c])));
}

} // namespace

SkewEstimate EstimateSkew(const Image &img)
{
	SkewEstimate e;
	Points p = InkPoints(img);
	if (p.x.size() < 2000)
		return e;	// too little text to measure
	std::vector<double> bins;
	// coarse scores every half degree, -45 to 44.5, across and down
	constexpr int kSteps = 180;
	double score[2][kSteps], sum[2] = {0, 0};
	for (int v = 0; v < 2; v++)
		for (int i = 0; i < kSteps; i++) {
			score[v][i] = Score(p, -45 + 0.5 * i, v == 1, bins);
			sum[v] += score[v][i];
		}
	// the best angle that is a peak inside the range: the grid of a
	// halftone picture lines up best along a diagonal, at the edge
	constexpr int kEdge = 6;	// 3 degrees
	double best[2] = {-1, -1};
	int at[2] = {kSteps / 2, kSteps / 2};
	for (int v = 0; v < 2; v++)
		for (int i = kEdge; i < kSteps - kEdge; i++) {
			const double *s = score[v];
			if (s[i] > best[v] && s[i] >= s[i - 1] && s[i] >= s[i + 1]) {
				best[v] = s[i];
				at[v] = i;
			}
		}
	if (best[0] <= 0 && best[1] <= 0)
		return e;
	int v = best[1] > best[0] ? 1 : 0;
	// refine around the best half degree, to a twentieth
	double angle = -45 + 0.5 * at[v], top = best[v];
	for (double d = angle - 0.5; d <= angle + 0.5 + 1e-9; d += 0.05) {
		double s = Score(p, d, v == 1, bins);
		if (s > top) {
			top = s;
			angle = d;
		}
	}
	e.vertical = v == 1;
	e.degrees = std::round(angle * 100) / 100;
	// how much the best angle stands out from the average one; and how
	// much better the lines are along the chosen axis than across it
	double mean = sum[v] / kSteps;
	e.strength = mean > 0 ? top / mean : 0;
	e.axisRatio = best[1 - v] > 0 ? best[v] / best[1 - v] : 0;
	e.crossStrength = sum[1 - v] > 0 ? best[1 - v] / (sum[1 - v] / kSteps) : 0;
	return e;
}

Image Turn(const Image &img, int clockwise)
{
	return Rotate(img, clockwise);
}

Image RotateBy(const Image &src, double degrees)
{
	if (src.Empty() || std::abs(degrees) < 1e-6)
		return src;
	int w = src.Width(), h = src.Height(), bits = src.Bits();
	double a = degrees * kPi / 180, s = std::sin(a), c = std::cos(a);
	int nw = (int)std::ceil(std::abs(w * c) + std::abs(h * s));
	int nh = (int)std::ceil(std::abs(w * s) + std::abs(h * c));
	std::string err;
	if (!CheckSize(nw, nh, "turned page", err))
		return src;
	bool colour = bits == 24;
	// 1 and 4 bit pages are turned as grey and made bilevel again (no
	// jagged edges); 8 bit ones become grey, colour stays colour
	int outBits = colour ? 24 : bits == 1 ? 1 : 8;
	Image dst = Image::Make(nw, nh, outBits, src.DpiX(), src.DpiY());
	uint8_t greyOf[256];
	const uint8_t *pal = src.Palette();
	if (bits == 8)
		for (int i = 0; i < 256; i++)
			greyOf[i] = (uint8_t)((pal[4 * i] * 11 + pal[4 * i + 1] * 59 + pal[4 * i + 2] * 30) / 100);
	double cx = (w - 1) / 2.0, cy = (h - 1) / 2.0, ncx = (nw - 1) / 2.0, ncy = (nh - 1) / 2.0;
	// the source a byte or three a pixel, its lines one after another
	const int channels = colour ? 3 : 1;
	const size_t line = (size_t)w * channels;
	std::vector<uint8_t> plane(line * h);
	for (int y = 0; y < h; y++) {
		const uint8_t *row = src.Row(y);
		uint8_t *to = &plane[line * y];
		if (colour)
			memcpy(to, row, line);
		else
			for (int x = 0; x < w; x++)
				to[x] = bits == 8 ? greyOf[row[x]] : (uint8_t)PixelGrey(src, row, x);
	}
	// a counterclockwise turn on the screen (y down): the source point of
	// (x, y) is the destination point turned clockwise
	for (int y = 0; y < nh; y++) {
		uint8_t *d = dst.Row(y);
		double dy = y - ncy;
		for (int x = 0; x < nw; x++) {
			double dx = x - ncx;
			double sx = cx + dx * c - dy * s;
			double sy = cy + dx * s + dy * c;
			uint8_t v[3];
			if (sx >= 0 && sy >= 0 && sx < w - 1 && sy < h - 1) {
				// inside the page: what Sample gives, sooner
				int x0 = (int)sx, y0 = (int)sy;
				const uint8_t *p = &plane[line * y0 + (size_t)x0 * channels], *q = p + line;
				double fx = sx - x0, fy = sy - y0;
				double w00 = (1 - fx) * (1 - fy), w10 = fx * (1 - fy), w01 = (1 - fx) * fy, w11 = fx * fy;
				for (int k = 0; k < channels; k++, p++, q++) {
					int a00 = p[0], a10 = p[channels], a01 = q[0], a11 = q[channels];
					if (a00 == a10 && a00 == a01 && a00 == a11)
						v[k] = (uint8_t)a00;	// most of a page: paper
					else
						v[k] = (uint8_t)(int)(a00 * w00 + a10 * w10 + a01 * w01 + a11 * w11 + 0.5);
				}
			} else
				Sample(src, sx, sy, channels, v, bits == 8 ? greyOf : nullptr);
			if (outBits == 24)
				memcpy(d + 3 * x, v, 3);
			else if (outBits == 8)
				d[x] = v[0];
			else if (v[0] >= 128)
				d[x >> 3] |= (uint8_t)(0x80 >> (x & 7));	// palette entry 1 is white
		}
	}
	return dst;
}

Image Enlarge(const Image &src, double factor)
{
	const int w = src.Width(), h = src.Height(), bits = src.Bits();
	if (src.Empty() || factor <= 1 || bits == 1)
		return src;
	const int dw = (int)std::lround(w * factor), dh = (int)std::lround(h * factor);
	const int channels = bits == 24 || bits == 32 ? 3 : 1, bytes = bits / 8;
	Image dst = Image::Make(dw, dh, channels == 3 ? 24 : 8, (int)std::lround(src.DpiX() * factor),
		(int)std::lround(src.DpiY() * factor));
	// the source's columns for each column of the result, and their weights
	std::vector<int> x0(dw);
	std::vector<float> fx(dw);
	for (int x = 0; x < dw; x++) {
		float sx = std::max(0.f, std::min(w - 1.f, (float)((x + 0.5) / factor - 0.5)));
		x0[x] = std::min(w - 2, (int)sx);
		if (w == 1)
			x0[x] = 0;
		fx[x] = sx - x0[x];
	}
	std::vector<float> a((size_t)w * channels), b((size_t)w * channels);
	auto load = [&](int y, std::vector<float> &to) {
		const uint8_t *row = src.Row(y);
		for (int x = 0; x < w; x++)
			if (channels == 3)
				for (int c = 0; c < 3; c++)
					to[3 * x + c] = row[x * bytes + c];
			else
				to[x] = (float)PixelGrey(src, row, x);
	};
	int loaded0 = -1, loaded1 = -1;
	for (int y = 0; y < dh; y++) {
		float sy = std::max(0.f, std::min(h - 1.f, (float)((y + 0.5) / factor - 0.5)));
		int y0 = std::min(std::max(0, h - 2), (int)sy), y1 = std::min(h - 1, y0 + 1);
		float ty = sy - y0;
		if (loaded0 != y0) {
			if (loaded1 == y0) {
				a.swap(b);
				loaded0 = y0;
				loaded1 = -1;
			} else {
				load(y0, a);
				loaded0 = y0;
			}
		}
		if (loaded1 != y1) {
			load(y1, b);
			loaded1 = y1;
		}
		uint8_t *out = dst.Row(y);
		for (int x = 0; x < dw; x++) {
			int i = x0[x], j = std::min(w - 1, i + 1);
			float t = fx[x];
			for (int c = 0; c < channels; c++) {
				float top = a[i * channels + c] * (1 - t) + a[j * channels + c] * t;
				float bottom = b[i * channels + c] * (1 - t) + b[j * channels + c] * t;
				out[x * channels + c] = (uint8_t)std::lround(top * (1 - ty) + bottom * ty);
			}
		}
	}
	return dst;
}

Image Shrink(const Image &src, int maxSide)
{
	int w = src.Width(), h = src.Height();
	if (src.Empty() || maxSide <= 0 || std::max(w, h) <= maxSide)
		return src;
	double scale = (double)maxSide / std::max(w, h);
	int dw = std::max(1, (int)std::lround(w * scale)), dh = std::max(1, (int)std::lround(h * scale));
	// a 1 bit page by a whole factor (2: 600 dpi to 300), the nearest to
	// maxSide: by a fraction its strokes come out uneven ('m' read as 'nx')
	int whole = 0;
	if (src.Bits() == 1) {
		whole = std::max(2, (int)std::lround((double)std::max(w, h) / maxSide));
		dw = std::max(1, (w + whole - 1) / whole);
		dh = std::max(1, (h + whole - 1) / whole);
		scale = 1.0 / whole;
	}
	// the source columns (rows) of destination column (row) i: edge(i) to edge(i + 1) - 1
	auto edge = [whole](int i, int n, int d) {
		return whole ? std::min(i * whole, n) : (int)((int64_t)i * n / d);
	};
	bool colour = src.Bits() > 8 && !IsGrey(src);
	int channels = colour ? 3 : 1;
	// the resolution shrinks with the page (0, not known, stays so)
	auto dpi = [scale](int d) { return d > 0 ? std::max(1, (int)std::lround(d * scale)) : 0; };
	Image dst = Image::Make(dw, dh, colour ? 24 : 8, dpi(src.DpiX()), dpi(src.DpiY()));
	// the source columns of each destination column: x0[i] to x0[i + 1] - 1
	std::vector<int> x0(dw + 1);
	for (int i = 0; i <= dw; i++)
		x0[i] = edge(i, w, dw);
	std::vector<uint32_t> sums((size_t)dw * channels);
	for (int dy = 0; dy < dh; dy++) {
		int y0 = edge(dy, h, dh), y1 = edge(dy + 1, h, dh);
		std::fill(sums.begin(), sums.end(), 0);
		for (int y = y0; y < y1; y++) {
			const uint8_t *row = src.Row(y);
			for (int i = 0; i < dw; i++)
				for (int x = x0[i]; x < x0[i + 1]; x++)
					if (colour)
						for (int c = 0; c < 3; c++)
							sums[3 * i + c] += row[3 * x + c];
					else
						sums[i] += PixelGrey(src, row, x);
		}
		uint8_t *out = dst.Row(dy);
		for (int i = 0; i < dw; i++) {
			uint32_t n = (uint32_t)(x0[i + 1] - x0[i]) * (y1 - y0);
			for (int c = 0; c < channels; c++)
				out[channels * i + c] = (uint8_t)((sums[channels * i + c] + n / 2) / n);
		}
	}
	if (src.Bits() == 1) {
		// a 1 bit page stays 1 bit (more than half black: black), as it was
		// binarized: it is read as it is, not binarized again
		Image bits = Image::Make(dw, dh, 1, dst.DpiX(), dst.DpiY());	// palette: 0 black
		for (int y = 0; y < dh; y++) {
			const uint8_t *g = dst.Row(y);
			uint8_t *o = bits.Row(y);
			for (int x = 0; x < dw; x++)
				if (g[x] >= 128)
					o[x >> 3] |= (uint8_t)(0x80 >> (x & 7));
		}
		return bits;
	}
	return dst;
}

namespace {

void ScaleBox(Box &b, double factor)
{
	if (b.left < 0)
		return;	// no box
	b.left = (int)std::lround(b.left * factor);
	b.top = (int)std::lround(b.top * factor);
	b.right = (int)std::lround(b.right * factor);
	b.bottom = (int)std::lround(b.bottom * factor);
}

void ScaleBlocks(std::vector<Block> &blocks, double factor)
{
	for (Block &b : blocks) {
		for (Line &l : b.paragraph.lines)
			for (Glyph &g : l.glyphs)
				ScaleBox(g.box, factor);
		if (b.picture)
			ScaleBox(b.picture->box, factor);
		if (b.table)
			for (Cell &c : b.table->cells)
				ScaleBlocks(c.blocks, factor);
	}
}

} // namespace

void ScaleBoxes(Page &page, double factor)
{
	for (Section &s : page.sections)
		for (Column &c : s.columns)
			ScaleBlocks(c.blocks, factor);
	page.imageWidth = (int)std::lround(page.imageWidth * factor);
	page.imageHeight = (int)std::lround(page.imageHeight * factor);
}

Image CropRows(const Image &src, int top, int height)
{
	if (src.Empty())
		return src;
	top = std::max(0, std::min(top, src.Height() - 1));
	height = std::max(1, std::min(height, src.Height() - top));
	Image dst = Image::Make(src.Width(), height, src.Bits(), src.DpiX(), src.DpiY());
	if (src.Bits() <= 8)
		memcpy(const_cast<uint8_t *>(dst.Palette()), src.Palette(), (size_t)4 << src.Bits());
	for (int y = 0; y < height; y++)
		memcpy(dst.Row(y), src.Row(top + y), src.Stride());
	return dst;
}

Image CropRect(const Image &src, int left, int top, int width, int height)
{
	if (src.Empty())
		return src;
	left = std::max(0, std::min(left, src.Width() - 1));
	top = std::max(0, std::min(top, src.Height() - 1));
	width = std::max(1, std::min(width, src.Width() - left));
	height = std::max(1, std::min(height, src.Height() - top));
	int bits = src.Bits();
	Image dst = Image::Make(width, height, bits, src.DpiX(), src.DpiY());
	if (bits <= 8)
		memcpy(const_cast<uint8_t *>(dst.Palette()), src.Palette(), (size_t)4 << bits);
	for (int y = 0; y < height; y++) {
		const uint8_t *from = src.Row(top + y);
		uint8_t *to = dst.Row(y);
		if (bits == 1) {
			memset(to, 0, dst.Stride());
			for (int x = 0; x < width; x++)
				if (from[(left + x) >> 3] & (0x80 >> ((left + x) & 7)))
					to[x >> 3] |= 0x80 >> (x & 7);
		} else
			memcpy(to, from + (size_t)left * bits / 8, (size_t)width * bits / 8);
	}
	return dst;
}

Image KeepRect(const Image &src, int left, int top, int width, int height)
{
	Image dst = src;
	if (dst.Empty())
		return dst;
	int w = dst.Width(), h = dst.Height(), bits = dst.Bits();
	int right = std::min(w, left + width), bottom = std::min(h, top + height);
	left = std::max(0, left);
	top = std::max(0, top);
	// paper: white, or the palette's brightest entry
	int paper = 255;
	if (bits == 8) {
		const uint8_t *pal = dst.Palette();
		int best = -1;
		for (int i = 0; i < 256; i++) {
			int v = pal[4 * i] + pal[4 * i + 1] + pal[4 * i + 2];
			if (v > best) {
				best = v;
				paper = i;
			}
		}
	}
	for (int y = 0; y < h; y++) {
		uint8_t *row = dst.Row(y);
		bool inside = y >= top && y < bottom;
		for (int x = 0; x < w; x++) {
			if (inside && x >= left && x < right)
				continue;
			if (bits == 1)
				row[x >> 3] |= 0x80 >> (x & 7);	// palette entry 0 is black
			else if (bits == 8)
				row[x] = (uint8_t)paper;
			else
				memset(row + 3 * x, 255, 3);
		}
	}
	dst.jpeg.clear();
	return dst;
}

int InkiestBand(const Image &img, int height)
{
	int h = img.Height(), w = img.Width();
	if (img.Empty() || height >= h)
		return 0;
	std::vector<long> ink(h + 1, 0);
	int step = std::max(1, w / 800);	// a sample of the columns is enough
	for (int y = 0; y < h; y++) {
		const uint8_t *row = img.Row(y);
		long n = 0;
		for (int x = 0; x < w; x += step)
			n += PixelGrey(img, row, x) < 128;
		ink[y + 1] = ink[y] + n;
	}
	int best = 0;
	long most = -1;
	for (int y = 0; y + height <= h; y += std::max(1, height / 16)) {
		long n = ink[y + height] - ink[y];
		if (n > most) {
			most = n;
			best = y;
		}
	}
	return best;
}

} // namespace rdoc
