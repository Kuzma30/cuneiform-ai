// DIB images: access, construction, rotation; zlib, PNG, file helpers.
#include "rdoc_own.h"

#include <zlib.h>

#include <algorithm>
#include <cerrno>
#include <fstream>
#include <sstream>

namespace rdoc {

namespace {

const double kInchPerMeter = 39.3700787;

int HeaderSize(const Bytes &dib) { return dib.size() >= 4 ? (int)Get32LE(&dib[0]) : 0; }

int PaletteEntries(const Bytes &dib)
{
	int bits = Get16LE(&dib[14]);
	if (bits > 8)
		return 0;
	int used = (int)Get32LE(&dib[32]);
	return used ? used : 1 << bits;
}

} // namespace

int Image::Width() const { return (int)Get32LE(&dib[4]); }
int Image::Height() const { return std::abs((int32_t)Get32LE(&dib[8])); }
int Image::Bits() const { return Get16LE(&dib[14]); }
int Image::DpiX() const { return (int)(Get32LE(&dib[24]) / kInchPerMeter + 0.5); }
int Image::DpiY() const { return (int)(Get32LE(&dib[28]) / kInchPerMeter + 0.5); }
int Image::Stride() const { return (Width() * Bits() + 31) / 32 * 4; }

const uint8_t *Image::Palette() const
{
	return Bits() <= 8 ? &dib[HeaderSize(dib)] : nullptr;
}

const uint8_t *Image::Row(int y) const
{
	size_t off = HeaderSize(dib) + 4 * PaletteEntries(dib);
	bool topDown = (int32_t)Get32LE(&dib[8]) < 0;
	int r = topDown ? y : Height() - 1 - y;
	return &dib[off + (size_t)r * Stride()];
}

uint8_t *Image::Row(int y) { return const_cast<uint8_t *>(static_cast<const Image *>(this)->Row(y)); }

bool CheckSize(int64_t w, int64_t h, const char *what, std::string &err)
{
	const int64_t kMaxSide = 32767, kMaxPixels = (int64_t)1 << 28;
	if (w > 0 && h > 0 && w <= kMaxSide && h <= kMaxSide && w * h <= kMaxPixels)
		return true;
	err = std::string(what) + " of unsupported size " + std::to_string(w) + "x" + std::to_string(h)
		+ " (at most 32767 pixels a side and 268 million in all)";
	return false;
}

Image Image::Make(int w, int h, int bits, int dpiX, int dpiY)
{
	Image img;
	int colours = bits <= 8 ? 1 << bits : 0;
	int stride = (w * bits + 31) / 32 * 4;
	img.dib.assign(40 + 4 * colours + (size_t)stride * h, 0);
	uint8_t *p = img.dib.data();
	Put32LE(p, 40);
	Put32LE(p + 4, w);
	Put32LE(p + 8, h);
	Put16LE(p + 12, 1);
	Put16LE(p + 14, bits);
	Put32LE(p + 20, stride * h);
	Put32LE(p + 24, (uint32_t)(dpiX * kInchPerMeter + 0.5));
	Put32LE(p + 28, (uint32_t)(dpiY * kInchPerMeter + 0.5));
	Put32LE(p + 32, colours);
	for (int i = 0; i < colours; i++) {
		int v = colours == 2 ? i * 255 : i * 255 / (colours - 1);
		p[40 + 4 * i] = p[41 + 4 * i] = p[42 + 4 * i] = (uint8_t)v;
	}
	return img;
}

Image ImageFromGrey(int w, int h, const uint8_t *data, size_t stride, int dpiX, int dpiY)
{
	Image img = Image::Make(w, h, 8, dpiX, dpiY);
	for (int y = 0; y < h; y++)
		memcpy(img.Row(y), data + y * stride, w);
	return img;
}

Image ImageFromRGB(int w, int h, const uint8_t *data, size_t stride, int dpiX, int dpiY)
{
	Image img = Image::Make(w, h, 24, dpiX, dpiY);
	for (int y = 0; y < h; y++) {
		const uint8_t *s = data + y * stride;
		uint8_t *d = img.Row(y);
		for (int x = 0; x < w; x++, s += 3, d += 3) {
			d[0] = s[2];
			d[1] = s[1];
			d[2] = s[0];
		}
	}
	return img;
}

Image ImageFromBits(int w, int h, const uint8_t *data, size_t stride, bool oneIsWhite, int dpiX, int dpiY)
{
	Image img = Image::Make(w, h, 1, dpiX, dpiY);	// palette: 0 black, 1 white
	size_t n = (w + 7) / 8;
	for (int y = 0; y < h; y++) {
		uint8_t *d = img.Row(y);
		const uint8_t *s = data + y * stride;
		for (size_t i = 0; i < n; i++)
			d[i] = oneIsWhite ? s[i] : (uint8_t)~s[i];
		if (w % 8)
			d[n - 1] &= (uint8_t)(0xFF << (8 - w % 8));
	}
	return img;
}

int PixelGrey(const Image &img, const uint8_t *row, int x)
{
	switch (img.Bits()) {
	case 1: {
		const uint8_t *pal = img.Palette();
		int i = row[x >> 3] >> (7 - (x & 7)) & 1;
		return (pal[4 * i] * 11 + pal[4 * i + 1] * 59 + pal[4 * i + 2] * 30) / 100;
	}
	case 4: {
		const uint8_t *pal = img.Palette();
		int i = x & 1 ? row[x >> 1] & 15 : row[x >> 1] >> 4;
		return (pal[4 * i] * 11 + pal[4 * i + 1] * 59 + pal[4 * i + 2] * 30) / 100;
	}
	case 8: {
		const uint8_t *pal = img.Palette();
		int i = row[x];
		return (pal[4 * i] * 11 + pal[4 * i + 1] * 59 + pal[4 * i + 2] * 30) / 100;
	}
	default:
		return (row[3 * x] * 11 + row[3 * x + 1] * 59 + row[3 * x + 2] * 30) / 100;
	}
}

bool IsGrey(const Image &img)
{
	if (img.Bits() <= 8) {
		const uint8_t *pal = img.Palette();
		int n = 1 << img.Bits();
		for (int i = 0; i < n; i++)
			if (pal[4 * i] != pal[4 * i + 1] || pal[4 * i] != pal[4 * i + 2])
				return false;
		return true;
	}
	for (int y = 0; y < img.Height(); y++) {
		const uint8_t *r = img.Row(y);
		for (int x = 0; x < img.Width(); x++, r += 3)
			if (r[0] != r[1] || r[0] != r[2])
				return false;
	}
	return true;
}

void SetDpi(Image &img, int dpiX, int dpiY)
{
	if (img.Empty() || dpiX <= 0 || dpiY <= 0)
		return;
	Put32LE(&img.dib[24], (uint32_t)(dpiX * 39.3700787 + 0.5));
	Put32LE(&img.dib[28], (uint32_t)(dpiY * 39.3700787 + 0.5));
}

Image Rotate(const Image &src, int degrees)
{
	degrees = ((degrees % 360) + 360) % 360;
	if (degrees == 0 || src.Empty())
		return src;
	int w = src.Width(), h = src.Height(), bits = src.Bits();
	bool swap = degrees != 180;
	int nw = swap ? h : w, nh = swap ? w : h;
	Image dst = Image::Make(nw, nh, bits, swap ? src.DpiY() : src.DpiX(), swap ? src.DpiX() : src.DpiY());
	if (bits <= 8)
		memcpy(const_cast<uint8_t *>(dst.Palette()), src.Palette(), 4 << bits);
	auto get = [&](int x, int y) -> uint32_t {
		const uint8_t *r = src.Row(y);
		switch (bits) {
		case 1: return r[x >> 3] >> (7 - (x & 7)) & 1;
		case 4: return x & 1 ? r[x >> 1] & 15 : r[x >> 1] >> 4;
		case 8: return r[x];
		default: return r[3 * x] | r[3 * x + 1] << 8 | r[3 * x + 2] << 16;
		}
	};
	for (int y = 0; y < nh; y++) {
		uint8_t *d = dst.Row(y);
		for (int x = 0; x < nw; x++) {
			int sx, sy;
			if (degrees == 90) { sx = y; sy = h - 1 - x; }
			else if (degrees == 180) { sx = w - 1 - x; sy = h - 1 - y; }
			else { sx = w - 1 - y; sy = x; }
			uint32_t v = get(sx, sy);
			switch (bits) {
			case 1: d[x >> 3] |= (uint8_t)(v << (7 - (x & 7))); break;
			case 4: d[x >> 1] |= (uint8_t)(x & 1 ? v : v << 4); break;
			case 8: d[x] = (uint8_t)v; break;
			default: d[3 * x] = (uint8_t)v; d[3 * x + 1] = (uint8_t)(v >> 8); d[3 * x + 2] = (uint8_t)(v >> 16);
			}
		}
	}
	return dst;
}

// ------------------------------------------------------------------- zlib

bool Inflate(const uint8_t *data, size_t size, Bytes &out)
{
	z_stream z;
	memset(&z, 0, sizeof z);
	if (inflateInit(&z) != Z_OK)
		return false;
	out.clear();
	z.next_in = const_cast<Bytef *>(data);
	z.avail_in = (uInt)size;
	uint8_t buf[65536];
	int rc;
	do {
		z.next_out = buf;
		z.avail_out = sizeof buf;
		rc = inflate(&z, Z_NO_FLUSH);
		out.insert(out.end(), buf, buf + (sizeof buf - z.avail_out));
	} while (rc == Z_OK && (z.avail_in > 0 || z.avail_out == 0));
	inflateEnd(&z);
	// a damaged tail still gives what came before it, as viewers do
	return rc == Z_STREAM_END || rc == Z_OK || (rc == Z_DATA_ERROR && !out.empty()) ||
		(rc == Z_BUF_ERROR && !out.empty());
}

Bytes Deflate(const uint8_t *data, size_t size, int level)
{
	uLongf n = compressBound((uLong)size);
	Bytes out(n);
	if (compress2(out.data(), &n, data, (uLong)size, level) != Z_OK)
		return Bytes();
	out.resize(n);
	return out;
}

uint32_t Crc32(const uint8_t *data, size_t size, uint32_t crc)
{
	return (uint32_t)crc32(crc, data, (uInt)size);
}

// -------------------------------------------------------------------- PNG

bool WritePng(const Image &img, const std::string &path, std::string &err)
{
	Bytes png = EncodePng(img);
	if (png.empty()) {
		err = "cannot make a PNG of the image";
		return false;
	}
	return WriteWholeFile(path, std::string(png.begin(), png.end()), err);
}

Bytes EncodePng(const Image &img)
{
	int w = img.Width(), h = img.Height(), bits = img.Bits();
	bool grey = IsGrey(img);
	int outBits = bits == 1 && grey ? 1 : 8;
	int channels = bits == 1 || grey ? 1 : 3;
	size_t rowBytes = outBits == 1 ? (w + 7) / 8 : (size_t)w * channels;
	Bytes raw;
	raw.reserve((rowBytes + 1) * h);
	const uint8_t *pal = img.Palette();
	bool invert = bits == 1 && pal && pal[0] > pal[4];	// entry 0 white
	for (int y = 0; y < h; y++) {
		const uint8_t *r = img.Row(y);
		raw.push_back(0);	// filter none
		if (outBits == 1) {
			// PNG grey 1 bit: 0 black, 1 white
			for (size_t i = 0; i < rowBytes; i++)
				raw.push_back(invert ? (uint8_t)~r[i] : r[i]);
		} else if (channels == 1) {
			for (int x = 0; x < w; x++)
				raw.push_back((uint8_t)PixelGrey(img, r, x));
		} else if (bits == 24) {
			for (int x = 0; x < w; x++) {
				raw.push_back(r[3 * x + 2]);
				raw.push_back(r[3 * x + 1]);
				raw.push_back(r[3 * x]);
			}
		} else {	// palette image in colour
			for (int x = 0; x < w; x++) {
				int i = bits == 8 ? r[x] : bits == 4 ? (x & 1 ? r[x >> 1] & 15 : r[x >> 1] >> 4)
					: r[x >> 3] >> (7 - (x & 7)) & 1;
				raw.push_back(pal[4 * i + 2]);
				raw.push_back(pal[4 * i + 1]);
				raw.push_back(pal[4 * i]);
			}
		}
	}
	Bytes out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
	auto chunk = [&out](const char *type, const Bytes &body) {
		uint8_t len[4] = {(uint8_t)(body.size() >> 24), (uint8_t)(body.size() >> 16),
			(uint8_t)(body.size() >> 8), (uint8_t)body.size()};
		out.insert(out.end(), len, len + 4);
		size_t start = out.size();
		out.insert(out.end(), type, type + 4);
		out.insert(out.end(), body.begin(), body.end());
		uint32_t crc = Crc32(&out[start], out.size() - start);
		uint8_t c[4] = {(uint8_t)(crc >> 24), (uint8_t)(crc >> 16), (uint8_t)(crc >> 8), (uint8_t)crc};
		out.insert(out.end(), c, c + 4);
	};
	auto be32 = [](Bytes &b, uint32_t v) {
		b.push_back((uint8_t)(v >> 24)); b.push_back((uint8_t)(v >> 16));
		b.push_back((uint8_t)(v >> 8)); b.push_back((uint8_t)v);
	};
	Bytes ihdr;
	be32(ihdr, w);
	be32(ihdr, h);
	ihdr.push_back((uint8_t)outBits);
	ihdr.push_back(channels == 1 ? 0 : 2);
	ihdr.push_back(0);
	ihdr.push_back(0);
	ihdr.push_back(0);
	chunk("IHDR", ihdr);
	if (img.DpiX() > 0 && img.DpiY() > 0) {
		Bytes phys;
		be32(phys, (uint32_t)(img.DpiX() * kInchPerMeter + 0.5));
		be32(phys, (uint32_t)(img.DpiY() * kInchPerMeter + 0.5));
		phys.push_back(1);
		chunk("pHYs", phys);
	}
	chunk("IDAT", Deflate(raw.data(), raw.size(), 9));
	chunk("IEND", Bytes());
	return out;
}

// ------------------------------------------------------------------ files

bool ReadWholeFile(const std::string &path, Bytes &data, std::string &err)
{
	std::ifstream f(path, std::ios::binary);
	if (!f) {
		err = "Could not open file " + path + ": " + strerror(errno);
		return false;
	}
	data.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
	if (f.bad()) {
		err = "Could not read file " + path;
		return false;
	}
	return true;
}

bool WriteWholeFile(const std::string &path, const std::string &data, std::string &err)
{
	std::ofstream f(path, std::ios::binary | std::ios::trunc);
	if (!f) {
		err = "Could not create file " + path + ": " + strerror(errno);
		return false;
	}
	f.write(data.data(), data.size());
	f.close();
	if (!f) {
		err = "Could not write file " + path;
		return false;
	}
	return true;
}

std::string XmlEscape(const std::string &s)
{
	std::string r;
	r.reserve(s.size());
	for (char c : s) {
		switch (c) {
		case '&': r += "&amp;"; break;
		case '<': r += "&lt;"; break;
		case '>': r += "&gt;"; break;
		case '"': r += "&quot;"; break;
		default:
			// XML 1.0 has no other control characters
			if ((unsigned char)c >= 0x20 || c == '\t' || c == '\n' || c == '\r')
				r += c;
		}
	}
	return r;
}

// ---------------------------------------------------------------- model

Box Line::BoundingBox() const
{
	Box b;
	for (const Glyph &g : glyphs) {
		if (!g.box.Valid())
			continue;
		if (!b.Valid()) {
			b = g.box;
			continue;
		}
		b.left = std::min(b.left, g.box.left);
		b.top = std::min(b.top, g.box.top);
		b.right = std::max(b.right, g.box.right);
		b.bottom = std::max(b.bottom, g.box.bottom);
	}
	return b;
}

bool Paragraph::Empty() const
{
	for (const Line &l : lines)
		for (const Glyph &g : l.glyphs)
			if (!g.text.empty() && g.text != " ")
				return false;
	return true;
}

bool Table::Ruled() const
{
	for (const Cell &c : cells)
		for (bool b : c.border)
			if (b)
				return true;
	return false;
}

// UTF-8 to code points (bad bytes become U+FFFD).
std::vector<uint32_t> CodePoints(const std::string &s)
{
	std::vector<uint32_t> out;
	for (size_t i = 0; i < s.size();) {
		uint8_t c = s[i];
		int n = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
		if (n < 0) {
			out.push_back(0xFFFD);
			i++;
			continue;
		}
		uint32_t cp = n == 0 ? c : c & (0x3F >> n);
		bool ok = true;
		for (int k = 1; k <= n; k++) {
			if (i + k >= s.size() || (s[i + k] & 0xC0) != 0x80) {
				ok = false;
				break;
			}
			cp = cp << 6 | (s[i + k] & 0x3F);
		}
		out.push_back(ok ? cp : 0xFFFD);
		i += ok ? n + 1 : 1;
	}
	return out;
}

std::string LineText(const Line &line)
{
	std::string s;
	for (const Glyph &g : line.glyphs)
		s += g.text;
	return s;
}

// -------------------------------------------------------------------- zip

void ZipWriter::Add(const std::string &name, const Bytes &data, bool compress)
{
	Add(name, std::string(data.begin(), data.end()), compress);
}

void ZipWriter::Add(const std::string &name, const std::string &data, bool compress)
{
	Entry e;
	e.name = name;
	e.crc = Crc32((const uint8_t *)data.data(), data.size());
	e.usize = (uint32_t)data.size();
	e.offset = (uint32_t)out_.size();
	std::string body;
	e.method = 0;
	if (compress && !data.empty()) {
		// raw deflate, as zip wants it
		z_stream z;
		memset(&z, 0, sizeof z);
		if (deflateInit2(&z, 6, Z_DEFLATED, -15, 8, Z_DEFAULT_STRATEGY) == Z_OK) {
			Bytes buf(deflateBound(&z, (uLong)data.size()));
			z.next_in = (Bytef *)data.data();
			z.avail_in = (uInt)data.size();
			z.next_out = buf.data();
			z.avail_out = (uInt)buf.size();
			if (deflate(&z, Z_FINISH) == Z_STREAM_END && z.total_out < data.size()) {
				body.assign((const char *)buf.data(), z.total_out);
				e.method = 8;
			}
			deflateEnd(&z);
		}
	}
	if (e.method == 0)
		body = data;
	e.csize = (uint32_t)body.size();
	uint8_t h[30] = {0};
	Put32LE(h, 0x04034b50);
	Put16LE(h + 4, 20);
	Put16LE(h + 6, 0x0800);		// names are UTF-8
	Put16LE(h + 8, e.method);
	Put16LE(h + 10, 0);			// time
	Put16LE(h + 12, (2020 - 1980) << 9 | 1 << 5 | 1);
	Put32LE(h + 14, e.crc);
	Put32LE(h + 18, e.csize);
	Put32LE(h + 22, e.usize);
	Put16LE(h + 26, (uint32_t)name.size());
	out_.append((const char *)h, 30);
	out_ += name;
	out_ += body;
	entries_.push_back(e);
}

std::string ZipWriter::Finish()
{
	uint32_t cdStart = (uint32_t)out_.size();
	for (const Entry &e : entries_) {
		uint8_t h[46] = {0};
		Put32LE(h, 0x02014b50);
		Put16LE(h + 4, 20);
		Put16LE(h + 6, 20);
		Put16LE(h + 8, 0x0800);
		Put16LE(h + 10, e.method);
		Put16LE(h + 14, (2020 - 1980) << 9 | 1 << 5 | 1);
		Put32LE(h + 16, e.crc);
		Put32LE(h + 20, e.csize);
		Put32LE(h + 24, e.usize);
		Put16LE(h + 28, (uint32_t)e.name.size());
		Put32LE(h + 42, e.offset);
		out_.append((const char *)h, 46);
		out_ += e.name;
	}
	uint8_t end[22] = {0};
	Put32LE(end, 0x06054b50);
	Put16LE(end + 8, (uint32_t)entries_.size());
	Put16LE(end + 10, (uint32_t)entries_.size());
	Put32LE(end + 12, (uint32_t)out_.size() - cdStart);
	Put32LE(end + 16, cdStart);
	out_.append((const char *)end, 22);
	std::string r;
	r.swap(out_);
	entries_.clear();
	return r;
}

} // namespace rdoc
