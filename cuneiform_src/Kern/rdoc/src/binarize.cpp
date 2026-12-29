// Grey and colour pages made black and white before the recognizer sees
// them. Cuneiform's own threshold (Kronrod's, in RIMAGE) was made for
// evenly lit office scans of the 1990s: on grey scans of old print and on
// colour pages it makes the strokes too bold, so that letters run into each
// other. Measured on 20 pages of each of the newer test sets (zones), the
// characters read right were 39% / 69% / 81% with it, 88% / 85% / 95%
// with one Otsu threshold and 79% / 84% / 97% with Sauvola's.
//
// Which is better depends on how sharp the page is. A blurred scan (old
// print, a typewriter) has strokes whose middle alone is dark: Sauvola's
// threshold, below the local mean, keeps only that middle and breaks
// letters ("m" read as "rn"); one threshold between paper and ink keeps
// them whole. A sharp page (a page rendered from a PDF, a clean scan of
// small print) has ink almost black and grey only at its edges: there a
// threshold half way to the paper makes letters run together, and
// Sauvola's keeps them apart. Auto tells them by the share of the ink
// (the pixels below Otsu's threshold) in its paler half: about 0.3 on
// rendered pages, 0.85 and more on the blurred scans.
#include "rdoc_own.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace rdoc {

namespace {

const double kBlurredInk = 0.6;

// The page as grey levels, a row after another (top first).
std::vector<uint8_t> GreyOf(const Image &img)
{
	const int w = img.Width(), h = img.Height();
	std::vector<uint8_t> grey((size_t)w * h);
	for (int y = 0; y < h; y++) {
		const uint8_t *row = img.Row(y);
		uint8_t *g = &grey[(size_t)y * w];
		for (int x = 0; x < w; x++)
			g[x] = (uint8_t)PixelGrey(img, row, x);
	}
	return grey;
}

// Sauvola: white where the grey is above mean * (1 + k (sd / 128 - 1)) of
// the window around it (cut at the page's edges). Sums down the columns
// of the window's rows, slid down the page, and along each row.
void Sauvola(std::vector<uint8_t> &grey, int w, int h, int win, double k)
{
	const int r = win / 2;
	std::vector<uint32_t> col(w, 0);
	std::vector<uint64_t> col2(w, 0);
	auto add = [&](int y, int sign) {
		const uint8_t *g = &grey[(size_t)y * w];
		for (int x = 0; x < w; x++) {
			col[x] += sign * g[x];
			col2[x] += sign * (int64_t)(g[x] * g[x]);
		}
	};
	std::vector<uint8_t> out(grey.size());
	int top = 0, bottom = -1;	// the rows in col
	for (int y = 0; y < h; y++) {
		int want0 = std::max(0, y - r), want1 = std::min(h - 1, y + r);
		while (bottom < want1)
			add(++bottom, 1);
		while (top < want0)
			add(top++, -1);
		const int rows = bottom - top + 1;
		const uint8_t *g = &grey[(size_t)y * w];
		uint8_t *o = &out[(size_t)y * w];
		uint64_t s = 0, s2 = 0;
		int left = 0, right = -1;
		for (int x = 0; x < w; x++) {
			int want0x = std::max(0, x - r), want1x = std::min(w - 1, x + r);
			while (right < want1x) {
				right++;
				s += col[right];
				s2 += col2[right];
			}
			while (left < want0x) {
				s -= col[left];
				s2 -= col2[left];
				left++;
			}
			double n = (double)rows * (right - left + 1);
			double mean = s / n, var = s2 / n - mean * mean;
			double sd = var > 0 ? std::sqrt(var) : 0;
			o[x] = g[x] > mean * (1 + k * (sd / 128 - 1)) ? 255 : 0;
		}
	}
	grey.swap(out);
}

} // namespace

Image Binarize(const Image &img, Binarization method, int windowPx)
{
	const int w = img.Width(), h = img.Height();
	if (img.Empty() || w <= 0 || h <= 0 || img.Bits() == 1)
		return img;
	std::vector<uint8_t> grey = GreyOf(img);
	int hist[256] = {0};
	for (uint8_t v : grey)
		hist[v]++;
	const int t = OtsuThreshold(hist);
	int levels = 0;
	for (int v : hist)
		levels += v > 0;
	if (levels <= 2)	// black and white already (a prepared photo): as it is
		method = Binarization::Otsu;
	else if (method == Binarization::Auto) {
		long ink = 0, pale = 0;
		for (int v = 0; v <= t; v++) {
			ink += hist[v];
			if (v > t / 2)
				pale += hist[v];
		}
		method = pale > kBlurredInk * ink ? Binarization::Paper : Binarization::Sauvola;
	}
	switch (method) {
	case Binarization::Auto:
	case Binarization::Otsu:
		for (uint8_t &v : grey)
			v = v > t ? 255 : 0;
		break;
	case Binarization::Sauvola: {
		int win = windowPx;
		if (win <= 0) {
			int dpi = img.DpiX();
			if (dpi < 100 || dpi > 1200)
				dpi = 300;
			win = std::max(15, dpi / 6);
		}
		Sauvola(grey, w, h, win | 1, 0.2);
		break;
	}
	case Binarization::Paper:
		LevelPaper(grey, w, h);
		break;
	}
	Image bits = Image::Make(w, h, 1, img.DpiX(), img.DpiY());	// palette: 0 black
	for (int y = 0; y < h; y++) {
		const uint8_t *g = &grey[(size_t)y * w];
		uint8_t *o = bits.Row(y);
		for (int x = 0; x < w; x++)
			if (g[x])
				o[x >> 3] |= (uint8_t)(0x80 >> (x & 7));
	}
	return bits;
}

} // namespace rdoc

namespace rdoc {

int LetterHeight(const Image &img)
{
	const int w = img.Width(), h = img.Height();
	if (img.Empty() || w <= 0 || h <= 0)
		return 0;
	// ink: below Otsu's threshold (1 bit pages: black)
	std::vector<uint8_t> grey = GreyOf(img);
	int hist[256] = {0};
	for (uint8_t v : grey)
		hist[v]++;
	const int t = OtsuThreshold(hist);
	// the runs of ink of each row, joined to those they touch in the row above
	struct Run { int x0, x1, parent; };
	std::vector<Run> runs;
	std::vector<int> top, bottom, left, right;
	auto find = [&](int i) {
		while (runs[i].parent != i)
			i = runs[i].parent = runs[runs[i].parent].parent;
		return i;
	};
	size_t prev0 = 0, prev1 = 0;
	std::vector<int> rowOf;
	for (int y = 0; y < h; y++) {
		const uint8_t *g = &grey[(size_t)y * w];
		size_t cur0 = runs.size();
		for (int x = 0; x < w;) {
			if (g[x] > t) {
				x++;
				continue;
			}
			int x0 = x;
			while (x < w && g[x] <= t)
				x++;
			int id = (int)runs.size();
			runs.push_back({x0, x - 1, id});
			rowOf.push_back(y);
		}
		size_t cur1 = runs.size();
		for (size_t i = cur0, j = prev0; i < cur1; i++) {
			while (j < prev1 && runs[j].x1 < runs[i].x0 - 1)
				j++;
			for (size_t k = j; k < prev1 && runs[k].x0 <= runs[i].x1 + 1; k++) {
				int a = find((int)i), b = find((int)k);
				if (a != b)
					runs[std::max(a, b)].parent = std::min(a, b);
			}
		}
		prev0 = cur0;
		prev1 = cur1;
		if (runs.size() > 20000000)	// not a page of text
			return 0;
	}
	const size_t n = runs.size();
	top.assign(n, h);
	bottom.assign(n, -1);
	left.assign(n, w);
	right.assign(n, -1);
	for (size_t i = 0; i < n; i++) {
		int r = find((int)i);
		top[r] = std::min(top[r], rowOf[i]);
		bottom[r] = std::max(bottom[r], rowOf[i]);
		left[r] = std::min(left[r], runs[i].x0);
		right[r] = std::max(right[r], runs[i].x1);
	}
	// letters: not specks, rules, pictures or whole words run together
	std::vector<int> heights;
	for (size_t i = 0; i < n; i++)
		if (runs[i].parent == (int)i) {
			int ch = bottom[i] - top[i] + 1, cw = right[i] - left[i] + 1;
			if (ch >= 4 && ch <= 300 && cw <= 3 * ch && cw * 6 >= ch)
				heights.push_back(ch);
		}
	if (heights.size() < 20)
		return 0;
	std::nth_element(heights.begin(), heights.begin() + heights.size() / 2, heights.end());
	return heights[heights.size() / 2];
}

} // namespace rdoc
