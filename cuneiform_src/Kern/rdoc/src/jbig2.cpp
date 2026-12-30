// JBIG2 (ITU-T T.88) decoder: generic, generic refinement, symbol
// dictionary, text, pattern dictionary and halftone segments, arithmetic
// or Huffman coded, and MMR; the page composed of their regions, striped
// or not. Used for PDF's JBIG2Decode (embedded streams, with their
// globals) and for JBIG2 files of one or more pages.
//
// The context of a pixel is formed from its neighbours in the standard's
// order for generic regions; for refinement regions in an order of our own.
// Any order would do, as long as the fixed contexts of typical prediction
// (TPGDON, TPGRON) land on the patterns the standard means.
#include "rdoc_own.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <unordered_map>

namespace rdoc {

namespace {

struct Fail
{
	std::string msg;
};

[[noreturn]] void Throw(const std::string &msg)
{
	throw Fail{msg};
}

// ---------------------------------------------------------------- bitmaps

// A bitmap, a byte a pixel (1 is black).
struct Bitmap
{
	int w = 0, h = 0;
	std::vector<uint8_t> px;

	int Get(int64_t x, int64_t y) const
	{
		return x >= 0 && y >= 0 && x < w && y < h ? px[(size_t)y * w + (size_t)x] : 0;
	}
	// (a bitmap may have no pixels: no indexing of an empty vector)
	uint8_t *Row(int y) { return px.data() + (size_t)y * w; }
	const uint8_t *Row(int y) const { return px.data() + (size_t)y * w; }

	// Draws src with its top left at (x, y): 0 OR, 1 AND, 2 XOR, 3 XNOR,
	// 4 REPLACE.
	void Compose(const Bitmap &src, int64_t x, int64_t y, int op)
	{
		int64_t x0 = std::max<int64_t>(x, 0), x1 = std::min<int64_t>(x + src.w, w);
		int64_t y0 = std::max<int64_t>(y, 0), y1 = std::min<int64_t>(y + src.h, h);
		if (x0 >= x1 || y0 >= y1)
			return;
		size_t n = (size_t)(x1 - x0);
		for (int64_t dy = y0; dy < y1; dy++) {
			const uint8_t *s = src.Row((int)(dy - y)) + (x0 - x);
			uint8_t *d = Row((int)dy) + x0;
			switch (op) {
			case 0: for (size_t i = 0; i < n; i++) d[i] |= s[i]; break;
			case 1: for (size_t i = 0; i < n; i++) d[i] &= s[i]; break;
			case 2: for (size_t i = 0; i < n; i++) d[i] ^= s[i]; break;
			case 3: for (size_t i = 0; i < n; i++) d[i] = (uint8_t)((d[i] ^ s[i]) ^ 1); break;
			default: memcpy(d, s, n); break;
			}
		}
	}

	Bitmap Sub(int x, int y, int sw, int sh) const
	{
		Bitmap b;
		b.w = sw;
		b.h = sh;
		b.px.assign((size_t)sw * sh, 0);
		for (int r = 0; r < sh; r++)
			for (int c = 0; c < sw; c++)
				b.px[(size_t)r * sw + c] = (uint8_t)Get((int64_t)x + c, (int64_t)y + r);
		return b;
	}
};

typedef std::shared_ptr<const Bitmap> Symbol;

// ------------------------------------------------------- byte reader

class Reader
{
public:
	Reader(const uint8_t *p, size_t n) : p_(p), n_(n) {}
	size_t Left() const { return n_ - pos_; }
	size_t Pos() const { return pos_; }
	const uint8_t *Here() const { return p_ + pos_; }
	void Need(size_t k) const
	{
		if (Left() < k)
			Throw("segment cut short");
	}
	uint8_t U8() { Need(1); return p_[pos_++]; }
	int8_t I8() { return (int8_t)U8(); }
	uint16_t U16() { Need(2); uint16_t v = (uint16_t)(p_[pos_] << 8 | p_[pos_ + 1]); pos_ += 2; return v; }
	uint32_t U32()
	{
		Need(4);
		uint32_t v = (uint32_t)p_[pos_] << 24 | (uint32_t)p_[pos_ + 1] << 16 | (uint32_t)p_[pos_ + 2] << 8 | p_[pos_ + 3];
		pos_ += 4;
		return v;
	}
	int32_t I32() { return (int32_t)U32(); }
	void Skip(size_t k) { Need(k); pos_ += k; }
private:
	const uint8_t *p_;
	size_t n_, pos_ = 0;
};

// ------------------------------------------------------- bit reader

// Most significant bit first, for Huffman codes and MMR.
class Bits
{
public:
	Bits(const uint8_t *p, size_t n) : p_(p), n_(n) {}
	// k <= 32 bits ahead, zeros past the end
	uint32_t Peek(int k) const
	{
		size_t b = pos_ >> 3;
		uint64_t v = 0;
		for (int i = 0; i < 5; i++)
			v = v << 8 | (b + i < n_ ? p_[b + i] : 0);
		return (uint32_t)((v >> (40 - (int)(pos_ & 7) - k)) & ((1ull << k) - 1));
	}
	void Skip(size_t k) { pos_ += k; }
	// k <= 32 bits, which must be in the data
	uint32_t Read(int k)
	{
		if (k == 0)
			return 0;
		if (pos_ + k > n_ * 8)
			Throw("data cut short");
		uint32_t v = Peek(k);
		pos_ += k;
		return v;
	}
	int Bit() { return (int)Read(1); }
	void Align() { pos_ = (pos_ + 7) & ~(size_t)7; }
	// byte data at the (aligned) position
	const uint8_t *Here() const { return p_ + std::min(pos_ >> 3, n_); }
	size_t BytesLeft() const { return n_ - std::min(pos_ >> 3, n_); }
	void SkipBytes(size_t k) { pos_ += k * 8; }
	size_t BytePos() const { return (pos_ + 7) >> 3; }
	bool Past() const { return pos_ > n_ * 8; }
private:
	const uint8_t *p_;
	size_t n_, pos_ = 0;
};

// ------------------------------------------------------- MQ decoder (Annex E)

struct Cx
{
	uint8_t i = 0, mps = 0;
};

struct QeEntry
{
	uint16_t qe;
	uint8_t nmps, nlps, sw;
};

const QeEntry kQe[47] = {
	{0x5601, 1, 1, 1}, {0x3401, 2, 6, 0}, {0x1801, 3, 9, 0}, {0x0AC1, 4, 12, 0},
	{0x0521, 5, 29, 0}, {0x0221, 38, 33, 0}, {0x5601, 7, 6, 1}, {0x5401, 8, 14, 0},
	{0x4801, 9, 14, 0}, {0x3801, 10, 14, 0}, {0x3001, 11, 17, 0}, {0x2401, 12, 18, 0},
	{0x1C01, 13, 20, 0}, {0x1601, 29, 21, 0}, {0x5601, 15, 14, 1}, {0x5401, 16, 14, 0},
	{0x5101, 17, 15, 0}, {0x4801, 18, 16, 0}, {0x3801, 19, 17, 0}, {0x3401, 20, 18, 0},
	{0x3001, 21, 19, 0}, {0x2801, 22, 19, 0}, {0x2401, 23, 20, 0}, {0x2201, 24, 21, 0},
	{0x1C01, 25, 22, 0}, {0x1801, 26, 23, 0}, {0x1601, 27, 24, 0}, {0x1401, 28, 25, 0},
	{0x1201, 29, 26, 0}, {0x1101, 30, 27, 0}, {0x0AC1, 31, 28, 0}, {0x09C1, 32, 29, 0},
	{0x08A1, 33, 30, 0}, {0x0521, 34, 31, 0}, {0x0441, 35, 32, 0}, {0x02A1, 36, 33, 0},
	{0x0221, 37, 34, 0}, {0x0141, 38, 35, 0}, {0x0111, 39, 36, 0}, {0x0085, 40, 37, 0},
	{0x0049, 41, 38, 0}, {0x0025, 42, 39, 0}, {0x0015, 43, 40, 0}, {0x0009, 44, 41, 0},
	{0x0005, 45, 42, 0}, {0x0001, 45, 43, 0}, {0x5601, 46, 46, 0},
};

class Mq
{
public:
	Mq(const uint8_t *d, size_t n) : d_(d), n_(n)
	{
		chigh_ = At(0);
		clow_ = 0;
		ByteIn();
		chigh_ = ((chigh_ << 7) & 0xFFFF) | ((clow_ >> 9) & 0x7F);
		clow_ = (clow_ << 7) & 0xFFFF;
		ct_ -= 7;
		a_ = 0x8000;
	}

	int Bit(Cx &cx)
	{
		const QeEntry &q = kQe[cx.i];
		uint32_t qe = q.qe;
		int d;
		a_ -= qe;
		if (chigh_ < qe) {
			if (a_ < qe) {
				a_ = qe;
				d = cx.mps;
				cx.i = q.nmps;
			} else {
				a_ = qe;
				d = 1 ^ cx.mps;
				if (q.sw)
					cx.mps = (uint8_t)d;
				cx.i = q.nlps;
			}
		} else {
			chigh_ -= qe;
			if (a_ & 0x8000)
				return cx.mps;
			if (a_ < qe) {
				d = 1 ^ cx.mps;
				if (q.sw)
					cx.mps = (uint8_t)d;
				cx.i = q.nlps;
			} else {
				d = cx.mps;
				cx.i = q.nmps;
			}
		}
		do {
			if (ct_ == 0)
				ByteIn();
			a_ <<= 1;
			chigh_ = ((chigh_ << 1) & 0xFFFF) | ((clow_ >> 15) & 1);
			clow_ = (clow_ << 1) & 0xFFFF;
			ct_--;
		} while (!(a_ & 0x8000));
		return d;
	}

private:
	// past the end the data reads as 0xFF, as the standard has it
	uint32_t At(size_t i) const { return i < n_ ? d_[i] : 0xFF; }
	void ByteIn()
	{
		if (At(bp_) == 0xFF) {
			if (At(bp_ + 1) > 0x8F) {
				clow_ += 0xFF00;
				ct_ = 8;
			} else {
				bp_++;
				clow_ += At(bp_) << 9;
				ct_ = 7;
			}
		} else {
			bp_++;
			clow_ += At(bp_) << 8;
			ct_ = 8;
		}
		if (clow_ > 0xFFFF) {
			chigh_ += clow_ >> 16;
			clow_ &= 0xFFFF;
		}
	}

	const uint8_t *d_;
	size_t n_, bp_ = 0;
	uint32_t chigh_ = 0, clow_ = 0, a_ = 0;
	int ct_ = 0;
};

// Integer arithmetic decoding (A.2); false for OOB.
struct IntCx
{
	Cx cx[512];
};

bool DecodeInt(Mq &mq, IntCx &c, int64_t &v)
{
	int prev = 1;
	auto bit = [&]() {
		int d = mq.Bit(c.cx[prev]);
		prev = prev < 256 ? (prev << 1) | d : (((prev << 1) | d) & 511) | 256;
		return d;
	};
	auto bits = [&](int n) {
		int64_t r = 0;
		for (int i = 0; i < n; i++)
			r = (r << 1) | bit();
		return r;
	};
	int s = bit();
	int64_t val;
	if (!bit())
		val = bits(2);
	else if (!bit())
		val = bits(4) + 4;
	else if (!bit())
		val = bits(6) + 20;
	else if (!bit())
		val = bits(8) + 84;
	else if (!bit())
		val = bits(12) + 340;
	else
		val = bits(32) + 4436;
	if (s && val == 0)
		return false;
	v = s ? -val : val;
	return true;
}

// IAID (A.3)
uint32_t DecodeId(Mq &mq, std::vector<Cx> &cx, int len)
{
	uint32_t prev = 1;
	for (int i = 0; i < len; i++)
		prev = (prev << 1) | (uint32_t)mq.Bit(cx[prev]);
	return prev - (1u << len);
}

int CeilLog2(uint64_t n)
{
	int k = 0;
	while (((uint64_t)1 << k) < n)
		k++;
	return k;
}

// ------------------------------------------------------- Huffman tables (Annex B)

struct HuffLine
{
	int64_t low;
	int preflen, rangelen;
	char kind;	// 'N' normal, 'L' lower range, 'U' upper range, 'O' out of band
	uint32_t code;
};

struct Huffman
{
	std::vector<HuffLine> lines;
	std::unordered_map<uint64_t, uint32_t> index;	// preflen << 32 | code -> line
	int maxLen = 0;

	// B.3: codes by prefix length, then line order
	void Assign()
	{
		maxLen = 0;
		for (const HuffLine &l : lines)
			maxLen = std::max(maxLen, l.preflen);
		if (maxLen > 32)
			Throw("Huffman code longer than 32 bits");
		std::vector<uint32_t> count(maxLen + 1, 0);
		for (const HuffLine &l : lines)
			if (l.preflen)
				count[l.preflen]++;
		uint32_t first = 0;
		index.clear();
		for (int len = 1; len <= maxLen; len++) {
			first = (first + count[len - 1]) << 1;
			if (len == 1)
				first = 0;
			uint32_t code = first;
			for (size_t i = 0; i < lines.size(); i++)
				if (lines[i].preflen == len) {
					lines[i].code = code++;
					index[(uint64_t)len << 32 | lines[i].code] = (uint32_t)i;
				}
		}
	}

	// false for OOB
	bool Decode(Bits &b, int64_t &v) const
	{
		uint32_t code = 0;
		for (int len = 1; len <= maxLen; len++) {
			code = (code << 1) | (uint32_t)b.Bit();
			auto it = index.find((uint64_t)len << 32 | code);
			if (it == index.end())
				continue;
			const HuffLine &l = lines[it->second];
			switch (l.kind) {
			case 'O': return false;
			case 'L': v = l.low - (int64_t)b.Read(32); return true;
			case 'U': v = l.low + (int64_t)b.Read(32); return true;
			default: v = l.low + (int64_t)b.Read(l.rangelen); return true;
			}
		}
		Throw("bad Huffman code");
	}
};

struct StdLine
{
	int32_t low;
	uint8_t preflen, rangelen;
	char kind;
};

// Tables B.1 to B.15: RANGELOW, PREFLEN, RANGELEN
thread_local const std::vector<StdLine> kStdTables[15] = {
	{{0, 1, 4, 'N'}, {16, 2, 8, 'N'}, {272, 3, 16, 'N'}, {65808, 3, 32, 'U'}},
	{{0, 1, 0, 'N'}, {1, 2, 0, 'N'}, {2, 3, 0, 'N'}, {3, 4, 3, 'N'}, {11, 5, 6, 'N'}, {75, 6, 32, 'U'},
	 {0, 6, 0, 'O'}},
	{{-256, 8, 8, 'N'}, {0, 1, 0, 'N'}, {1, 2, 0, 'N'}, {2, 3, 0, 'N'}, {3, 4, 3, 'N'}, {11, 5, 6, 'N'},
	 {-257, 8, 32, 'L'}, {75, 7, 32, 'U'}, {0, 6, 0, 'O'}},
	{{1, 1, 0, 'N'}, {2, 2, 0, 'N'}, {3, 3, 0, 'N'}, {4, 4, 3, 'N'}, {12, 5, 6, 'N'}, {76, 5, 32, 'U'}},
	{{-255, 7, 8, 'N'}, {1, 1, 0, 'N'}, {2, 2, 0, 'N'}, {3, 3, 0, 'N'}, {4, 4, 3, 'N'}, {12, 5, 6, 'N'},
	 {-256, 7, 32, 'L'}, {76, 6, 32, 'U'}},
	{{-2048, 5, 10, 'N'}, {-1024, 4, 9, 'N'}, {-512, 4, 8, 'N'}, {-256, 4, 7, 'N'}, {-128, 5, 6, 'N'},
	 {-64, 5, 5, 'N'}, {-32, 4, 5, 'N'}, {0, 2, 7, 'N'}, {128, 3, 7, 'N'}, {256, 3, 8, 'N'},
	 {512, 4, 9, 'N'}, {1024, 4, 10, 'N'}, {-2049, 6, 32, 'L'}, {2048, 6, 32, 'U'}},
	{{-1024, 4, 9, 'N'}, {-512, 3, 8, 'N'}, {-256, 4, 7, 'N'}, {-128, 5, 6, 'N'}, {-64, 5, 5, 'N'},
	 {-32, 4, 5, 'N'}, {0, 4, 5, 'N'}, {32, 5, 5, 'N'}, {64, 5, 6, 'N'}, {128, 4, 7, 'N'},
	 {256, 3, 8, 'N'}, {512, 3, 9, 'N'}, {1024, 3, 10, 'N'}, {-1025, 5, 32, 'L'}, {2048, 5, 32, 'U'}},
	{{-15, 8, 3, 'N'}, {-7, 9, 1, 'N'}, {-5, 8, 1, 'N'}, {-3, 9, 0, 'N'}, {-2, 7, 0, 'N'},
	 {-1, 4, 0, 'N'}, {0, 2, 1, 'N'}, {2, 5, 0, 'N'}, {3, 6, 0, 'N'}, {4, 3, 4, 'N'}, {20, 6, 1, 'N'},
	 {22, 4, 4, 'N'}, {38, 4, 5, 'N'}, {70, 5, 6, 'N'}, {134, 5, 7, 'N'}, {262, 6, 7, 'N'},
	 {390, 7, 8, 'N'}, {646, 6, 10, 'N'}, {-16, 9, 32, 'L'}, {1670, 9, 32, 'U'}, {0, 2, 0, 'O'}},
	{{-31, 8, 4, 'N'}, {-15, 9, 2, 'N'}, {-11, 8, 2, 'N'}, {-7, 9, 1, 'N'}, {-5, 7, 1, 'N'},
	 {-3, 4, 1, 'N'}, {-1, 3, 1, 'N'}, {1, 3, 1, 'N'}, {3, 5, 1, 'N'}, {5, 6, 1, 'N'}, {7, 3, 5, 'N'},
	 {39, 6, 2, 'N'}, {43, 4, 5, 'N'}, {75, 4, 6, 'N'}, {139, 5, 7, 'N'}, {267, 5, 8, 'N'},
	 {523, 6, 8, 'N'}, {779, 7, 9, 'N'}, {1291, 6, 11, 'N'}, {-32, 9, 32, 'L'}, {3339, 9, 32, 'U'},
	 {0, 2, 0, 'O'}},
	{{-21, 7, 4, 'N'}, {-5, 8, 0, 'N'}, {-4, 7, 0, 'N'}, {-3, 5, 0, 'N'}, {-2, 2, 2, 'N'},
	 {2, 5, 0, 'N'}, {3, 6, 0, 'N'}, {4, 7, 0, 'N'}, {5, 8, 0, 'N'}, {6, 2, 6, 'N'}, {70, 5, 5, 'N'},
	 {102, 6, 5, 'N'}, {134, 6, 6, 'N'}, {198, 6, 7, 'N'}, {326, 6, 8, 'N'}, {582, 6, 9, 'N'},
	 {1094, 6, 10, 'N'}, {2118, 7, 11, 'N'}, {-22, 8, 32, 'L'}, {4166, 8, 32, 'U'}, {0, 2, 0, 'O'}},
	{{1, 1, 0, 'N'}, {2, 2, 1, 'N'}, {4, 4, 0, 'N'}, {5, 4, 1, 'N'}, {7, 5, 1, 'N'}, {9, 5, 2, 'N'},
	 {13, 6, 2, 'N'}, {17, 7, 2, 'N'}, {21, 7, 3, 'N'}, {29, 7, 4, 'N'}, {45, 7, 5, 'N'},
	 {77, 7, 6, 'N'}, {141, 7, 32, 'U'}},
	{{1, 1, 0, 'N'}, {2, 2, 0, 'N'}, {3, 3, 1, 'N'}, {5, 5, 0, 'N'}, {6, 5, 1, 'N'}, {8, 6, 1, 'N'},
	 {10, 7, 0, 'N'}, {11, 7, 1, 'N'}, {13, 7, 2, 'N'}, {17, 7, 3, 'N'}, {25, 7, 4, 'N'},
	 {41, 8, 5, 'N'}, {73, 8, 32, 'U'}},
	{{1, 1, 0, 'N'}, {2, 3, 0, 'N'}, {3, 4, 0, 'N'}, {4, 5, 0, 'N'}, {5, 4, 1, 'N'}, {7, 3, 3, 'N'},
	 {15, 6, 1, 'N'}, {17, 6, 2, 'N'}, {21, 6, 3, 'N'}, {29, 6, 4, 'N'}, {45, 6, 5, 'N'},
	 {77, 7, 6, 'N'}, {141, 7, 32, 'U'}},
	{{-2, 3, 0, 'N'}, {-1, 3, 0, 'N'}, {0, 1, 0, 'N'}, {1, 3, 0, 'N'}, {2, 3, 0, 'N'}},
	{{-24, 7, 4, 'N'}, {-8, 6, 2, 'N'}, {-4, 5, 1, 'N'}, {-2, 4, 0, 'N'}, {-1, 3, 0, 'N'},
	 {0, 1, 0, 'N'}, {1, 3, 0, 'N'}, {2, 4, 0, 'N'}, {3, 5, 1, 'N'}, {5, 6, 2, 'N'}, {9, 7, 4, 'N'},
	 {-25, 7, 32, 'L'}, {25, 7, 32, 'U'}},
};

// Table B.n
const Huffman &Std(int n)
{
	thread_local static const std::vector<Huffman> tables = [] {
		std::vector<Huffman> v(15);
		for (int t = 0; t < 15; t++) {
			for (const StdLine &l : kStdTables[t])
				v[t].lines.push_back({l.low, l.preflen, l.rangelen, l.kind, 0});
			v[t].Assign();
		}
		return v;
	}();
	return tables[n - 1];
}

// ------------------------------------------------------- MMR (T.6)

struct RunCode
{
	const char *bits;
	int run;
};

thread_local const RunCode kWhiteCodes[] = {
	{"00110101", 0}, {"000111", 1}, {"0111", 2}, {"1000", 3}, {"1011", 4}, {"1100", 5}, {"1110", 6},
	{"1111", 7}, {"10011", 8}, {"10100", 9}, {"00111", 10}, {"01000", 11}, {"001000", 12},
	{"000011", 13}, {"110100", 14}, {"110101", 15}, {"101010", 16}, {"101011", 17}, {"0100111", 18},
	{"0001100", 19}, {"0001000", 20}, {"0010111", 21}, {"0000011", 22}, {"0000100", 23},
	{"0101000", 24}, {"0101011", 25}, {"0010011", 26}, {"0100100", 27}, {"0011000", 28},
	{"00000010", 29}, {"00000011", 30}, {"00011010", 31}, {"00011011", 32}, {"00010010", 33},
	{"00010011", 34}, {"00010100", 35}, {"00010101", 36}, {"00010110", 37}, {"00010111", 38},
	{"00101000", 39}, {"00101001", 40}, {"00101010", 41}, {"00101011", 42}, {"00101100", 43},
	{"00101101", 44}, {"00000100", 45}, {"00000101", 46}, {"00001010", 47}, {"00001011", 48},
	{"01010010", 49}, {"01010011", 50}, {"01010100", 51}, {"01010101", 52}, {"00100100", 53},
	{"00100101", 54}, {"01011000", 55}, {"01011001", 56}, {"01011010", 57}, {"01011011", 58},
	{"01001010", 59}, {"01001011", 60}, {"00110010", 61}, {"00110011", 62}, {"00110100", 63},
	{"11011", 64}, {"10010", 128}, {"010111", 192}, {"0110111", 256}, {"00110110", 320},
	{"00110111", 384}, {"01100100", 448}, {"01100101", 512}, {"01101000", 576}, {"01100111", 640},
	{"011001100", 704}, {"011001101", 768}, {"011010010", 832}, {"011010011", 896},
	{"011010100", 960}, {"011010101", 1024}, {"011010110", 1088}, {"011010111", 1152},
	{"011011000", 1216}, {"011011001", 1280}, {"011011010", 1344}, {"011011011", 1408},
	{"010011000", 1472}, {"010011001", 1536}, {"010011010", 1600}, {"011000", 1664},
	{"010011011", 1728},
};

thread_local const RunCode kBlackCodes[] = {
	{"0000110111", 0}, {"010", 1}, {"11", 2}, {"10", 3}, {"011", 4}, {"0011", 5}, {"0010", 6},
	{"00011", 7}, {"000101", 8}, {"000100", 9}, {"0000100", 10}, {"0000101", 11}, {"0000111", 12},
	{"00000100", 13}, {"00000111", 14}, {"000011000", 15}, {"0000010111", 16}, {"0000011000", 17},
	{"0000001000", 18}, {"00001100111", 19}, {"00001101000", 20}, {"00001101100", 21},
	{"00000110111", 22}, {"00000101000", 23}, {"00000010111", 24}, {"00000011000", 25},
	{"000011001010", 26}, {"000011001011", 27}, {"000011001100", 28}, {"000011001101", 29},
	{"000001101000", 30}, {"000001101001", 31}, {"000001101010", 32}, {"000001101011", 33},
	{"000011010010", 34}, {"000011010011", 35}, {"000011010100", 36}, {"000011010101", 37},
	{"000011010110", 38}, {"000011010111", 39}, {"000001101100", 40}, {"000001101101", 41},
	{"000011011010", 42}, {"000011011011", 43}, {"000001010100", 44}, {"000001010101", 45},
	{"000001010110", 46}, {"000001010111", 47}, {"000001100100", 48}, {"000001100101", 49},
	{"000001010010", 50}, {"000001010011", 51}, {"000000100100", 52}, {"000000110111", 53},
	{"000000111000", 54}, {"000000100111", 55}, {"000000101000", 56}, {"000001011000", 57},
	{"000001011001", 58}, {"000000101011", 59}, {"000000101100", 60}, {"000001011010", 61},
	{"000001100110", 62}, {"000001100111", 63},
	{"0000001111", 64}, {"000011001000", 128}, {"000011001001", 192}, {"000001011011", 256},
	{"000000110011", 320}, {"000000110100", 384}, {"000000110101", 448}, {"0000001101100", 512},
	{"0000001101101", 576}, {"0000001001010", 640}, {"0000001001011", 704}, {"0000001001100", 768},
	{"0000001001101", 832}, {"0000001110010", 896}, {"0000001110011", 960}, {"0000001110100", 1024},
	{"0000001110101", 1088}, {"0000001110110", 1152}, {"0000001110111", 1216},
	{"0000001010010", 1280}, {"0000001010011", 1344}, {"0000001010100", 1408},
	{"0000001010101", 1472}, {"0000001011010", 1536}, {"0000001011011", 1600},
	{"0000001100100", 1664}, {"0000001100101", 1728},
};

// make-up codes of both colours
thread_local const RunCode kExtendedCodes[] = {
	{"00000001000", 1792}, {"00000001100", 1856}, {"00000001101", 1920}, {"000000010010", 1984},
	{"000000010011", 2048}, {"000000010100", 2112}, {"000000010101", 2176}, {"000000010110", 2240},
	{"000000010111", 2304}, {"000000011100", 2368}, {"000000011101", 2432}, {"000000011110", 2496},
	{"000000011111", 2560},
};

// The 13 bits ahead -> code length and run.
struct RunTable
{
	uint8_t len[8192];
	uint16_t run[8192];

	void Put(const RunCode &c)
	{
		int l = (int)strlen(c.bits);
		uint32_t code = 0;
		for (int i = 0; i < l; i++)
			code = code << 1 | (uint32_t)(c.bits[i] - '0');
		for (uint32_t k = code << (13 - l); k < (code + 1) << (13 - l); k++) {
			len[k] = (uint8_t)l;
			run[k] = (uint16_t)c.run;
		}
	}
	RunTable(const RunCode *codes, size_t n)
	{
		memset(len, 0, sizeof len);
		memset(run, 0, sizeof run);
		for (size_t i = 0; i < n; i++)
			Put(codes[i]);
		for (const RunCode &c : kExtendedCodes)
			Put(c);
	}
};

const RunTable &WhiteRuns()
{
	thread_local static const RunTable t(kWhiteCodes, sizeof kWhiteCodes / sizeof kWhiteCodes[0]);
	return t;
}

const RunTable &BlackRuns()
{
	thread_local static const RunTable t(kBlackCodes, sizeof kBlackCodes / sizeof kBlackCodes[0]);
	return t;
}

int MmrRun(Bits &b, bool black)
{
	const RunTable &t = black ? BlackRuns() : WhiteRuns();
	int total = 0;
	for (;;) {
		uint32_t p = b.Peek(13);
		if (!t.len[p])
			Throw("bad MMR run code");
		b.Skip(t.len[p]);
		total += t.run[p];
		if (t.run[p] < 64)
			return total;
		if (total > (1 << 24))
			Throw("bad MMR run");
	}
}

// Decodes w x h into out (1 black); stops at an EOFB, the rest white.
void Mmr(Bits &b, int w, int h, Bitmap &out)
{
	std::vector<int> ref = {w, w, w}, cur;
	cur.reserve(64);
	for (int y = 0; y < h; y++) {
		if (b.Peek(24) == 0x001001) {	// EOFB
			b.Skip(24);
			return;
		}
		if (b.Past())
			Throw("MMR data cut short");
		uint8_t *row = out.Row(y);
		cur.clear();
		auto change = [&cur](int p) {
			if (!cur.empty() && cur.back() == p)
				cur.pop_back();	// a run of nothing
			else
				cur.push_back(p);
		};
		auto fill = [&](int from, int to, int colour) {
			from = std::max(from, 0);
			to = std::min(to, w);
			if (colour)
				for (int x = from; x < to; x++)
					row[x] = 1;
		};
		int a0 = -1, colour = 0;
		size_t i = 0;
		long steps = 0;
		while (a0 < w) {
			if (++steps > 4L * w + 16)
				Throw("bad MMR data");
			// b1: the first change on the reference line right of a0 to the
			// colour opposite a0's; even entries turn black
			while (i > 0 && ref[i - 1] > a0)
				i--;
			while (i + 2 < ref.size() && (ref[i] <= a0 || (int)(i & 1) != colour))
				i++;
			int b1 = ref[i], b2 = ref[std::min(i + 1, ref.size() - 1)];
			uint32_t p = b.Peek(7);
			int a0s = std::max(a0, 0);
			if (p >> 6 == 1) {	// V0
				b.Skip(1);
				fill(a0s, b1, colour);
				change(b1);
				a0 = b1;
				colour ^= 1;
			} else if (p >> 4 == 1) {	// horizontal
				b.Skip(3);
				int r1 = MmrRun(b, colour != 0), r2 = MmrRun(b, colour == 0);
				int a1 = std::min(a0s + r1, w), a2 = std::min(a1 + r2, w);
				fill(a0s, a1, colour);
				fill(a1, a2, colour ^ 1);
				change(a1);
				change(a2);
				a0 = a2;
			} else if (p >> 3 == 1) {	// pass
				b.Skip(4);
				fill(a0s, b2, colour);
				a0 = b2;
			} else {
				int d;
				if (p >> 4 == 3) { d = 1; b.Skip(3); }
				else if (p >> 4 == 2) { d = -1; b.Skip(3); }
				else if (p >> 1 == 3) { d = 2; b.Skip(6); }
				else if (p >> 1 == 2) { d = -2; b.Skip(6); }
				else if (p == 3) { d = 3; b.Skip(7); }
				else if (p == 2) { d = -3; b.Skip(7); }
				else if (b.Peek(24) == 0x001001) {	// EOFB within a line
					b.Skip(24);
					return;
				} else
					Throw("bad MMR code");
				int a1 = std::clamp(b1 + d, a0s, w);
				fill(a0s, a1, colour);
				change(a1);
				a0 = a1;
				colour ^= 1;
			}
		}
		ref.swap(cur);
		ref.push_back(w);
		ref.push_back(w);
		ref.push_back(w);
	}
	// an EOFB may follow the last line
	if (b.Peek(24) == 0x001001)
		b.Skip(24);
}

// ------------------------------------------------------- the decoder

struct Segment
{
	uint32_t number = 0;
	int type = 0;
	uint32_t page = 0;
	std::vector<uint32_t> refs;
	const uint8_t *data = nullptr;
	size_t size = 0;
	bool unknownLength = false;
};

struct SymbolDict
{
	std::vector<Symbol> exported;
	bool retained = false;
	std::vector<Cx> gb, gr;	// contexts at its end, if retained
};

struct RegionInfo
{
	int w, h;
	int64_t x, y;
	int op;
};

// Arithmetic decoders of a text region (shared by the symbols of a
// dictionary that aggregates).
struct TextArith
{
	Mq *mq = nullptr;
	IntCx dt, fs, ds, it, ri, rdw, rdh, rdx, rdy;
	std::vector<Cx> id;
};

struct TextParams
{
	bool huff = false, refine = false;
	int w = 0, h = 0;
	uint32_t instances = 0;
	int logStrips = 0, refCorner = 1, combOp = 0, defPixel = 0, dsOffset = 0, rTemplate = 0;
	bool transposed = false;
	int rat[4] = {0, 0, 0, 0};
	const std::vector<Symbol> *syms = nullptr;
	int codeLen = 0;
	const Huffman *symCodes = nullptr;	// Huffman: null for codes of codeLen bits
	const Huffman *fs = nullptr, *ds = nullptr, *dt = nullptr, *rdw = nullptr, *rdh = nullptr,
		*rdx = nullptr, *rdy = nullptr, *rsize = nullptr;
};

enum { kTopLeft = 1, kTopRight = 3, kBottomLeft = 0, kBottomRight = 2 };

class Decoder
{
public:
	// Segments of a stream: sequential (embedded in PDF, or a sequential
	// file after its header) or random access (headers, then data).
	static void Parse(const uint8_t *p, size_t n, bool randomAccess, std::vector<Segment> &out);

	void Run(const Segment &s);
	bool HavePage() const { return havePage_; }
	void Result(Bilevel &out) const;

private:
	static void Check(int64_t w, int64_t h)
	{
		if (w < 0 || h < 0 || (w && h && (w > (1 << 24) || h > (1 << 24) || w * h > ((int64_t)1 << 28))))
			Throw("bitmap of impossible size");
	}
	Bitmap New(int64_t w, int64_t h, int v = 0)
	{
		Check(w, h);
		Spend(w * h / 4 + 1);
		Bitmap b;
		b.w = (int)w;
		b.h = (int)h;
		b.px.assign((size_t)(w * h), (uint8_t)v);
		return b;
	}
	void Spend(int64_t n)
	{
		work_ -= n;
		if (work_ < 0)
			Throw("too much work for one image");
	}

	Bitmap Generic(Mq &mq, std::vector<Cx> &cx, int w, int h, int tmpl, bool tpgdon, const int *at,
		const Bitmap *skip = nullptr);
	Bitmap Refine(Mq &mq, std::vector<Cx> &cx, int w, int h, int tmpl, const Bitmap &ref, int64_t dx, int64_t dy,
		bool tpgron, const int *at);
	Bitmap MmrBitmap(Bits &b, int w, int h)
	{
		Bitmap out = New(w, h);
		Spend((int64_t)w * h);
		Mmr(b, w, h, out);
		return out;
	}
	Bitmap Text(const TextParams &p, Bits *bits, TextArith *ta, std::vector<Cx> &gr);

	RegionInfo Region(Reader &r);
	void Place(const Bitmap &b, const RegionInfo &ri);

	void PageInfo(const Segment &s);
	void GenericRegion(const Segment &s);
	void RefinementRegion(const Segment &s);
	void SymbolDictionary(const Segment &s);
	void TextRegion(const Segment &s);
	void PatternDictionary(const Segment &s);
	void HalftoneRegion(const Segment &s);
	void Table(const Segment &s);

	std::map<uint32_t, int> types_;	// segments seen
	std::map<uint32_t, std::shared_ptr<SymbolDict>> dicts_;
	std::map<uint32_t, std::vector<Bitmap>> patterns_;
	std::map<uint32_t, std::shared_ptr<Huffman>> tables_;
	std::map<uint32_t, Bitmap> regions_;	// intermediate results

	bool havePage_ = false, unknownHeight_ = false, pageDone_ = false;
	Bitmap page_;
	int defPixel_ = 0, dpiX_ = 0, dpiY_ = 0;
	// pixels decoded or drawn, about: a little for the dictionaries before
	// the page, then 32 pages' worth, which no honest file comes near
	int64_t work_ = (int64_t)1 << 26;
};

void Decoder::Parse(const uint8_t *p, size_t n, bool randomAccess, std::vector<Segment> &out)
{
	Reader r(p, n);
	std::vector<size_t> lengths;
	size_t first = out.size();
	while (r.Left() > 0) {
		if (r.Left() < 11)
			break;	// padding
		Segment s;
		s.number = r.U32();
		uint8_t flags = r.U8();
		s.type = flags & 63;
		uint8_t rb = r.U8();
		uint32_t count = rb >> 5;
		if (count == 7) {
			uint32_t v = (uint32_t)rb << 24 | (uint32_t)r.U8() << 16 | (uint32_t)r.U8() << 8 | r.U8();
			count = v & 0x1FFFFFFF;
			if (count > r.Left())
				Throw("bad segment header");
			r.Skip((count + 8) / 8);	// retention flags
		} else if (count > 4)
			Throw("bad segment header");
		int refSize = s.number <= 256 ? 1 : s.number <= 65536 ? 2 : 4;
		r.Need((size_t)count * refSize);
		for (uint32_t i = 0; i < count; i++)
			s.refs.push_back(refSize == 1 ? r.U8() : refSize == 2 ? r.U16() : r.U32());
		s.page = flags & 64 ? r.U32() : r.U8();
		uint32_t length = r.U32();
		if (randomAccess) {
			lengths.push_back(length);
			out.push_back(s);
			if (s.type == 51)
				break;
			continue;
		}
		size_t start = r.Pos();
		if (length == 0xFFFFFFFF) {
			// only an immediate generic region: its data ends with a marker
			// and the row count
			if (s.type != 38)
				Throw("segment of unknown length");
			Reader h(r.Here(), r.Left());
			h.Skip(17);
			uint8_t gflags = h.U8();
			bool mmr = gflags & 1;
			if (!mmr)
				h.Skip((gflags >> 1 & 3) == 0 ? ((gflags & 16) ? 24 : 8) : 2);
			const uint8_t *d = r.Here();
			size_t i = h.Pos(), end = r.Left();
			bool found = false;
			for (; i + 6 <= end; i++)
				if (mmr ? d[i] == 0 && d[i + 1] == 0 : d[i] == 0xFF && d[i + 1] == 0xAC) {
					found = true;
					break;
				}
			if (!found)
				Throw("end of a generic region not found");
			length = (uint32_t)(i + 6);
			s.unknownLength = true;
		}
		s.data = p + start;
		s.size = std::min<size_t>(length, n - start);	// cut short: what there is
		r.Skip(s.size);
		out.push_back(s);
		if (s.type == 51)
			break;
	}
	if (randomAccess) {
		size_t pos = r.Pos();
		for (size_t k = 0; k < lengths.size(); k++) {
			Segment &s = out[first + k];
			if (lengths[k] == 0xFFFFFFFF)
				Throw("segment of unknown length");
			s.data = p + std::min(pos, n);
			s.size = pos < n ? std::min<size_t>(lengths[k], n - pos) : 0;
			pos += s.size;
		}
	}
}

void Decoder::Run(const Segment &s)
{
	types_[s.number] = s.type;
	switch (s.type) {
	case 0: SymbolDictionary(s); break;
	case 4: case 6: case 7: TextRegion(s); break;
	case 16: PatternDictionary(s); break;
	case 20: case 22: case 23: HalftoneRegion(s); break;
	case 36: case 38: case 39: GenericRegion(s); break;
	case 40: case 42: case 43: RefinementRegion(s); break;
	case 48: PageInfo(s); break;
	case 49: pageDone_ = true; break;
	case 50:
		if (havePage_ && unknownHeight_ && s.size >= 4) {
			Reader r(s.data, s.size);
			int64_t end = (int64_t)r.U32() + 1;
			if (end > page_.h) {
				if (end > 32767)
					Throw("page too tall");
				Bitmap grown = New(page_.w, end, defPixel_);
				std::copy(page_.px.begin(), page_.px.end(), grown.px.begin());
				page_ = std::move(grown);
			}
		}
		break;
	case 53: Table(s); break;
	default: break;	// end of file, profiles, comments, extensions, colours
	}
}

void Decoder::Result(Bilevel &out) const
{
	out.w = page_.w;
	out.h = page_.h;
	out.dpiX = dpiX_;
	out.dpiY = dpiY_;
	size_t stride = ((size_t)page_.w + 7) / 8;
	out.bits.assign(stride * page_.h, 0);
	for (int y = 0; y < page_.h; y++) {
		const uint8_t *s = page_.Row(y);
		uint8_t *d = &out.bits[stride * y];
		for (int x = 0; x < page_.w; x++)
			if (s[x])
				d[x >> 3] |= (uint8_t)(0x80 >> (x & 7));
	}
}

Bitmap Decoder::Generic(Mq &mq, std::vector<Cx> &cx, int w, int h, int tmpl, bool tpgdon, const int *at,
	const Bitmap *skip)
{
	Bitmap b = New(w, h);
	Spend((int64_t)w * h);
	static const uint16_t kSltp[4] = {0x9B25, 0x0795, 0x00E5, 0x0195};
	// template 0 with its AT pixels where the standard puts them, as most
	// encoders leave them
	bool nominal = tmpl == 0 && at[0] == 3 && at[1] == -1 && at[2] == -3 && at[3] == -1 && at[4] == 2 &&
		at[5] == -2 && at[6] == -2 && at[7] == -2;
	int ltp = 0;
	for (int y = 0; y < h; y++) {
		if (tpgdon) {
			ltp ^= mq.Bit(cx[kSltp[tmpl]]);
			if (ltp) {
				if (y > 0 && w > 0)
					memcpy(b.Row(y), b.Row(y - 1), w);
				continue;
			}
		}
		uint8_t *row = b.Row(y);
		if (nominal) {
			// the context in three shift registers: row y bits 0-3 (x-1 to
			// x-4), row y-1 bits 4-10 (x+3 down to x-3), row y-2 bits 11-15
			// (x+2 down to x-2)
			const uint8_t *r1 = y >= 1 ? b.Row(y - 1) : nullptr, *r2 = y >= 2 ? b.Row(y - 2) : nullptr;
			auto p1 = [&](int x) -> uint32_t { return r1 && x >= 0 && x < w ? r1[x] : 0; };
			auto p2 = [&](int x) -> uint32_t { return r2 && x >= 0 && x < w ? r2[x] : 0; };
			uint32_t w0 = 0, w1 = 0, w2 = 0;
			for (int k = -3; k <= 3; k++)	// bit 0 is the rightmost
				w1 = w1 << 1 | p1(k);
			for (int k = -2; k <= 2; k++)
				w2 = w2 << 1 | p2(k);
			for (int x = 0; x < w; x++) {
				uint32_t v = skip && skip->Get(x, y) ? 0 : (uint32_t)mq.Bit(cx[w0 | w1 << 4 | w2 << 11]);
				row[x] = (uint8_t)v;
				w0 = (w0 << 1 | v) & 0xF;
				w1 = (w1 << 1 | p1(x + 4)) & 0x7F;
				w2 = (w2 << 1 | p2(x + 3)) & 0x1F;
			}
			continue;
		}
		for (int x = 0; x < w; x++) {
			if (skip && skip->Get(x, y))
				continue;
			auto g = [&](int dx, int dy) { return (uint32_t)b.Get((int64_t)x + dx, (int64_t)y + dy); };
			uint32_t c;
			switch (tmpl) {
			case 0:
				c = g(-1, 0) | g(-2, 0) << 1 | g(-3, 0) << 2 | g(-4, 0) << 3 | g(at[0], at[1]) << 4 |
					g(2, -1) << 5 | g(1, -1) << 6 | g(0, -1) << 7 | g(-1, -1) << 8 | g(-2, -1) << 9 |
					g(at[2], at[3]) << 10 | g(at[4], at[5]) << 11 | g(1, -2) << 12 | g(0, -2) << 13 |
					g(-1, -2) << 14 | g(at[6], at[7]) << 15;
				break;
			case 1:
				c = g(-1, 0) | g(-2, 0) << 1 | g(-3, 0) << 2 | g(at[0], at[1]) << 3 | g(2, -1) << 4 |
					g(1, -1) << 5 | g(0, -1) << 6 | g(-1, -1) << 7 | g(-2, -1) << 8 | g(2, -2) << 9 |
					g(1, -2) << 10 | g(0, -2) << 11 | g(-1, -2) << 12;
				break;
			case 2:
				c = g(-1, 0) | g(-2, 0) << 1 | g(at[0], at[1]) << 2 | g(1, -1) << 3 | g(0, -1) << 4 |
					g(-1, -1) << 5 | g(-2, -1) << 6 | g(1, -2) << 7 | g(0, -2) << 8 | g(-1, -2) << 9;
				break;
			default:
				c = g(-1, 0) | g(-2, 0) << 1 | g(-3, 0) << 2 | g(-4, 0) << 3 | g(at[0], at[1]) << 4 |
					g(1, -1) << 5 | g(0, -1) << 6 | g(-1, -1) << 7 | g(-2, -1) << 8 | g(-3, -1) << 9;
				break;
			}
			row[x] = (uint8_t)mq.Bit(cx[c]);
		}
	}
	return b;
}

Bitmap Decoder::Refine(Mq &mq, std::vector<Cx> &cx, int w, int h, int tmpl, const Bitmap &ref, int64_t dx,
	int64_t dy, bool tpgron, const int *at)
{
	Bitmap b = New(w, h);
	Spend((int64_t)w * h);
	int ltp = 0;
	for (int y = 0; y < h; y++) {
		if (tpgron)	// the context with only the reference's own pixel set
			ltp ^= mq.Bit(cx[tmpl ? 0x080 : 0x100]);
		uint8_t *row = b.Row(y);
		for (int x = 0; x < w; x++) {
			int64_t rx = x - dx, ry = y - dy;
			auto g = [&](int ddx, int ddy) { return (uint32_t)b.Get((int64_t)x + ddx, (int64_t)y + ddy); };
			auto r = [&](int ddx, int ddy) { return (uint32_t)ref.Get(rx + ddx, ry + ddy); };
			if (ltp) {
				uint32_t v = r(-1, -1);
				bool same = r(0, -1) == v && r(1, -1) == v && r(-1, 0) == v && r(0, 0) == v && r(1, 0) == v &&
					r(-1, 1) == v && r(0, 1) == v && r(1, 1) == v;
				if (same) {
					row[x] = (uint8_t)v;
					continue;
				}
			}
			uint32_t c;
			if (tmpl == 0)
				c = g(-1, 0) | g(1, -1) << 1 | g(0, -1) << 2 | g(at[0], at[1]) << 3 | r(1, 1) << 4 |
					r(0, 1) << 5 | r(-1, 1) << 6 | r(1, 0) << 7 | r(0, 0) << 8 | r(-1, 0) << 9 |
					r(1, -1) << 10 | r(0, -1) << 11 | r(at[2], at[3]) << 12;
			else
				c = g(-1, 0) | g(1, -1) << 1 | g(0, -1) << 2 | g(-1, -1) << 3 | r(1, 1) << 4 |
					r(0, 1) << 5 | r(1, 0) << 6 | r(0, 0) << 7 | r(-1, 0) << 8 | r(0, -1) << 9;
			row[x] = (uint8_t)mq.Bit(cx[c]);
		}
	}
	return b;
}

int64_t FloorHalf(int64_t v)
{
	return v >= 0 ? v / 2 : -((-v + 1) / 2);
}

// 6.4: symbol instances drawn into a region
Bitmap Decoder::Text(const TextParams &p, Bits *bits, TextArith *ta, std::vector<Cx> &gr)
{
	Bitmap reg = New(p.w, p.h, p.defPixel);
	const std::vector<Symbol> &syms = *p.syms;
	TextArith none;	// Huffman coded: the contexts go unused
	TextArith &A = ta ? *ta : none;
	int strips = 1 << p.logStrips;
	auto num = [&](IntCx &c, const Huffman *t, int64_t &v) -> bool {
		if (p.huff)
			return t->Decode(*bits, v);
		return DecodeInt(*ta->mq, c, v);
	};
	auto must = [&](IntCx &c, const Huffman *t) {
		int64_t v;
		if (!num(c, t, v))
			Throw("unexpected out-of-band value");
		if (v > (1LL << 40) || v < -(1LL << 40))
			Throw("value out of range");
		return v;
	};
	int64_t stript = -must(A.dt, p.dt) * strips;
	int64_t firsts = 0;
	uint64_t done = 0;
	while (done < p.instances) {
		stript += must(A.dt, p.dt) * strips;
		bool first = true;
		int64_t curs = 0;
		for (;;) {
			if (first) {
				firsts += must(A.fs, p.fs);
				curs = firsts;
				first = false;
			} else {
				int64_t ids;
				if (!num(A.ds, p.ds, ids))
					break;
				curs += ids + p.dsOffset;
			}
			Spend(16);
			int64_t curt = 0;
			if (strips > 1)
				curt = p.huff ? (int64_t)bits->Read(p.logStrips) : must(A.it, nullptr);
			int64_t t = stript + curt;
			uint64_t id;
			if (p.huff) {
				if (p.symCodes) {
					int64_t v;
					if (!p.symCodes->Decode(*bits, v))
						Throw("bad symbol code");
					id = (uint64_t)v;
				} else
					id = bits->Read(p.codeLen);
			} else
				id = DecodeId(*ta->mq, ta->id, p.codeLen);
			if (id >= syms.size())
				Throw("symbol out of range");
			int refine = 0;
			if (p.refine)
				refine = p.huff ? bits->Bit() : (int)must(A.ri, nullptr);
			const Bitmap *ib = syms[id].get();
			Bitmap refined;
			if (refine) {
				int64_t rdw = must(A.rdw, p.rdw);
				int64_t rdh = must(A.rdh, p.rdh);
				int64_t rdx = must(A.rdx, p.rdx);
				int64_t rdy = must(A.rdy, p.rdy);
				int64_t gw = ib->w + rdw, gh = ib->h + rdh;
				if (gw < 0 || gh < 0)
					Throw("refinement of negative size");
				if (p.huff) {
					int64_t rsize;
					if (!p.rsize->Decode(*bits, rsize) || rsize < 0)
						Throw("bad refinement size");
					bits->Align();
					if ((uint64_t)rsize > bits->BytesLeft())
						Throw("refinement data cut short");
					Mq sub(bits->Here(), (size_t)rsize);
					refined = Refine(sub, gr, (int)gw, (int)gh, p.rTemplate, *ib, FloorHalf(rdw) + rdx,
						FloorHalf(rdh) + rdy, false, p.rat);
					bits->SkipBytes((size_t)rsize);
				} else
					refined = Refine(*ta->mq, gr, (int)gw, (int)gh, p.rTemplate, *ib, FloorHalf(rdw) + rdx,
						FloorHalf(rdh) + rdy, false, p.rat);
				ib = &refined;
			}
			Spend((int64_t)ib->w * ib->h / 8);
			int64_t wi = ib->w, hi = ib->h;
			if (!p.transposed) {
				if (p.refCorner == kTopRight || p.refCorner == kBottomRight)
					curs += wi - 1;
			} else if (p.refCorner == kBottomLeft || p.refCorner == kBottomRight)
				curs += hi - 1;
			int64_t s = curs, x, y;
			if (!p.transposed) {
				x = p.refCorner == kTopRight || p.refCorner == kBottomRight ? s - wi + 1 : s;
				y = p.refCorner == kBottomLeft || p.refCorner == kBottomRight ? t - hi + 1 : t;
			} else {
				x = p.refCorner == kTopRight || p.refCorner == kBottomRight ? t - wi + 1 : t;
				y = p.refCorner == kBottomLeft || p.refCorner == kBottomRight ? s - hi + 1 : s;
			}
			reg.Compose(*ib, x, y, p.combOp);
			if (!p.transposed) {
				if (p.refCorner == kTopLeft || p.refCorner == kBottomLeft)
					curs += wi - 1;
			} else if (p.refCorner == kTopLeft || p.refCorner == kTopRight)
				curs += hi - 1;
			done++;
		}
	}
	return reg;
}

RegionInfo Decoder::Region(Reader &r)
{
	RegionInfo ri;
	uint32_t w = r.U32(), h = r.U32();
	ri.x = r.U32();
	ri.y = r.U32();
	ri.op = r.U8() & 7;
	if (w > (1u << 24) || (h > (1u << 24) && h != 0xFFFFFFFF))
		Throw("region of impossible size");
	ri.w = (int)w;
	ri.h = h == 0xFFFFFFFF ? -1 : (int)h;
	if (ri.h >= 0)
		Check(ri.w, ri.h);	// every region is a bitmap of its size
	return ri;
}

void Decoder::Place(const Bitmap &b, const RegionInfo &ri)
{
	if (!havePage_)
		Throw("region before the page information");
	if (unknownHeight_ && ri.y + b.h > page_.h) {
		if (ri.y + b.h > 32767)
			Throw("page too tall");
		Bitmap grown = New(page_.w, ri.y + b.h, defPixel_);
		std::copy(page_.px.begin(), page_.px.end(), grown.px.begin());
		page_ = std::move(grown);
	}
	page_.Compose(b, ri.x, ri.y, ri.op > 4 ? 0 : ri.op);
}

void Decoder::PageInfo(const Segment &s)
{
	if (havePage_)
		return;	// one page: the first
	Reader r(s.data, s.size);
	uint32_t w = r.U32(), h = r.U32();
	uint32_t xres = r.U32(), yres = r.U32();
	uint8_t flags = r.U8();
	defPixel_ = flags >> 2 & 1;
	unknownHeight_ = h == 0xFFFFFFFF;
	if (unknownHeight_)
		h = 0;
	std::string why;
	if (w == 0 || !CheckSize(w, h ? h : 1, "JBIG2 page", why))
		Throw(w ? why : "page of no width");
	work_ += 32 * (int64_t)w * (h ? h : 4096);
	page_ = New(w, h, defPixel_);
	dpiX_ = xres && xres != 0xFFFFFFFF ? (int)(xres / 39.3700787 + 0.5) : 0;
	dpiY_ = yres && yres != 0xFFFFFFFF ? (int)(yres / 39.3700787 + 0.5) : 0;
	havePage_ = true;
}

void Decoder::GenericRegion(const Segment &s)
{
	Reader r(s.data, s.size);
	RegionInfo ri = Region(r);
	uint8_t flags = r.U8();
	bool mmr = flags & 1;
	int tmpl = flags >> 1 & 3;
	bool tpgdon = flags >> 3 & 1;
	if (flags & 16)
		Throw("extended templates are not supported");
	int at[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	if (!mmr)
		for (int i = 0; i < (tmpl == 0 ? 8 : 2); i++)
			at[i] = r.I8();
	size_t dataSize = r.Left();
	if (s.unknownLength) {
		Reader t(s.data + s.size - 4, 4);
		int64_t rows = t.U32();
		if (ri.h < 0 || rows < ri.h)
			ri.h = (int)std::min<int64_t>(rows, 1 << 24);
		dataSize -= 4;
	}
	if (ri.h < 0)
		Throw("region of unknown height");
	Bitmap b;
	if (mmr) {
		Bits bits(r.Here(), dataSize);
		b = MmrBitmap(bits, ri.w, ri.h);
	} else {
		Mq mq(r.Here(), dataSize);
		std::vector<Cx> cx(65536);
		b = Generic(mq, cx, ri.w, ri.h, tmpl, tpgdon, at);
	}
	if (s.type == 36)
		regions_[s.number] = std::move(b);
	else
		Place(b, ri);
}

void Decoder::RefinementRegion(const Segment &s)
{
	Reader r(s.data, s.size);
	RegionInfo ri = Region(r);
	if (ri.h < 0)
		Throw("region of unknown height");
	uint8_t flags = r.U8();
	int tmpl = flags & 1;
	bool tpgron = flags >> 1 & 1;
	int at[4] = {0, 0, 0, 0};
	if (tmpl == 0)
		for (int &a : at)
			a = r.I8();
	Bitmap ref;
	bool fromRegion = false;
	for (uint32_t n : s.refs) {
		auto it = regions_.find(n);
		if (it != regions_.end()) {
			ref = std::move(it->second);
			regions_.erase(it);
			fromRegion = true;
			break;
		}
	}
	if (!fromRegion) {
		// the page under the region
		if (!havePage_)
			Throw("refinement before the page information");
		Spend((int64_t)ri.w * ri.h);
		ref = page_.Sub((int)std::min<int64_t>(ri.x, 1 << 24), (int)std::min<int64_t>(ri.y, 1 << 24), ri.w, ri.h);
	}
	Mq mq(r.Here(), r.Left());
	std::vector<Cx> cx(8192);
	Bitmap b = Refine(mq, cx, ri.w, ri.h, tmpl, ref, 0, 0, tpgron, at);
	if (s.type == 40)
		regions_[s.number] = std::move(b);
	else
		Place(b, ri);
}

void Decoder::Table(const Segment &s)
{
	Reader r(s.data, s.size);
	uint8_t flags = r.U8();
	bool oob = flags & 1;
	int htps = (flags >> 1 & 7) + 1, htrs = (flags >> 4 & 7) + 1;
	int64_t low = r.I32(), high = r.I32();
	if (low > high)
		Throw("bad Huffman table");
	Bits b(r.Here(), r.Left());
	auto t = std::make_shared<Huffman>();
	int64_t cur = low;
	while (cur < high) {
		int preflen = (int)b.Read(htps), rangelen = (int)b.Read(htrs);
		if (rangelen > 32 || t->lines.size() > 65536)
			Throw("bad Huffman table");
		t->lines.push_back({cur, preflen, rangelen, 'N', 0});
		cur += (int64_t)1 << rangelen;
	}
	t->lines.push_back({low - 1, (int)b.Read(htps), 32, 'L', 0});
	t->lines.push_back({high, (int)b.Read(htps), 32, 'U', 0});
	if (oob)
		t->lines.push_back({0, (int)b.Read(htps), 0, 'O', 0});
	t->Assign();
	tables_[s.number] = t;
}

void Decoder::SymbolDictionary(const Segment &s)
{
	Reader r(s.data, s.size);
	uint16_t flags = r.U16();
	bool huff = flags & 1, refagg = flags >> 1 & 1;
	int hdh = flags >> 2 & 3, hdw = flags >> 4 & 3;
	bool hbm = flags >> 6 & 1, hagg = flags >> 7 & 1, ctxUsed = flags >> 8 & 1, ctxRetained = flags >> 9 & 1;
	int tmpl = flags >> 10 & 3, rtmpl = flags >> 12 & 1;
	int at[8] = {0, 0, 0, 0, 0, 0, 0, 0}, rat[4] = {0, 0, 0, 0};
	if (!huff)
		for (int i = 0; i < (tmpl == 0 ? 8 : 2); i++)
			at[i] = r.I8();
	if (refagg && rtmpl == 0)
		for (int &a : rat)
			a = r.I8();
	uint32_t numEx = r.U32(), numNew = r.U32();
	(void)numEx;

	std::vector<Symbol> all;	// the input symbols, then the new ones as they come
	std::vector<const Huffman *> custom;
	const SymbolDict *last = nullptr;
	for (uint32_t n : s.refs) {
		auto d = dicts_.find(n);
		if (d != dicts_.end()) {
			all.insert(all.end(), d->second->exported.begin(), d->second->exported.end());
			last = d->second.get();
		}
		auto t = tables_.find(n);
		if (t != tables_.end())
			custom.push_back(t->second.get());
	}
	size_t numIn = all.size();
	if ((uint64_t)numIn + numNew > (1u << 22))
		Throw("too many symbols");
	size_t nextCustom = 0;
	auto table = [&](int sel, int a, int b, int c) -> const Huffman * {
		if (sel == 0) return &Std(a);
		if (sel == 1 && b) return &Std(b);
		if (sel == c) {
			if (nextCustom >= custom.size())
				Throw("missing Huffman table");
			return custom[nextCustom++];
		}
		Throw("bad Huffman table choice");
	};
	const Huffman *tdh = nullptr, *tdw = nullptr, *tbm = nullptr, *tagg = nullptr;
	if (huff) {
		tdh = table(hdh, 4, 5, 3);
		tdw = table(hdw, 2, 3, 3);
		tbm = table(hbm, 1, 0, 1);
		tagg = table(hagg, 1, 0, 1);
	}

	std::vector<Cx> gb(65536), gr(8192);
	if (ctxUsed && last && last->retained) {
		gb = last->gb;
		gr = last->gr;
	}
	const uint8_t *data = r.Here();
	size_t size = r.Left();
	std::unique_ptr<Mq> mq;
	std::unique_ptr<Bits> bits;
	if (huff)
		bits.reset(new Bits(data, size));
	else
		mq.reset(new Mq(data, size));
	IntCx iadh, iadw, iaex, iaai;
	TextArith ta;
	ta.mq = mq.get();
	int codeLen = huff ? std::max(1, CeilLog2(numIn + (uint64_t)numNew)) : CeilLog2(numIn + (uint64_t)numNew);
	if (!huff && refagg)
		ta.id.assign((size_t)2 << codeLen, Cx());
	auto num = [&](IntCx &c, const Huffman *t, int64_t &v) -> bool {
		if (huff)
			return t->Decode(*bits, v);
		return DecodeInt(*mq, c, v);
	};

	int64_t height = 0;
	size_t decoded = 0;
	while (decoded < numNew) {
		int64_t dh;
		if (!num(iadh, tdh, dh))
			Throw("unexpected out-of-band value");
		height += dh;
		if (height < 0 || height > (1 << 24))
			Throw("symbol of impossible height");
		int64_t width = 0, total = 0;
		std::vector<int> widths;
		for (;;) {
			int64_t dw;
			if (!num(iadw, tdw, dw))
				break;
			if (decoded >= numNew)
				Throw("more symbols than declared");
			width += dw;
			if (width < 0 || width > (1 << 24))
				Throw("symbol of impossible width");
			total += width;
			Spend(16);
			if (huff && !refagg) {
				widths.push_back((int)width);
				decoded++;
				continue;
			}
			Bitmap b;
			if (!refagg)
				b = Generic(*mq, gb, (int)width, (int)height, tmpl, false, at);
			else {
				int64_t n;
				if (!num(iaai, tagg, n) || n < 1)
					Throw("bad aggregate");
				if (n > 1) {
					TextParams p;
					p.huff = huff;
					p.refine = true;
					p.w = (int)width;
					p.h = (int)height;
					p.instances = (uint32_t)std::min<int64_t>(n, 1 << 24);
					p.rTemplate = rtmpl;
					memcpy(p.rat, rat, sizeof rat);
					p.syms = &all;
					p.codeLen = codeLen;
					if (huff) {
						p.fs = &Std(6);
						p.ds = &Std(8);
						p.dt = &Std(11);
						p.rdw = p.rdh = p.rdx = p.rdy = &Std(15);
						p.rsize = &Std(1);
					}
					b = Text(p, bits.get(), huff ? nullptr : &ta, gr);
				} else {
					uint64_t id;
					int64_t rdx, rdy;
					if (huff) {
						id = bits->Read(codeLen);
						int64_t bmsize;
						if (!Std(15).Decode(*bits, rdx) || !Std(15).Decode(*bits, rdy) ||
							!Std(1).Decode(*bits, bmsize) || bmsize < 0)
							Throw("bad refinement");
						bits->Align();
						if ((uint64_t)bmsize > bits->BytesLeft())
							Throw("refinement data cut short");
						if (id >= all.size())
							Throw("symbol out of range");
						Mq sub(bits->Here(), (size_t)bmsize);
						b = Refine(sub, gr, (int)width, (int)height, rtmpl, *all[id], rdx, rdy, false, rat);
						bits->SkipBytes((size_t)bmsize);
					} else {
						id = DecodeId(*mq, ta.id, codeLen);
						if (!DecodeInt(*mq, ta.rdx, rdx) || !DecodeInt(*mq, ta.rdy, rdy))
							Throw("unexpected out-of-band value");
						if (id >= all.size())
							Throw("symbol out of range");
						b = Refine(*mq, gr, (int)width, (int)height, rtmpl, *all[id], rdx, rdy, false, rat);
					}
				}
			}
			all.push_back(std::make_shared<Bitmap>(std::move(b)));
			decoded++;
		}
		if (huff && !refagg) {
			// the height class as one bitmap
			int64_t bmsize;
			if (!tbm->Decode(*bits, bmsize) || bmsize < 0)
				Throw("bad bitmap size");
			bits->Align();
			Bitmap coll = New(total, height);
			if (bmsize == 0) {
				size_t stride = ((size_t)total + 7) / 8;
				if (stride * height > bits->BytesLeft())
					Throw("symbol bitmap cut short");
				const uint8_t *d = bits->Here();
				for (int y = 0; y < height; y++)
					for (int x = 0; x < total; x++)
						coll.Row(y)[x] = d[stride * y + x / 8] >> (7 - x % 8) & 1;
				bits->SkipBytes(stride * height);
			} else {
				if ((uint64_t)bmsize > bits->BytesLeft())
					Throw("symbol bitmap cut short");
				Bits sub(bits->Here(), (size_t)bmsize);
				Spend(total * height);
				Mmr(sub, (int)total, (int)height, coll);
				bits->SkipBytes((size_t)bmsize);
			}
			int x = 0;
			for (size_t k = 0; k < widths.size(); k++) {
				all.push_back(std::make_shared<Bitmap>(coll.Sub(x, 0, widths[k], (int)height)));
				x += widths[k];
			}
		}
	}

	// which symbols it exports
	auto dict = std::make_shared<SymbolDict>();
	uint64_t index = 0;
	bool exporting = false;
	while (index < all.size()) {
		int64_t run;
		if (huff ? !Std(1).Decode(*bits, run) : !DecodeInt(*mq, iaex, run))
			Throw("unexpected out-of-band value");
		if (run < 0 || index + run > all.size())
			Throw("bad export run");
		Spend(run + 1);
		if (exporting)
			dict->exported.insert(dict->exported.end(), all.begin() + index, all.begin() + index + run);
		index += run;
		exporting = !exporting;
	}
	dict->retained = ctxRetained;
	if (ctxRetained) {
		dict->gb = std::move(gb);
		dict->gr = std::move(gr);
	}
	dicts_[s.number] = dict;
}

void Decoder::TextRegion(const Segment &s)
{
	Reader r(s.data, s.size);
	RegionInfo ri = Region(r);
	if (ri.h < 0)
		Throw("region of unknown height");
	uint16_t flags = r.U16();
	TextParams p;
	p.huff = flags & 1;
	p.refine = flags >> 1 & 1;
	p.logStrips = flags >> 2 & 3;
	p.refCorner = flags >> 4 & 3;
	p.transposed = flags >> 6 & 1;
	p.combOp = flags >> 7 & 3;
	p.defPixel = flags >> 9 & 1;
	p.dsOffset = flags >> 10 & 31;
	if (p.dsOffset > 15)
		p.dsOffset -= 32;
	p.rTemplate = flags >> 15 & 1;
	uint16_t hflags = p.huff ? r.U16() : 0;
	if (p.refine && p.rTemplate == 0)
		for (int &a : p.rat)
			a = r.I8();
	p.instances = r.U32();
	p.w = ri.w;
	p.h = ri.h;

	std::vector<Symbol> syms;
	std::vector<const Huffman *> custom;
	for (uint32_t n : s.refs) {
		auto d = dicts_.find(n);
		if (d != dicts_.end())
			syms.insert(syms.end(), d->second->exported.begin(), d->second->exported.end());
		auto t = tables_.find(n);
		if (t != tables_.end())
			custom.push_back(t->second.get());
	}
	p.syms = &syms;
	std::vector<Cx> gr(8192);
	Bitmap b;
	if (p.huff) {
		size_t next = 0;
		auto table = [&](int sel, std::initializer_list<int> choices, int customSel) -> const Huffman * {
			if (sel == customSel) {
				if (next >= custom.size())
					Throw("missing Huffman table");
				return custom[next++];
			}
			if (sel < (int)choices.size())
				return &Std(*(choices.begin() + sel));
			Throw("bad Huffman table choice");
		};
		p.fs = table(hflags & 3, {6, 7}, 3);
		p.ds = table(hflags >> 2 & 3, {8, 9, 10}, 3);
		p.dt = table(hflags >> 4 & 3, {11, 12, 13}, 3);
		p.rdw = table(hflags >> 6 & 3, {14, 15}, 3);
		p.rdh = table(hflags >> 8 & 3, {14, 15}, 3);
		p.rdx = table(hflags >> 10 & 3, {14, 15}, 3);
		p.rdy = table(hflags >> 12 & 3, {14, 15}, 3);
		p.rsize = table(hflags >> 14 & 1, {1}, 1);
		// 7.4.3.1.7: the symbol codes, themselves coded with run codes
		Bits bits(r.Here(), r.Left());
		Huffman runs;
		for (int i = 0; i < 35; i++)
			runs.lines.push_back({i, (int)bits.Read(4), 0, 'N', 0});
		runs.Assign();
		std::vector<int> lens(syms.size(), 0);
		size_t i = 0;
		while (i < lens.size()) {
			int64_t code;
			if (!runs.Decode(bits, code))
				Throw("bad symbol code lengths");
			size_t n;
			int v;
			if (code < 32) { n = 1; v = (int)code; }
			else if (code == 32) {
				if (i == 0)
					Throw("bad symbol code lengths");
				n = 3 + bits.Read(2);
				v = lens[i - 1];
			} else if (code == 33) { n = 3 + bits.Read(3); v = 0; }
			else { n = 11 + bits.Read(7); v = 0; }
			if (i + n > lens.size())
				Throw("bad symbol code lengths");
			for (size_t k = 0; k < n; k++)
				lens[i++] = v;
		}
		bits.Align();
		Huffman codes;
		for (size_t k = 0; k < lens.size(); k++)
			codes.lines.push_back({(int64_t)k, lens[k], 0, 'N', 0});
		codes.Assign();
		p.symCodes = &codes;
		b = Text(p, &bits, nullptr, gr);
	} else {
		p.codeLen = CeilLog2(syms.size());
		if (p.codeLen > 22)
			Throw("too many symbols");
		Mq mq(r.Here(), r.Left());
		TextArith ta;
		ta.mq = &mq;
		ta.id.assign((size_t)2 << p.codeLen, Cx());
		b = Text(p, nullptr, &ta, gr);
	}
	if (s.type == 4)
		regions_[s.number] = std::move(b);
	else
		Place(b, ri);
}

void Decoder::PatternDictionary(const Segment &s)
{
	Reader r(s.data, s.size);
	uint8_t flags = r.U8();
	bool mmr = flags & 1;
	int tmpl = flags >> 1 & 3;
	int pw = r.U8(), ph = r.U8();
	uint32_t grayMax = r.U32();
	if (pw == 0 || ph == 0 || grayMax >= (1u << 16))
		Throw("bad pattern dictionary");
	int64_t w = (int64_t)(grayMax + 1) * pw;
	Bitmap coll;
	if (mmr) {
		Bits bits(r.Here(), r.Left());
		coll = MmrBitmap(bits, (int)w, ph);
	} else {
		int at[8] = {-pw, 0, -3, -1, 2, -2, -2, -2};
		Mq mq(r.Here(), r.Left());
		std::vector<Cx> cx(65536);
		coll = Generic(mq, cx, (int)w, ph, tmpl, false, at);
	}
	std::vector<Bitmap> pats;
	for (uint32_t g = 0; g <= grayMax; g++)
		pats.push_back(coll.Sub((int)(g * pw), 0, pw, ph));
	patterns_[s.number] = std::move(pats);
}

void Decoder::HalftoneRegion(const Segment &s)
{
	Reader r(s.data, s.size);
	RegionInfo ri = Region(r);
	if (ri.h < 0)
		Throw("region of unknown height");
	uint8_t flags = r.U8();
	bool mmr = flags & 1;
	int tmpl = flags >> 1 & 3;
	bool enableSkip = flags >> 3 & 1;
	int combOp = flags >> 4 & 7, defPixel = flags >> 7 & 1;
	uint32_t gw = r.U32(), gh = r.U32();
	int64_t gx = r.I32(), gy = r.I32();
	int64_t rx = r.U16(), ry = r.U16();
	const std::vector<Bitmap> *pats = nullptr;
	for (uint32_t n : s.refs) {
		auto it = patterns_.find(n);
		if (it != patterns_.end())
			pats = &it->second;
	}
	if (!pats || pats->empty())
		Throw("halftone region without patterns");
	int pw = (*pats)[0].w, ph = (*pats)[0].h;
	Bitmap reg = New(ri.w, ri.h, defPixel);
	if (gw && gh) {
		Check(gw, gh);
		int bpp = CeilLog2(pats->size());
		Bitmap skip;
		if (enableSkip) {
			skip = New(gw, gh);
			for (int64_t m = 0; m < gh; m++)
				for (int64_t n = 0; n < gw; n++) {
					int64_t x = (gx + m * ry + n * rx) >> 8, y = (gy + m * rx - n * ry) >> 8;
					if (x + pw <= 0 || x >= ri.w || y + ph <= 0 || y >= ri.h)
						skip.Row((int)m)[n] = 1;
				}
		}
		std::vector<Bitmap> planes(bpp);
		if (mmr) {
			Bits bits(r.Here(), r.Left());
			for (int j = bpp - 1; j >= 0; j--) {
				planes[j] = MmrBitmap(bits, (int)gw, (int)gh);
				bits.Align();
			}
		} else {
			int at[8] = {tmpl <= 1 ? 3 : 2, -1, -3, -1, 2, -2, -2, -2};
			Mq mq(r.Here(), r.Left());
			std::vector<Cx> cx(65536);
			for (int j = bpp - 1; j >= 0; j--)
				planes[j] = Generic(mq, cx, (int)gw, (int)gh, tmpl, false, at, enableSkip ? &skip : nullptr);
		}
		for (int j = bpp - 2; j >= 0; j--)
			for (size_t i = 0; i < planes[j].px.size(); i++)
				planes[j].px[i] ^= planes[j + 1].px[i];
		Spend((int64_t)gw * gh * (pw * ph / 8 + 1));
		for (int64_t m = 0; m < gh; m++)
			for (int64_t n = 0; n < gw; n++) {
				size_t i = (size_t)m * gw + n;
				uint32_t g = 0;
				for (int j = 0; j < bpp; j++)
					g |= (uint32_t)planes[j].px[i] << j;
				g = std::min<uint32_t>(g, (uint32_t)pats->size() - 1);
				int64_t x = (gx + m * ry + n * rx) >> 8, y = (gy + m * rx - n * ry) >> 8;
				reg.Compose((*pats)[g], x, y, combOp > 4 ? 0 : combOp);
			}
	}
	if (s.type == 20)
		regions_[s.number] = std::move(reg);
	else
		Place(reg, ri);
}

// Decodes the page the segments make (the first page information found).
bool DecodeSegments(const std::vector<Segment> &segs, uint32_t page, Bilevel &out, std::string &err)
{
	try {
		Decoder d;
		for (const Segment &s : segs) {
			if (page && s.page && s.page != page)
				continue;
			d.Run(s);
			if (s.type == 49 && d.HavePage() && (!page || s.page == page))
				break;
		}
		if (!d.HavePage()) {
			err = "JBIG2 data without a page";
			return false;
		}
		d.Result(out);
		return true;
	} catch (const Fail &f) {
		err = "JBIG2: " + f.msg;
	} catch (const std::bad_alloc &) {
		err = "JBIG2: out of memory";
	}
	return false;
}

// A JBIG2 file: its pages are those of its page information segments.
class Jbig2File : public ImageFile
{
public:
	Jbig2File(Bytes &&data, std::vector<Segment> &&segs, std::vector<uint32_t> &&pages)
		: data_(std::move(data)), segs_(std::move(segs)), pages_(std::move(pages)) {}
	size_t PageCount() const override { return pages_.size(); }
	const char *Format() const override { return "jbig2"; }
	bool ReadPage(size_t index, Image &image, std::string &err) override
	{
		if (index >= pages_.size()) {
			err = "No such page";
			return false;
		}
		Bilevel b;
		if (!DecodeSegments(segs_, pages_[index], b, err))
			return false;
		image = ImageFromBits(b.w, b.h, b.bits.data(), ((size_t)b.w + 7) / 8, false, b.dpiX, b.dpiY);
		return true;
	}
private:
	Bytes data_;	// the segments point into it
	std::vector<Segment> segs_;
	std::vector<uint32_t> pages_;
};

} // namespace

bool DecodeJbig2Embedded(const uint8_t *data, size_t size, const uint8_t *globals, size_t globalsSize,
	Bilevel &page, std::string &err)
{
	std::vector<Segment> segs;
	try {
		if (globals)
			Decoder::Parse(globals, globalsSize, false, segs);
		Decoder::Parse(data, size, false, segs);
	} catch (const Fail &f) {
		err = "JBIG2: " + f.msg;
		return false;
	}
	return DecodeSegments(segs, 0, page, err);
}

bool DecodeMmr(const uint8_t *data, size_t size, int w, int h, Bytes &bits, size_t &used, std::string &err)
{
	try {
		if (w <= 0 || h <= 0 || (int64_t)w * h > ((int64_t)1 << 28))
			Throw("bitmap of impossible size");
		Bitmap b;
		b.w = w;
		b.h = h;
		b.px.assign((size_t)w * h, 0);
		Bits r(data, size);
		Mmr(r, w, h, b);
		used = std::min(r.BytePos(), size);
		size_t stride = ((size_t)w + 7) / 8;
		bits.assign(stride * h, 0);
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++)
				if (b.px[(size_t)y * w + x])
					bits[stride * y + x / 8] |= (uint8_t)(0x80 >> (x % 8));
		return true;
	} catch (const Fail &f) {
		err = f.msg;
	} catch (const std::bad_alloc &) {
		err = "out of memory";
	}
	return false;
}

std::unique_ptr<ImageFile> OpenJbig2(Bytes &&data, std::string &err)
{
	std::vector<Segment> segs;
	try {
		Reader r(data.data(), data.size());
		r.Skip(8);
		uint8_t flags = r.U8();
		bool sequential = flags & 1;
		if (!(flags & 2))
			r.U32();	// number of pages
		Decoder::Parse(r.Here(), r.Left(), !sequential, segs);
	} catch (const Fail &f) {
		err = "JBIG2: " + f.msg;
		return nullptr;
	}
	std::vector<uint32_t> pages;
	for (const Segment &s : segs)
		if (s.type == 48 && std::find(pages.begin(), pages.end(), s.page) == pages.end())
			pages.push_back(s.page);
	if (pages.empty()) {
		err = "JBIG2 file without pages";
		return nullptr;
	}
	return std::unique_ptr<ImageFile>(new Jbig2File(std::move(data), std::move(segs), std::move(pages)));
}

} // namespace rdoc
