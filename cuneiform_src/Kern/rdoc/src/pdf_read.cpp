// Scanned PDF files: the image each page shows, as a page image.
//
// Only what scanners and scanning software write is looked for: a page is
// one large image (or a few, of which the largest is taken), drawn by the
// page's content, maybe inside form XObjects. Pages of real text (fonts,
// vector graphics) have no such image and are reported as such.
#include "rdoc_own.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>

namespace rdoc {

namespace {

// ---------------------------------------------------------------- objects

struct Obj;
typedef std::vector<Obj> Array;
typedef std::map<std::string, Obj> Dict;

struct Obj
{
	enum Type { Null, Bool, Num, Str, Name, Arr, Dic, Ref, Stream, Keyword } type = Null;
	double num = 0;
	bool isInt = false;
	std::string str;	// string bytes, name, keyword
	std::shared_ptr<Array> arr;
	std::shared_ptr<Dict> dict;	// also the dictionary of a stream
	int ref = 0, gen = 0;
	size_t start = 0, length = 0;	// stream data in the file
	std::shared_ptr<Bytes> data;	// stream data of an object stream or inline image

	bool Is(Type t) const { return type == t; }
	int Int() const { return (int)num; }
	const Obj &operator[](const std::string &key) const;
	bool IsName(const char *n) const { return type == Name && str == n; }
};

const Obj kNull;

const Obj &Obj::operator[](const std::string &key) const
{
	if (!dict)
		return kNull;
	auto it = dict->find(key);
	return it == dict->end() ? kNull : it->second;
}

bool IsWhite(int c) { return c == 0 || c == 9 || c == 10 || c == 12 || c == 13 || c == 32; }
bool IsDelim(int c) { return strchr("()<>[]{}/%", c) != nullptr && c; }

// ------------------------------------------------------------------ lexer

class Lexer
{
public:
	Lexer(const uint8_t *p, size_t n, size_t pos = 0) : p_(p), n_(n), pos_(pos) {}
	size_t Pos() const { return pos_; }
	void Seek(size_t pos) { pos_ = pos; }
	bool AtEnd() { SkipWhite(); return pos_ >= n_; }
	const uint8_t *Data() const { return p_; }
	size_t Size() const { return n_; }

	void SkipWhite()
	{
		while (pos_ < n_) {
			if (IsWhite(p_[pos_]))
				pos_++;
			else if (p_[pos_] == '%') {
				while (pos_ < n_ && p_[pos_] != '\n' && p_[pos_] != '\r')
					pos_++;
			} else
				break;
		}
	}

	// One object; a keyword (obj, R, stream, operators) comes back as Keyword.
	// Arrays and dictionaries are read whole; 'n g R' is folded into Ref.
	bool Read(Obj &o, int depth = 0)
	{
		if (depth > 64)
			return false;
		SkipWhite();
		if (pos_ >= n_)
			return false;
		o = Obj();
		int c = p_[pos_];
		if (c == '/') {
			pos_++;
			o.type = Obj::Name;
			while (pos_ < n_ && !IsWhite(p_[pos_]) && !IsDelim(p_[pos_])) {
				if (p_[pos_] == '#' && pos_ + 2 < n_ && isxdigit(p_[pos_ + 1]) && isxdigit(p_[pos_ + 2])) {
					o.str += (char)std::stoi(std::string((const char *)p_ + pos_ + 1, 2), nullptr, 16);
					pos_ += 3;
				} else
					o.str += (char)p_[pos_++];
			}
			return true;
		}
		if (c == '(') {
			o.type = Obj::Str;
			ReadLiteral(o.str);
			return true;
		}
		if (c == '<' && pos_ + 1 < n_ && p_[pos_ + 1] == '<') {
			pos_ += 2;
			o.type = Obj::Dic;
			o.dict = std::make_shared<Dict>();
			for (;;) {
				SkipWhite();
				if (pos_ + 1 < n_ && p_[pos_] == '>' && p_[pos_ + 1] == '>') {
					pos_ += 2;
					return true;
				}
				Obj key, val;
				if (!Read(key, depth + 1))
					return false;
				if (!key.Is(Obj::Name))
					continue;	// junk: skip it
				if (!Read(val, depth + 1))
					return false;
				if (val.Is(Obj::Keyword))	// e.g. a missing value before >>
					continue;
				(*o.dict)[key.str] = val;
			}
		}
		if (c == '<') {
			pos_++;
			o.type = Obj::Str;
			int hi = -1;
			while (pos_ < n_ && p_[pos_] != '>') {
				int d = p_[pos_++];
				if (!isxdigit(d))
					continue;
				int v = isdigit(d) ? d - '0' : (d | 32) - 'a' + 10;
				if (hi < 0)
					hi = v;
				else {
					o.str += (char)(hi << 4 | v);
					hi = -1;
				}
			}
			if (hi >= 0)
				o.str += (char)(hi << 4);
			pos_++;
			return true;
		}
		if (c == '[') {
			pos_++;
			o.type = Obj::Arr;
			o.arr = std::make_shared<Array>();
			for (;;) {
				SkipWhite();
				if (pos_ >= n_)
					return false;
				if (p_[pos_] == ']') {
					pos_++;
					return true;
				}
				Obj v;
				if (!Read(v, depth + 1))
					return false;
				if (v.Is(Obj::Keyword) && v.str == "R" && o.arr->size() >= 2) {
					Obj gen = o.arr->back(); o.arr->pop_back();
					Obj num = o.arr->back(); o.arr->pop_back();
					Obj r;
					r.type = Obj::Ref;
					r.ref = num.Int();
					r.gen = gen.Int();
					o.arr->push_back(r);
					continue;
				}
				o.arr->push_back(v);
			}
		}
		if (c == ']' || c == '>' || c == ')' || c == '{' || c == '}') {
			pos_++;
			o.type = Obj::Keyword;
			o.str = std::string(1, (char)c);
			return true;
		}
		if (isdigit(c) || c == '-' || c == '+' || c == '.') {
			size_t s = pos_;
			pos_++;
			while (pos_ < n_ && (isdigit(p_[pos_]) || p_[pos_] == '.' || p_[pos_] == '-'))
				pos_++;
			std::string t((const char *)p_ + s, pos_ - s);
			o.type = Obj::Num;
			o.num = atof(t.c_str());
			o.isInt = t.find('.') == std::string::npos;
			// n g R
			if (o.isInt && o.num >= 0) {
				size_t save = pos_;
				Obj g;
				SkipWhite();
				if (pos_ < n_ && isdigit(p_[pos_])) {
					size_t gs = pos_;
					while (pos_ < n_ && isdigit(p_[pos_]))
						pos_++;
					std::string gt((const char *)p_ + gs, pos_ - gs);
					SkipWhite();
					if (pos_ < n_ && p_[pos_] == 'R' && (pos_ + 1 >= n_ || IsWhite(p_[pos_ + 1]) || IsDelim(p_[pos_ + 1]))) {
						pos_++;
						o.type = Obj::Ref;
						o.ref = (int)o.num;
						o.gen = atoi(gt.c_str());
						return true;
					}
				}
				pos_ = save;
			}
			return true;
		}
		// keyword
		size_t s = pos_;
		while (pos_ < n_ && !IsWhite(p_[pos_]) && !IsDelim(p_[pos_]))
			pos_++;
		if (pos_ == s)
			pos_++;
		o.str.assign((const char *)p_ + s, pos_ - s);
		if (o.str == "true" || o.str == "false") {
			o.type = Obj::Bool;
			o.num = o.str == "true";
		} else if (o.str == "null") {
			o.type = Obj::Null;
		} else
			o.type = Obj::Keyword;
		return true;
	}

private:
	void ReadLiteral(std::string &out)
	{
		pos_++;
		int depth = 1;
		while (pos_ < n_) {
			int c = p_[pos_++];
			if (c == '\\' && pos_ < n_) {
				int e = p_[pos_++];
				switch (e) {
				case 'n': out += '\n'; break;
				case 'r': out += '\r'; break;
				case 't': out += '\t'; break;
				case 'b': out += '\b'; break;
				case 'f': out += '\f'; break;
				case '\r': if (pos_ < n_ && p_[pos_] == '\n') pos_++; break;
				case '\n': break;
				default:
					if (e >= '0' && e <= '7') {
						int v = e - '0';
						for (int k = 0; k < 2 && pos_ < n_ && p_[pos_] >= '0' && p_[pos_] <= '7'; k++)
							v = v * 8 + (p_[pos_++] - '0');
						out += (char)v;
					} else
						out += (char)e;
				}
				continue;
			}
			if (c == '(')
				depth++;
			else if (c == ')' && --depth == 0)
				return;
			out += (char)c;
		}
	}

	const uint8_t *p_;
	size_t n_;
	size_t pos_;
};

// ---------------------------------------------------------------- filters

bool ApplyPredictor(Bytes &data, const Obj &parms)
{
	int pred = parms["Predictor"].Is(Obj::Num) ? parms["Predictor"].Int() : 1;
	if (pred <= 1)
		return true;
	int colors = parms["Colors"].Is(Obj::Num) ? parms["Colors"].Int() : 1;
	int bpc = parms["BitsPerComponent"].Is(Obj::Num) ? parms["BitsPerComponent"].Int() : 8;
	int columns = parms["Columns"].Is(Obj::Num) ? parms["Columns"].Int() : 1;
	if (colors < 1 || colors > 32 || bpc < 1 || bpc > 16 || columns < 1)
		return false;
	size_t rowBytes = ((size_t)columns * colors * bpc + 7) / 8;
	size_t bpp = std::max<size_t>(1, (size_t)colors * bpc / 8);
	if (pred == 2) {	// TIFF, 8 bit only
		if (bpc != 8)
			return true;
		for (size_t r = 0; r + rowBytes <= data.size(); r += rowBytes)
			for (size_t i = bpp; i < rowBytes; i++)
				data[r + i] = (uint8_t)(data[r + i] + data[r + i - bpp]);
		return true;
	}
	Bytes out;
	out.reserve(data.size());
	Bytes prev(rowBytes, 0), cur(rowBytes);
	for (size_t pos = 0; pos + 1 <= data.size();) {
		int f = data[pos++];
		size_t n = std::min(rowBytes, data.size() - pos);
		memcpy(cur.data(), &data[pos], n);
		std::fill(cur.begin() + n, cur.end(), 0);
		pos += n;
		for (size_t i = 0; i < rowBytes; i++) {
			int a = i >= bpp ? cur[i - bpp] : 0, b = prev[i], c = i >= bpp ? prev[i - bpp] : 0;
			int v = cur[i];
			switch (f) {
			case 1: v += a; break;
			case 2: v += b; break;
			case 3: v += (a + b) / 2; break;
			case 4: {
				int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
				v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
				break;
			}
			default: break;
			}
			cur[i] = (uint8_t)v;
		}
		out.insert(out.end(), cur.begin(), cur.end());
		prev = cur;
	}
	data.swap(out);
	return true;
}

bool Lzw(const Bytes &in, Bytes &out, int early)
{
	std::vector<Bytes> table;
	auto reset = [&table]() {
		table.clear();
		for (int i = 0; i < 256; i++)
			table.push_back(Bytes(1, (uint8_t)i));
		table.push_back(Bytes());	// 256 clear
		table.push_back(Bytes());	// 257 end
	};
	reset();
	int bits = 9;
	uint32_t buf = 0;
	int have = 0;
	int prev = -1;
	out.clear();
	for (size_t i = 0; i < in.size() || have >= bits;) {
		while (have < bits && i < in.size()) {
			buf = buf << 8 | in[i++];
			have += 8;
		}
		if (have < bits)
			break;
		int code = (int)(buf >> (have - bits) & ((1u << bits) - 1));
		have -= bits;
		if (code == 256) {
			reset();
			bits = 9;
			prev = -1;
			continue;
		}
		if (code == 257)
			break;
		Bytes entry;
		if (code < (int)table.size())
			entry = table[code];
		else if (code == (int)table.size() && prev >= 0) {
			entry = table[prev];
			entry.push_back(table[prev][0]);
		} else
			return !out.empty();
		out.insert(out.end(), entry.begin(), entry.end());
		if (prev >= 0 && table.size() < 4096) {
			Bytes e = table[prev];
			e.push_back(entry[0]);
			table.push_back(e);
		}
		prev = code;
		size_t next = table.size() + early;
		bits = next >= 2048 ? 12 : next >= 1024 ? 11 : next >= 512 ? 10 : 9;
	}
	return true;
}

bool AsciiHex(const Bytes &in, Bytes &out)
{
	out.clear();
	int hi = -1;
	for (uint8_t c : in) {
		if (c == '>')
			break;
		if (!isxdigit(c))
			continue;
		int v = isdigit(c) ? c - '0' : (c | 32) - 'a' + 10;
		if (hi < 0)
			hi = v;
		else {
			out.push_back((uint8_t)(hi << 4 | v));
			hi = -1;
		}
	}
	if (hi >= 0)
		out.push_back((uint8_t)(hi << 4));
	return true;
}

bool Ascii85(const Bytes &in, Bytes &out)
{
	out.clear();
	uint32_t tuple = 0;
	int count = 0;
	size_t i = 0;
	if (in.size() >= 2 && in[0] == '<' && in[1] == '~')
		i = 2;
	for (; i < in.size(); i++) {
		int c = in[i];
		if (c == '~')
			break;
		if (IsWhite(c))
			continue;
		if (c == 'z' && count == 0) {
			out.insert(out.end(), 4, 0);
			continue;
		}
		if (c < '!' || c > 'u')
			return false;
		tuple = tuple * 85 + (c - '!');
		if (++count == 5) {
			for (int k = 3; k >= 0; k--)
				out.push_back((uint8_t)(tuple >> 8 * k));
			tuple = 0;
			count = 0;
		}
	}
	if (count > 1) {
		for (int k = count; k < 5; k++)
			tuple = tuple * 85 + 84;
		for (int k = 0; k < count - 1; k++)
			out.push_back((uint8_t)(tuple >> 8 * (3 - k)));
	}
	return true;
}

bool RunLength(const Bytes &in, Bytes &out)
{
	out.clear();
	for (size_t i = 0; i < in.size();) {
		int n = in[i++];
		if (n == 128)
			break;
		if (n < 128) {
			size_t k = std::min<size_t>(n + 1, in.size() - i);
			out.insert(out.end(), in.begin() + i, in.begin() + i + k);
			i += k;
		} else if (i < in.size()) {
			out.insert(out.end(), 257 - n, in[i++]);
		}
	}
	return true;
}

std::string FullFilterName(const std::string &n)
{
	static const std::map<std::string, std::string> abbrev = {
		{"AHx", "ASCIIHexDecode"}, {"A85", "ASCII85Decode"}, {"LZW", "LZWDecode"},
		{"Fl", "FlateDecode"}, {"RL", "RunLengthDecode"}, {"CCF", "CCITTFaxDecode"},
		{"DCT", "DCTDecode"}};
	auto it = abbrev.find(n);
	return it == abbrev.end() ? n : it->second;
}

bool IsImageFilter(const std::string &f)
{
	return f == "DCTDecode" || f == "CCITTFaxDecode" || f == "JPXDecode" || f == "JBIG2Decode";
}

// ------------------------------------------------------------------- file

class PdfDoc
{
public:
	explicit PdfDoc(Bytes &&data) : data_(std::move(data)) {}

	bool Load(std::string &err);
	const Obj &Resolve(const Obj &o, int depth = 0);
	// Stream data with all filters applied but a final image filter, whose
	// name and parameters come back in imageFilter / imageParms.
	bool StreamData(const Obj &s, Bytes &out, std::string &imageFilter, Obj &imageParms, std::string &err);
	const std::vector<Obj> &Pages() const { return pages_; }

private:
	struct Entry
	{
		int type = 0;	// 1 in file, 2 in object stream
		size_t off = 0;
		int stm = 0, idx = 0;
	};

	bool LoadXref(size_t off, std::set<size_t> &seen, int depth);
	bool LoadXrefTable(Lexer &lx);
	bool LoadXrefStream(const Obj &s);
	void Rebuild();
	bool ParseAt(size_t off, int num, Obj &o);
	bool FromObjStm(int stm, int idx, int num, Obj &o);
	void CollectPages(const Obj &node, Obj resources, Obj mediaBox, Obj rotate, std::set<int> &seen, int depth);
	void AddEntry(int num, const Entry &e)
	{
		if (!xref_.count(num))
			xref_[num] = e;
	}

	Bytes data_;
	std::map<int, Entry> xref_;
	std::map<int, Obj> cache_;
	std::set<int> resolving_;
	Obj trailer_;
	std::vector<Obj> pages_;	// dictionaries with inherited keys filled in
};

bool PdfDoc::ParseAt(size_t off, int num, Obj &o)
{
	if (off >= data_.size())
		return false;
	Lexer lx(data_.data(), data_.size(), off);
	Obj n, g, kw;
	if (!lx.Read(n) || !lx.Read(g) || !lx.Read(kw) || !n.Is(Obj::Num) || !kw.Is(Obj::Keyword) || kw.str != "obj")
		return false;
	if (num >= 0 && n.Int() != num)
		return false;
	if (!lx.Read(o))
		return false;
	if (!o.Is(Obj::Dic))
		return true;
	size_t save = lx.Pos();
	Obj s;
	if (!lx.Read(s) || !s.Is(Obj::Keyword) || s.str != "stream") {
		lx.Seek(save);
		return true;
	}
	size_t p = lx.Pos();
	if (p < data_.size() && data_[p] == '\r')
		p++;
	if (p < data_.size() && data_[p] == '\n')
		p++;
	o.type = Obj::Stream;
	o.start = p;
	// Length may be wrong or point at an object not yet known
	long len = -1;
	const Obj &lenObj = o["Length"];
	if (lenObj.Is(Obj::Num))
		len = lenObj.Int();
	else if (lenObj.Is(Obj::Ref) && lenObj.ref != num) {
		const Obj &r = Resolve(lenObj);
		if (r.Is(Obj::Num))
			len = r.Int();
	}
	auto endsAt = [this](size_t e) {
		size_t q = e;
		while (q < data_.size() && IsWhite(data_[q]))
			q++;
		return q + 9 <= data_.size() && memcmp(&data_[q], "endstream", 9) == 0;
	};
	if (len >= 0 && p + len <= data_.size() && endsAt(p + len)) {
		o.length = len;
		return true;
	}
	static const char kEnd[] = "endstream";
	auto it = std::search(data_.begin() + p, data_.end(), kEnd, kEnd + 9);
	size_t e = it - data_.begin();
	while (e > p && (data_[e - 1] == '\n' || data_[e - 1] == '\r'))
		e--;
	o.length = e - p;
	return true;
}

bool PdfDoc::FromObjStm(int stm, int idx, int num, Obj &o)
{
	const Obj &s = Resolve([&] { Obj r; r.type = Obj::Ref; r.ref = stm; return r; }());
	if (!s.Is(Obj::Stream))
		return false;
	Bytes body;
	std::string imgF, err;
	Obj imgP;
	if (!StreamData(s, body, imgF, imgP, err))
		return false;
	int n = s["N"].Int(), first = s["First"].Int();
	Lexer lx(body.data(), body.size());
	int foundOff = -1;
	for (int i = 0; i < n; i++) {
		Obj on, oo;
		if (!lx.Read(on) || !lx.Read(oo))
			return false;
		if (on.Int() == num && (i == idx || foundOff < 0))
			foundOff = oo.Int();
	}
	if (foundOff < 0)
		return false;
	Lexer ol(body.data(), body.size(), (size_t)first + foundOff);
	return ol.Read(o);
}

const Obj &PdfDoc::Resolve(const Obj &o, int depth)
{
	if (!o.Is(Obj::Ref))
		return o;
	auto c = cache_.find(o.ref);
	if (c != cache_.end())
		return c->second.Is(Obj::Ref) && depth < 16 ? Resolve(c->second, depth + 1) : c->second;
	if (resolving_.count(o.ref) || depth > 16)
		return kNull;
	resolving_.insert(o.ref);
	Obj v;
	auto it = xref_.find(o.ref);
	bool ok = false;
	if (it != xref_.end()) {
		if (it->second.type == 1)
			ok = ParseAt(it->second.off, o.ref, v);
		else if (it->second.type == 2)
			ok = FromObjStm(it->second.stm, it->second.idx, o.ref, v);
	}
	resolving_.erase(o.ref);
	if (!ok)
		v = Obj();
	Obj &stored = cache_[o.ref];
	stored = v;
	return stored.Is(Obj::Ref) ? Resolve(stored, depth + 1) : stored;
}

bool PdfDoc::LoadXrefTable(Lexer &lx)
{
	for (;;) {
		Obj a;
		size_t save = lx.Pos();
		if (!lx.Read(a))
			return false;
		if (a.Is(Obj::Keyword) && a.str == "trailer")
			break;
		Obj b;
		if (!a.Is(Obj::Num) || !lx.Read(b) || !b.Is(Obj::Num)) {
			lx.Seek(save);
			return false;
		}
		int start = a.Int(), count = b.Int();
		for (int i = 0; i < count; i++) {
			Obj off, gen, kind;
			if (!lx.Read(off) || !lx.Read(gen) || !lx.Read(kind))
				return false;
			if (kind.Is(Obj::Keyword) && kind.str == "n" && off.num > 0) {
				Entry e;
				e.type = 1;
				e.off = (size_t)off.num;
				AddEntry(start + i, e);
			} else if (kind.Is(Obj::Keyword) && kind.str == "f") {
				AddEntry(start + i, Entry());
			}
		}
	}
	return true;
}

bool PdfDoc::LoadXrefStream(const Obj &s)
{
	Bytes body;
	std::string imgF, err;
	Obj imgP;
	if (!StreamData(s, body, imgF, imgP, err))
		return false;
	const Obj &w = s["W"];
	if (!w.Is(Obj::Arr) || w.arr->size() < 3)
		return false;
	int ws[3];
	for (int i = 0; i < 3; i++)
		ws[i] = (*w.arr)[i].Int();
	int rowLen = ws[0] + ws[1] + ws[2];
	if (rowLen <= 0)
		return false;
	std::vector<int> index;
	if (s["Index"].Is(Obj::Arr))
		for (const Obj &v : *s["Index"].arr)
			index.push_back(v.Int());
	else {
		index.push_back(0);
		index.push_back(s["Size"].Int());
	}
	size_t pos = 0;
	auto field = [&](int width, uint64_t def) -> uint64_t {
		if (width == 0)
			return def;
		uint64_t v = 0;
		for (int i = 0; i < width && pos < body.size(); i++)
			v = v << 8 | body[pos++];
		return v;
	};
	for (size_t k = 0; k + 1 < index.size(); k += 2) {
		for (int i = 0; i < index[k + 1] && pos + rowLen <= body.size(); i++) {
			uint64_t t = field(ws[0], 1), a = field(ws[1], 0), b = field(ws[2], 0);
			Entry e;
			if (t == 1) {
				e.type = 1;
				e.off = (size_t)a;
			} else if (t == 2) {
				e.type = 2;
				e.stm = (int)a;
				e.idx = (int)b;
			}
			AddEntry(index[k] + i, e);
		}
	}
	return true;
}

bool PdfDoc::LoadXref(size_t off, std::set<size_t> &seen, int depth)
{
	if (off >= data_.size() || seen.count(off) || depth > 64)
		return false;
	seen.insert(off);
	Lexer lx(data_.data(), data_.size(), off);
	Obj first;
	size_t save = lx.Pos();
	if (!lx.Read(first))
		return false;
	Obj trailer;
	if (first.Is(Obj::Keyword) && first.str == "xref") {
		if (!LoadXrefTable(lx) || !lx.Read(trailer) || !trailer.Is(Obj::Dic))
			return false;
		// hybrid files: the newer objects are in a stream
		if (trailer["XRefStm"].Is(Obj::Num)) {
			Obj s;
			if (ParseAt((size_t)trailer["XRefStm"].num, -1, s) && s.Is(Obj::Stream))
				LoadXrefStream(s);
		}
	} else {
		lx.Seek(save);
		Obj s;
		if (!ParseAt(off, -1, s) || !s.Is(Obj::Stream) || !s["Type"].IsName("XRef"))
			return false;
		if (!LoadXrefStream(s))
			return false;
		trailer = s;
		trailer.type = Obj::Dic;
	}
	if (!trailer_.dict)
		trailer_ = trailer;
	if (trailer["Prev"].Is(Obj::Num))
		LoadXref((size_t)trailer["Prev"].num, seen, depth + 1);
	return true;
}

// For damaged files: every 'n g obj' in the file, the last one winning.
void PdfDoc::Rebuild()
{
	xref_.clear();
	cache_.clear();
	std::map<int, Entry> found;
	for (size_t i = 0; i + 3 <= data_.size(); i++) {
		if (memcmp(&data_[i], "obj", 3) != 0 || (i + 3 < data_.size() && !IsWhite(data_[i + 3]) && !IsDelim(data_[i + 3])))
			continue;
		size_t j = i;
		while (j > 0 && IsWhite(data_[j - 1])) j--;
		size_t ge = j;
		while (j > 0 && isdigit(data_[j - 1])) j--;
		if (j == ge) continue;
		size_t gs = j;
		while (j > 0 && IsWhite(data_[j - 1])) j--;
		if (j == gs) continue;
		size_t ne = j;
		while (j > 0 && isdigit(data_[j - 1])) j--;
		if (j == ne) continue;
		int num = atoi(std::string((const char *)&data_[j], ne - j).c_str());
		Entry e;
		e.type = 1;
		e.off = j;
		found[num] = e;
	}
	xref_ = found;
	// objects in object streams
	for (auto &kv : found) {
		Obj o;
		if (ParseAt(kv.second.off, kv.first, o) && o.Is(Obj::Stream) && o["Type"].IsName("ObjStm")) {
			Bytes body;
			std::string f, err;
			Obj p;
			if (!StreamData(o, body, f, p, err))
				continue;
			Lexer lx(body.data(), body.size());
			for (int i = 0; i < o["N"].Int(); i++) {
				Obj on, oo;
				if (!lx.Read(on) || !lx.Read(oo))
					break;
				if (!found.count(on.Int())) {
					Entry e;
					e.type = 2;
					e.stm = kv.first;
					e.idx = i;
					xref_[on.Int()] = e;
				}
			}
		}
	}
	// a trailer, or the catalog
	if (!trailer_["Root"].Is(Obj::Ref)) {
		static const char kTrailer[] = "trailer";
		auto it = std::find_end(data_.begin(), data_.end(), kTrailer, kTrailer + 7);
		if (it != data_.end()) {
			Lexer lx(data_.data(), data_.size(), it - data_.begin() + 7);
			Obj t;
			if (lx.Read(t) && t.Is(Obj::Dic) && t["Root"].Is(Obj::Ref))
				trailer_ = t;
		}
	}
	if (!trailer_["Root"].Is(Obj::Ref)) {
		for (auto &kv : xref_) {
			Obj r;
			r.type = Obj::Ref;
			r.ref = kv.first;
			const Obj &o = Resolve(r);
			if (o["Type"].IsName("Catalog")) {
				trailer_ = Obj();
				trailer_.type = Obj::Dic;
				trailer_.dict = std::make_shared<Dict>();
				(*trailer_.dict)["Root"] = r;
				break;
			}
		}
	}
}

void PdfDoc::CollectPages(const Obj &nodeRef, Obj resources, Obj mediaBox, Obj rotate, std::set<int> &seen, int depth)
{
	if (depth > 64 || (nodeRef.Is(Obj::Ref) && seen.count(nodeRef.ref)))
		return;
	if (nodeRef.Is(Obj::Ref))
		seen.insert(nodeRef.ref);
	const Obj &node = Resolve(nodeRef);
	if (!node.Is(Obj::Dic))
		return;
	if (!node["Resources"].Is(Obj::Null))
		resources = node["Resources"];
	if (!node["MediaBox"].Is(Obj::Null))
		mediaBox = node["MediaBox"];
	if (!node["Rotate"].Is(Obj::Null))
		rotate = node["Rotate"];
	const Obj &kids = Resolve(node["Kids"]);
	if (kids.Is(Obj::Arr) && !node["Type"].IsName("Page")) {
		for (const Obj &k : *kids.arr)
			CollectPages(k, resources, mediaBox, rotate, seen, depth + 1);
		return;
	}
	Obj page = node;
	page.dict = std::make_shared<Dict>(*node.dict);
	(*page.dict)["Resources"] = resources;
	(*page.dict)["MediaBox"] = mediaBox;
	(*page.dict)["Rotate"] = rotate;
	pages_.push_back(page);
}

bool PdfDoc::Load(std::string &err)
{
	// startxref
	size_t tail = data_.size() > 2048 ? data_.size() - 2048 : 0;
	static const char kStart[] = "startxref";
	auto it = std::find_end(data_.begin() + tail, data_.end(), kStart, kStart + 9);
	bool ok = false;
	if (it != data_.end()) {
		Lexer lx(data_.data(), data_.size(), it - data_.begin() + 9);
		Obj off;
		std::set<size_t> seen;
		if (lx.Read(off) && off.Is(Obj::Num))
			ok = LoadXref((size_t)off.num, seen, 0);
	}
	if (!ok || !trailer_["Root"].Is(Obj::Ref) || !Resolve(trailer_["Root"]).Is(Obj::Dic))
		Rebuild();
	if (!trailer_["Encrypt"].Is(Obj::Null)) {
		err = "encrypted PDF files are not supported";
		return false;
	}
	const Obj &root = Resolve(trailer_["Root"]);
	if (!root.Is(Obj::Dic)) {
		err = "damaged PDF: no document catalog";
		return false;
	}
	std::set<int> seen;
	CollectPages(root["Pages"], Obj(), Obj(), Obj(), seen, 0);
	if (pages_.empty()) {
		err = "PDF has no pages";
		return false;
	}
	return true;
}

bool PdfDoc::StreamData(const Obj &s, Bytes &out, std::string &imageFilter, Obj &imageParms, std::string &err)
{
	imageFilter.clear();
	imageParms = Obj();
	if (s.data)
		out = *s.data;
	else {
		if (s.start + s.length > data_.size()) {
			err = "damaged stream";
			return false;
		}
		out.assign(data_.begin() + s.start, data_.begin() + s.start + s.length);
	}
	const Obj &f = Resolve(!s["Filter"].Is(Obj::Null) ? s["Filter"] : s["F"]);
	const Obj &p = Resolve(!s["DecodeParms"].Is(Obj::Null) ? s["DecodeParms"] : s["DP"]);
	std::vector<std::string> filters;
	std::vector<Obj> parms;
	if (f.Is(Obj::Name)) {
		filters.push_back(FullFilterName(f.str));
		parms.push_back(p.Is(Obj::Arr) && !p.arr->empty() ? Resolve((*p.arr)[0]) : p);
	} else if (f.Is(Obj::Arr)) {
		for (size_t i = 0; i < f.arr->size(); i++) {
			filters.push_back(FullFilterName(Resolve((*f.arr)[i]).str));
			parms.push_back(p.Is(Obj::Arr) && i < p.arr->size() ? Resolve((*p.arr)[i]) : Obj());
		}
	}
	for (size_t i = 0; i < filters.size(); i++) {
		const std::string &name = filters[i];
		Bytes next;
		if (IsImageFilter(name)) {
			if (i + 1 != filters.size()) {
				err = name + " before other filters";
				return false;
			}
			imageFilter = name;
			imageParms = parms[i];
			return true;
		}
		bool ok;
		if (name == "FlateDecode") {
			ok = Inflate(out.data(), out.size(), next) && ApplyPredictor(next, parms[i]);
		} else if (name == "LZWDecode") {
			int early = parms[i]["EarlyChange"].Is(Obj::Num) ? parms[i]["EarlyChange"].Int() : 1;
			ok = Lzw(out, next, early) && ApplyPredictor(next, parms[i]);
		} else if (name == "ASCIIHexDecode") {
			ok = AsciiHex(out, next);
		} else if (name == "ASCII85Decode") {
			ok = Ascii85(out, next);
		} else if (name == "RunLengthDecode") {
			ok = RunLength(out, next);
		} else {
			err = "unsupported filter " + name;
			return false;
		}
		if (!ok) {
			err = "damaged " + name + " data";
			return false;
		}
		out.swap(next);
	}
	return true;
}

// ----------------------------------------------------------------- images

struct Matrix
{
	double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
	Matrix operator*(const Matrix &m) const	// this, then m
	{
		Matrix r;
		r.a = a * m.a + b * m.c;
		r.b = a * m.b + b * m.d;
		r.c = c * m.a + d * m.c;
		r.d = c * m.b + d * m.d;
		r.e = e * m.a + f * m.c + m.e;
		r.f = e * m.b + f * m.d + m.f;
		return r;
	}
};

struct Drawn
{
	Obj image;		// stream (inline images carry their data)
	Obj resources;	// for named colour spaces
	Matrix ctm;
	double Area() const { return std::fabs(ctm.a * ctm.d - ctm.b * ctm.c); }
};

class PdfPages : public ImageFile
{
public:
	explicit PdfPages(Bytes &&data) : doc_(std::move(data)) {}
	bool Load(std::string &err) { return doc_.Load(err); }
	size_t PageCount() const override { return doc_.Pages().size(); }
	const char *Format() const override { return "pdf"; }
	bool ReadPage(size_t index, Image &image, std::string &err) override;

private:
	void Scan(const Bytes &content, const Obj &resources, Matrix ctm, std::vector<Drawn> &out, int depth);
	bool Decode(const Drawn &d, Image &img, std::string &err);
	// Components, and for Indexed the base components and the table.
	bool ColourSpace(const Obj &cs, const Obj &resources, int &n, int &baseN, Bytes &lookup, bool &separation, int depth = 0);

	PdfDoc doc_;
	std::set<int> formsSeen_;	// forms being scanned: no loops
};

void PdfPages::Scan(const Bytes &content, const Obj &resources, Matrix ctm, std::vector<Drawn> &out, int depth)
{
	if (depth > 12)
		return;
	Lexer lx(content.data(), content.size());
	std::vector<Obj> ops;
	std::vector<Matrix> stack;
	const Obj &xobjects = doc_.Resolve(doc_.Resolve(resources)["XObject"]);
	Obj o;
	while (lx.Read(o)) {
		if (!o.Is(Obj::Keyword)) {
			ops.push_back(o);
			if (ops.size() > 64)
				ops.erase(ops.begin());
			continue;
		}
		const std::string &op = o.str;
		if (op == "q") {
			stack.push_back(ctm);
		} else if (op == "Q") {
			if (!stack.empty()) {
				ctm = stack.back();
				stack.pop_back();
			}
		} else if (op == "cm" && ops.size() >= 6) {
			Matrix m;
			size_t k = ops.size() - 6;
			m.a = ops[k].num; m.b = ops[k + 1].num; m.c = ops[k + 2].num;
			m.d = ops[k + 3].num; m.e = ops[k + 4].num; m.f = ops[k + 5].num;
			ctm = m * ctm;
		} else if (op == "Do" && !ops.empty() && ops.back().Is(Obj::Name)) {
			const Obj &ref = xobjects[ops.back().str];
			const Obj &x = doc_.Resolve(ref);
			if (x.Is(Obj::Stream) && x["Subtype"].IsName("Image")) {
				Drawn d;
				d.image = x;
				d.resources = resources;
				d.ctm = ctm;
				out.push_back(d);
			} else if (x.Is(Obj::Stream) && x["Subtype"].IsName("Form") && !(ref.Is(Obj::Ref) && formsSeen_.count(ref.ref))) {
				if (ref.Is(Obj::Ref))
					formsSeen_.insert(ref.ref);
				Matrix m;
				const Obj &mo = doc_.Resolve(x["Matrix"]);
				if (mo.Is(Obj::Arr) && mo.arr->size() == 6) {
					m.a = (*mo.arr)[0].num; m.b = (*mo.arr)[1].num; m.c = (*mo.arr)[2].num;
					m.d = (*mo.arr)[3].num; m.e = (*mo.arr)[4].num; m.f = (*mo.arr)[5].num;
				}
				Bytes body;
				std::string f, err;
				Obj p;
				if (doc_.StreamData(x, body, f, p, err) && f.empty())
					Scan(body, x["Resources"].Is(Obj::Null) ? resources : x["Resources"], m * ctm, out, depth + 1);
				if (ref.Is(Obj::Ref))
					formsSeen_.erase(ref.ref);
			}
		} else if (op == "BI") {
			// inline image: key value pairs up to ID, data up to EI
			Drawn d;
			d.image.type = Obj::Stream;
			d.image.dict = std::make_shared<Dict>();
			Obj k, v;
			while (lx.Read(k) && !(k.Is(Obj::Keyword) && k.str == "ID")) {
				if (!k.Is(Obj::Name) || !lx.Read(v))
					break;
				static const std::map<std::string, std::string> keys = {
					{"BPC", "BitsPerComponent"}, {"CS", "ColorSpace"}, {"D", "Decode"},
					{"DP", "DecodeParms"}, {"F", "Filter"}, {"H", "Height"}, {"IM", "ImageMask"},
					{"I", "Interpolate"}, {"W", "Width"}};
				auto it = keys.find(k.str);
				if (v.Is(Obj::Name)) {
					static const std::map<std::string, std::string> names = {
						{"G", "DeviceGray"}, {"RGB", "DeviceRGB"}, {"CMYK", "DeviceCMYK"}, {"I", "Indexed"}};
					auto n = names.find(v.str);
					if (n != names.end() && it != keys.end() && it->second == "ColorSpace")
						v.str = n->second;
				}
				(*d.image.dict)[it == keys.end() ? k.str : it->second] = v;
			}
			size_t start = lx.Pos() + 1;	// one white space after ID
			size_t e = start;
			const uint8_t *p = content.data();
			while (e + 2 <= content.size()) {
				if (p[e] == 'E' && p[e + 1] == 'I' && (e == 0 || IsWhite(p[e - 1])) &&
						(e + 2 == content.size() || IsWhite(p[e + 2])))
					break;
				e++;
			}
			size_t end = e > start && IsWhite(p[e - 1]) ? e - 1 : e;
			d.image.data = std::make_shared<Bytes>(p + std::min(start, content.size()), p + std::min(end, content.size()));
			lx.Seek(std::min(e + 2, content.size()));
			d.resources = resources;
			d.ctm = ctm;
			out.push_back(d);
		}
		ops.clear();
	}
}

bool PdfPages::ColourSpace(const Obj &csIn, const Obj &resources, int &n, int &baseN, Bytes &lookup,
	bool &separation, int depth)
{
	if (depth > 8)
		return false;
	const Obj &cs = doc_.Resolve(csIn);
	baseN = 0;
	separation = false;
	if (cs.Is(Obj::Name)) {
		if (cs.str == "DeviceGray" || cs.str == "CalGray" || cs.str == "G") { n = 1; return true; }
		if (cs.str == "DeviceRGB" || cs.str == "CalRGB" || cs.str == "RGB") { n = 3; return true; }
		if (cs.str == "DeviceCMYK" || cs.str == "CMYK") { n = 4; return true; }
		const Obj &named = doc_.Resolve(doc_.Resolve(resources)["ColorSpace"])[cs.str];
		if (!named.Is(Obj::Null))
			return ColourSpace(named, resources, n, baseN, lookup, separation, depth + 1);
		return false;
	}
	if (!cs.Is(Obj::Arr) || cs.arr->empty())
		return false;
	const Obj &family = doc_.Resolve((*cs.arr)[0]);
	const Array &a = *cs.arr;
	if (family.IsName("ICCBased") && a.size() > 1) {
		const Obj &s = doc_.Resolve(a[1]);
		n = s["N"].Is(Obj::Num) ? s["N"].Int() : 3;
		return n == 1 || n == 3 || n == 4;
	}
	if ((family.IsName("CalRGB") || family.IsName("Lab"))) { n = 3; return true; }
	if (family.IsName("CalGray")) { n = 1; return true; }
	if ((family.IsName("Indexed") || family.IsName("I")) && a.size() >= 4) {
		int bn, bb;
		Bytes dummy;
		bool sep;
		if (!ColourSpace(a[1], resources, bn, bb, dummy, sep, depth + 1) || bb)
			return false;
		const Obj &l = doc_.Resolve(a[3]);
		if (l.Is(Obj::Str))
			lookup.assign(l.str.begin(), l.str.end());
		else if (l.Is(Obj::Stream)) {
			std::string f, err;
			Obj p;
			if (!doc_.StreamData(l, lookup, f, p, err))
				return false;
		} else
			return false;
		n = 1;
		baseN = bn;
		lookup.resize((size_t)(doc_.Resolve(a[2]).Int() + 1) * bn, 0);
		return true;
	}
	if (family.IsName("Separation") || family.IsName("DeviceN")) {
		n = family.IsName("DeviceN") && a.size() > 1 && doc_.Resolve(a[1]).Is(Obj::Arr)
			? (int)doc_.Resolve(a[1]).arr->size() : 1;
		separation = true;
		return true;
	}
	return false;
}

void SetDpi(Image &img, int dpiX, int dpiY)
{
	if (img.Empty() || dpiX <= 0 || dpiY <= 0)
		return;
	Put32LE(&img.dib[24], (uint32_t)(dpiX * 39.3700787 + 0.5));
	Put32LE(&img.dib[28], (uint32_t)(dpiY * 39.3700787 + 0.5));
}

bool PdfPages::Decode(const Drawn &d, Image &img, std::string &err)
{
	const Obj &s = d.image;
	int w = doc_.Resolve(s["Width"]).Int(), h = doc_.Resolve(s["Height"]).Int();
	if (!CheckSize(w, h, "image", err))
		return false;
	Bytes data;
	std::string filter;
	Obj parms;
	if (!doc_.StreamData(s, data, filter, parms, err))
		return false;
	bool mask = doc_.Resolve(s["ImageMask"]).Is(Obj::Bool) && doc_.Resolve(s["ImageMask"]).num;
	int bpc = mask ? 1 : doc_.Resolve(s["BitsPerComponent"]).Is(Obj::Num) ? doc_.Resolve(s["BitsPerComponent"]).Int() : 8;
	const Obj &decode = doc_.Resolve(s["Decode"]);
	bool inverted = decode.Is(Obj::Arr) && decode.arr->size() >= 2 &&
		doc_.Resolve((*decode.arr)[0]).num > doc_.Resolve((*decode.arr)[1]).num;

	int n = 1, baseN = 0;
	Bytes lookup;
	bool separation = false;
	bool jpxColourSpace = false;	// JPEG 2000 with a colour space given, which wins over the file's
	if (!mask && filter == "JPXDecode") {
		jpxColourSpace = !doc_.Resolve(s["ColorSpace"]).Is(Obj::Null) &&
			ColourSpace(s["ColorSpace"], d.resources, n, baseN, lookup, separation);
		if (!jpxColourSpace) {
			n = 1;
			baseN = 0;
			separation = false;
		}
	} else if (!mask && !ColourSpace(s["ColorSpace"], d.resources, n, baseN, lookup, separation)) {
		if (filter != "DCTDecode") {
			err = "unsupported colour space";
			return false;
		}
	}

	if (filter == "DCTDecode") {
		if (!DecodeJpeg(data.data(), data.size(), img, err))
			return false;
		if (inverted || separation) {
			img.jpeg.clear();
			for (int y = 0; y < img.Height(); y++) {
				uint8_t *r = img.Row(y);
				for (int i = 0; i < img.Stride(); i++)
					r[i] = (uint8_t)(255 - r[i]);
			}
		}
		return true;
	}
	if (filter == "JPXDecode") {
		Jpx jpx;
		if (!DecodeJpx(data.data(), data.size(), baseN != 0, jpx, err))
			return false;
		w = jpx.w;	// the codestream knows better than the dictionary
		h = jpx.h;
		if (!jpxColourSpace)
			n = jpx.n;	// 1 grey, 3 RGB, 4 CMYK
		else if (jpx.n < n) {
			err = "JPEG 2000 image with fewer components than its colour space";
			return false;
		}
		if (jpx.n != n) {	// more components than the colour space: the first ones
			Bytes cut((size_t)w * h * n);
			for (size_t i = 0, j = 0; i < cut.size(); i += n, j += jpx.n)
				memcpy(&cut[i], &jpx.samples[j], n);
			jpx.samples.swap(cut);
		}
		data.swap(jpx.samples);
		bpc = 8;
		inverted = mask && inverted;	// Decode counts only for masks here
	}
	if (filter == "JBIG2Decode") {
		const Obj &globalsRef = doc_.Resolve(parms["JBIG2Globals"]);
		Bytes globals;
		if (globalsRef.Is(Obj::Stream)) {
			std::string gFilter;
			Obj gParms;
			if (!doc_.StreamData(globalsRef, globals, gFilter, gParms, err))
				return false;
			if (!gFilter.empty()) {
				err = "JBIG2 globals with the filter " + gFilter;
				return false;
			}
		}
		Bilevel page;
		if (!DecodeJbig2Embedded(data.data(), data.size(), globals.empty() ? nullptr : globals.data(),
			globals.size(), page, err))
			return false;
		// to PDF samples, 0 black, cut or padded with white to the dictionary's size
		size_t sIn = ((size_t)page.w + 7) / 8, sOut = ((size_t)w + 7) / 8;
		Bytes rows(sOut * h, 0xFF);
		for (int y = 0; y < h && y < page.h; y++)
			for (size_t i = 0; i < std::min(sIn, sOut); i++)
				rows[sOut * y + i] = (uint8_t)~page.bits[sIn * y + i];
		data.swap(rows);
		bpc = 1;
		n = 1;
	}
	if (filter == "CCITTFaxDecode") {
		int k = parms["K"].Is(Obj::Num) ? parms["K"].Int() : 0;
		bool blackIs1 = parms["BlackIs1"].Is(Obj::Bool) && parms["BlackIs1"].num;
		bool align = parms["EncodedByteAlign"].Is(Obj::Bool) && parms["EncodedByteAlign"].num;
		bool eol = parms["EndOfLine"].Is(Obj::Bool) && parms["EndOfLine"].num;
		int cols = parms["Columns"].Is(Obj::Num) ? parms["Columns"].Int() : 1728;
		int rows = parms["Rows"].Is(Obj::Num) && parms["Rows"].Int() > 0 ? parms["Rows"].Int() : h;
		Bytes samples;
		std::string why;
		if (!CheckSize(cols, rows, "fax image", err))
			return false;
		if (!DecodeCcitt(data.data(), data.size(), cols, rows, k, blackIs1, align, eol, samples, why)) {
			err = why;
			return false;
		}
		data.swap(samples);
		bpc = 1;
		n = 1;
		if (cols != w) {	// rows as wide as Columns: cut to Width
			size_t sIn = (cols + 7) / 8, sOut = (w + 7) / 8;
			Bytes cut(sOut * h, 0xFF);
			for (int y = 0; y < h && (size_t)y * sIn < data.size(); y++)
				memcpy(&cut[sOut * y], &data[sIn * y], std::min(sIn, sOut));
			data.swap(cut);
		}
	}

	if (bpc != 1 && bpc != 2 && bpc != 4 && bpc != 8 && bpc != 16) {
		err = "unsupported bits per component";
		return false;
	}
	size_t stride = ((size_t)w * n * bpc + 7) / 8;
	if (data.size() < stride * h)
		data.resize(stride * h, 0);	// cut short: the rest stays dark, like viewers show it

	if (n == 1 && bpc == 1 && !baseN) {
		// 0 is black, both for grey images and masks (0 paints)
		bool oneIsWhite = !inverted;
		if (separation)
			oneIsWhite = !oneIsWhite;	// ink
		img = ImageFromBits(w, h, data.data(), stride, oneIsWhite, 0, 0);
		return true;
	}

	int maxv = (1 << bpc) - 1;
	auto sample = [&](const uint8_t *row, size_t i) -> int {
		switch (bpc) {
		case 1: return row[i >> 3] >> (7 - (i & 7)) & 1;
		case 2: return row[i >> 2] >> (6 - 2 * (i & 3)) & 3;
		case 4: return i & 1 ? row[i >> 1] & 15 : row[i >> 1] >> 4;
		case 8: return row[i];
		default: return row[2 * i];	// high byte of 16
		}
	};
	if (bpc == 16)
		maxv = 255;
	int outN = baseN ? (baseN == 1 ? 1 : 3) : (n == 1 ? 1 : 3);
	if (separation)
		outN = 1;
	std::vector<uint8_t> px((size_t)w * h * outN);
	for (int y = 0; y < h; y++) {
		const uint8_t *row = &data[stride * y];
		for (int x = 0; x < w; x++) {
			uint8_t *o = &px[((size_t)y * w + x) * outN];
			if (baseN) {
				int i = sample(row, x);
				const uint8_t *c = &lookup[std::min<size_t>((size_t)i * baseN, lookup.size() - baseN)];
				if (baseN == 1)
					o[0] = c[0];
				else if (baseN == 3)
					memcpy(o, c, 3);
				else {
					int k = 255 - c[3];
					o[0] = (uint8_t)((255 - c[0]) * k / 255);
					o[1] = (uint8_t)((255 - c[1]) * k / 255);
					o[2] = (uint8_t)((255 - c[2]) * k / 255);
				}
				continue;
			}
			int v[4] = {0, 0, 0, 0};
			for (int c = 0; c < n && c < 4; c++) {
				v[c] = sample(row, (size_t)x * n + c) * 255 / maxv;
				if (inverted)
					v[c] = 255 - v[c];
			}
			if (separation)
				o[0] = (uint8_t)(255 - v[0]);
			else if (n == 1)
				o[0] = (uint8_t)v[0];
			else if (n == 3) {
				o[0] = (uint8_t)v[0]; o[1] = (uint8_t)v[1]; o[2] = (uint8_t)v[2];
			} else {
				int k = 255 - v[3];
				o[0] = (uint8_t)((255 - v[0]) * k / 255);
				o[1] = (uint8_t)((255 - v[1]) * k / 255);
				o[2] = (uint8_t)((255 - v[2]) * k / 255);
			}
		}
	}
	img = outN == 1 ? ImageFromGrey(w, h, px.data(), w, 0, 0) : ImageFromRGB(w, h, px.data(), (size_t)w * 3, 0, 0);
	return true;
}

bool PdfPages::ReadPage(size_t index, Image &image, std::string &err)
{
	if (index >= doc_.Pages().size()) {
		err = "No such page";
		return false;
	}
	const Obj &page = doc_.Pages()[index];
	Bytes content;
	const Obj &c = doc_.Resolve(page["Contents"]);
	auto append = [&](const Obj &s) {
		const Obj &st = doc_.Resolve(s);
		if (!st.Is(Obj::Stream))
			return;
		Bytes b;
		std::string f, e;
		Obj p;
		if (doc_.StreamData(st, b, f, p, e) && f.empty()) {
			content.insert(content.end(), b.begin(), b.end());
			content.push_back('\n');
		}
	};
	if (c.Is(Obj::Arr))
		for (const Obj &s : *c.arr)
			append(s);
	else
		append(c);
	std::vector<Drawn> drawn;
	formsSeen_.clear();
	Scan(content, page["Resources"], Matrix(), drawn, 0);
	if (drawn.empty()) {
		err = "no scanned image on the page (text-only pages are not recognized)";	// the caller names the page
		return false;
	}
	// the largest image on the page is the scan
	const Drawn *best = &drawn[0];
	for (const Drawn &d : drawn)
		if (d.Area() > best->Area())
			best = &d;
	if (!Decode(*best, image, err))
		return false;
	// resolution from the size it is drawn at
	const Matrix &m = best->ctm;
	double wPt = std::hypot(m.a, m.b), hPt = std::hypot(m.c, m.d);
	const Obj &uu = doc_.Resolve(page["UserUnit"]);
	double unit = uu.Is(Obj::Num) && uu.num > 0 ? uu.num : 1;
	if (wPt > 0 && hPt > 0)
		SetDpi(image, (int)(image.Width() * 72 / (wPt * unit) + 0.5), (int)(image.Height() * 72 / (hPt * unit) + 0.5));
	// orientation: how the image is turned on the page, and the page's Rotate
	int turned = (int)std::lround(std::atan2(m.b, m.a) * 180 / M_PI / 90) * 90;	// counterclockwise
	int rotate = doc_.Resolve(page["Rotate"]).Int();
	int clockwise = ((rotate - turned) % 360 + 360) % 360;
	if (m.a * m.d - m.b * m.c < 0 && turned == 0 && m.d < 0) {
		// drawn upside down by a flipping matrix: flip the rows back
		Image f = image;
		f.jpeg.clear();
		for (int y = 0; y < image.Height(); y++)
			memcpy(f.Row(y), image.Row(image.Height() - 1 - y), image.Stride());
		image = std::move(f);
	}
	if (clockwise)
		image = Rotate(image, clockwise);
	return true;
}

} // namespace

std::unique_ptr<ImageFile> OpenPdf(Bytes &&data, std::string &err)
{
	std::unique_ptr<PdfPages> f(new PdfPages(std::move(data)));
	if (!f->Load(err))
		return nullptr;
	return f;
}

} // namespace rdoc
