// Image readers: BMP, PNM, PNG, JPEG, TIFF; JPEG 2000 for PDF; format
// detection. JBIG2 is in jbig2.cpp, PDF in pdf_read.cpp.
#include "rdoc_own.h"

#include <algorithm>
#include <csetjmp>
#include <cmath>

#ifdef RDOC_HAVE_PNG
#include <png.h>
#endif
#ifdef RDOC_HAVE_JPEG
#include <jpeglib.h>
#endif
#ifdef RDOC_HAVE_TIFF
#include <tiffio.h>
#endif
#ifdef RDOC_HAVE_OPENJPEG
#include <openjpeg.h>
#endif

namespace rdoc {

ImageFile::~ImageFile() = default;

namespace {

// A file holding one image, decoded when asked for.
class SingleImage : public ImageFile
{
public:
	SingleImage(const char *format, Image &&img) : format_(format), img_(std::move(img)) {}
	size_t PageCount() const override { return 1; }
	bool ReadPage(size_t index, Image &image, std::string &err) override
	{
		if (index != 0) {
			err = "No such page";
			return false;
		}
		image = img_;
		return true;
	}
	const char *Format() const override { return format_; }
private:
	const char *format_;
	Image img_;
};

// -------------------------------------------------------------------- BMP

bool DecodeBmp(const Bytes &f, Image &img, std::string &err)
{
	if (f.size() < 26 || f[0] != 'B' || f[1] != 'M') {
		err = "not a BMP file";
		return false;
	}
	uint32_t fileSize = Get32LE(&f[2]);
	uint32_t offBits = Get32LE(&f[10]);
	uint32_t hsize = Get32LE(&f[14]);
	if (hsize < 12 || 14 + hsize > f.size()) {
		err = "damaged BMP header";
		return false;
	}
	const uint8_t *h = &f[14];
	int32_t w, hgt;
	int bits, compression = 0, used = 0;
	if (hsize == 12) {
		w = Get16LE(h + 4);
		hgt = (int16_t)Get16LE(h + 6);
		bits = Get16LE(h + 10);
	} else {
		w = (int32_t)Get32LE(h + 4);
		hgt = (int32_t)Get32LE(h + 8);
		bits = Get16LE(h + 14);
		compression = (int)Get32LE(h + 16);
		used = (int)Get32LE(h + 32);
	}
	int dpiX = 0, dpiY = 0;
	if (hsize >= 40) {
		dpiX = (int)(Get32LE(h + 24) / 39.3700787 + 0.5);
		dpiY = (int)(Get32LE(h + 28) / 39.3700787 + 0.5);
	}
	bool topDown = hgt < 0;
	int height = std::abs(hgt);
	if (!CheckSize(w, height, "BMP", err))
		return false;

	// The common case is passed on as it is, as before: a V3 header with no
	// compression and the bits right after the palette.
	if (hsize == 40 && compression == 0 && (bits == 1 || bits == 4 || bits == 8 || bits == 24)) {
		size_t end = fileSize && fileSize <= f.size() ? fileSize : f.size();
		size_t stride = ((size_t)w * bits + 31) / 32 * 4;
		size_t colours = bits <= 8 ? (used ? used : 1 << bits) : 0;
		size_t need = 40 + 4 * colours + stride * height;
		if (14 + need <= end && offBits == 14 + 40 + 4 * colours) {
			img.dib.assign(f.begin() + 14, f.begin() + end);
			if (topDown) {	// PUMA wants bottom-up
				Image flipped = img;
				uint8_t *p = flipped.dib.data();
				Put32LE(p + 8, height);
				for (int y = 0; y < height; y++)
					memcpy(flipped.Row(y), img.Row(y), stride);
				img = std::move(flipped);
			}
			return true;
		}
	}

	// Everything else is decoded into a plain DIB.
	int palEntrySize = hsize == 12 ? 3 : 4;
	int colours = bits <= 8 ? (used ? used : 1 << bits) : 0;
	const uint8_t *pal = h + hsize;
	if (14 + hsize + (size_t)colours * palEntrySize > f.size() || offBits >= f.size()) {
		err = "damaged BMP";
		return false;
	}
	uint32_t masks[3] = {0, 0, 0};
	if (compression == 3 || compression == 6) {	// BI_BITFIELDS
		const uint8_t *m = hsize >= 52 ? h + 40 : h + hsize;
		for (int i = 0; i < 3; i++)
			masks[i] = Get32LE(m + 4 * i);
	} else if (bits == 16) {
		masks[0] = 0x7C00; masks[1] = 0x03E0; masks[2] = 0x001F;
	} else if (bits == 32) {
		masks[0] = 0xFF0000; masks[1] = 0xFF00; masks[2] = 0xFF;
	}
	const uint8_t *src = &f[offBits];
	size_t avail = f.size() - offBits;

	// indexes for palette images (RLE expanded)
	std::vector<uint8_t> idx;
	if (bits <= 8) {
		idx.assign((size_t)w * height, 0);
		if (compression == 1 || compression == 2) {
			size_t i = 0;
			int x = 0, y = 0;
			auto put = [&](int v) {
				if (x < w && y < height)
					idx[(size_t)y * w + x] = (uint8_t)v;
				x++;
			};
			while (i + 1 < avail && y < height) {
				int n = src[i], v = src[i + 1];
				i += 2;
				if (n) {
					for (int k = 0; k < n; k++)
						put(compression == 1 ? v : (k & 1 ? v & 15 : v >> 4));
				} else if (v == 0) {
					x = 0; y++;
				} else if (v == 1) {
					break;
				} else if (v == 2) {
					if (i + 1 >= avail) break;
					x += src[i]; y += src[i + 1]; i += 2;
				} else {
					size_t bytes = compression == 1 ? v : (v + 1) / 2;
					for (int k = 0; k < v && i + (compression == 1 ? k : k / 2) < avail; k++)
						put(compression == 1 ? src[i + k] : (k & 1 ? src[i + k / 2] & 15 : src[i + k / 2] >> 4));
					i += (bytes + 1) & ~(size_t)1;
				}
			}
			// rows came in file order (bottom first), as in the plain case
		} else {
			size_t stride = ((size_t)w * bits + 31) / 32 * 4;
			if (stride * height > avail) {
				err = "BMP is cut short";
				return false;
			}
			for (int r = 0; r < height; r++) {
				const uint8_t *s = src + stride * r;
				for (int x = 0; x < w; x++)
					idx[(size_t)r * w + x] = bits == 8 ? s[x] : bits == 4 ? (x & 1 ? s[x >> 1] & 15 : s[x >> 1] >> 4)
						: bits == 2 ? s[x >> 2] >> (6 - 2 * (x & 3)) & 3 : s[x >> 3] >> (7 - (x & 7)) & 1;
			}
		}
		// idx rows: file order (bottom-up unless topDown)
		int outBits = bits == 1 ? 1 : 8;
		img = Image::Make(w, height, outBits, dpiX, dpiY);
		uint8_t *opal = const_cast<uint8_t *>(img.Palette());
		memset(opal, 0, 4 << outBits);
		for (int i = 0; i < colours && i < (1 << outBits); i++) {
			opal[4 * i] = pal[palEntrySize * i];
			opal[4 * i + 1] = pal[palEntrySize * i + 1];
			opal[4 * i + 2] = pal[palEntrySize * i + 2];
		}
		for (int r = 0; r < height; r++) {
			int y = topDown ? r : height - 1 - r;
			uint8_t *d = img.Row(y);
			const uint8_t *s = &idx[(size_t)r * w];
			for (int x = 0; x < w; x++) {
				if (outBits == 1)
					d[x >> 3] |= (uint8_t)((s[x] & 1) << (7 - (x & 7)));
				else
					d[x] = s[x];
			}
		}
		return true;
	}

	if (bits != 16 && bits != 24 && bits != 32) {
		err = "unsupported BMP depth " + std::to_string(bits);
		return false;
	}
	size_t stride = ((size_t)w * bits + 31) / 32 * 4;
	if (stride * height > avail) {
		err = "BMP is cut short";
		return false;
	}
	img = Image::Make(w, height, 24, dpiX, dpiY);
	auto channel = [](uint32_t v, uint32_t mask) -> int {
		if (!mask)
			return 0;
		int shift = 0;
		while (!(mask >> shift & 1))
			shift++;
		uint32_t m = mask >> shift;
		return (int)(((v >> shift) & m) * 255 / m);
	};
	for (int r = 0; r < height; r++) {
		const uint8_t *s = src + stride * r;
		uint8_t *d = img.Row(topDown ? r : height - 1 - r);
		for (int x = 0; x < w; x++) {
			if (bits == 24) {
				memcpy(d + 3 * x, s + 3 * x, 3);
				continue;
			}
			uint32_t v = bits == 16 ? Get16LE(s + 2 * x) : Get32LE(s + 4 * x);
			d[3 * x] = (uint8_t)channel(v, masks[2]);
			d[3 * x + 1] = (uint8_t)channel(v, masks[1]);
			d[3 * x + 2] = (uint8_t)channel(v, masks[0]);
		}
	}
	return true;
}

// -------------------------------------------------------------------- PNM

class PnmFile : public ImageFile
{
public:
	explicit PnmFile(Bytes &&data) : data_(std::move(data))
	{
		size_t pos = 0;
		Header hd;
		while (pos < data_.size() && ParseHeader(pos, hd)) {
			starts_.push_back(pos);
			pos = hd.end;
			while (pos < data_.size() && isspace(data_[pos]))
				pos++;
			if (!(pos + 1 < data_.size() && data_[pos] == 'P'))
				break;
		}
	}
	bool Valid() const { return !starts_.empty(); }
	size_t PageCount() const override { return starts_.size(); }
	const char *Format() const override { return "pnm"; }
	bool ReadPage(size_t index, Image &image, std::string &err) override;

private:
	struct Header
	{
		int kind = 0, w = 0, h = 0, maxval = 1;
		size_t data = 0, end = 0;	// raster start and end
	};
	bool Token(size_t &pos, long &v) const
	{
		for (;;) {
			while (pos < data_.size() && isspace(data_[pos]))
				pos++;
			if (pos < data_.size() && data_[pos] == '#') {
				while (pos < data_.size() && data_[pos] != '\n')
					pos++;
				continue;
			}
			break;
		}
		if (pos >= data_.size() || !isdigit(data_[pos]))
			return false;
		v = 0;
		while (pos < data_.size() && isdigit(data_[pos]) && v < 1000000)
			v = v * 10 + (data_[pos++] - '0');
		return true;
	}
	bool ParseHeader(size_t pos, Header &hd) const
	{
		if (pos + 2 > data_.size() || data_[pos] != 'P' || data_[pos + 1] < '1' || data_[pos + 1] > '6')
			return false;
		hd.kind = data_[pos + 1] - '0';
		pos += 2;
		long w, h, m = 1;
		if (!Token(pos, w) || !Token(pos, h))
			return false;
		if (hd.kind != 1 && hd.kind != 4 && !Token(pos, m))
			return false;
		if (w <= 0 || h <= 0 || w > 1000000 || h > 1000000 || m <= 0 || m > 65535)	// ReadPage checks the size
			return false;
		hd.w = (int)w; hd.h = (int)h; hd.maxval = (int)m;
		if (hd.kind >= 4) {
			pos++;	// one white space
			hd.data = pos;
			int ch = hd.kind == 6 ? 3 : 1;
			size_t size = hd.kind == 4 ? (size_t)(w + 7) / 8 * h : (size_t)w * h * ch * (m > 255 ? 2 : 1);
			hd.end = std::min(data_.size(), pos + size);
		} else {
			hd.data = pos;
			// plain formats: to the end, or to the next magic
			size_t e = pos;
			while (e < data_.size() && data_[e] != 'P')
				e++;
			hd.end = e;
		}
		return true;
	}
	Bytes data_;
	std::vector<size_t> starts_;
};

bool PnmFile::ReadPage(size_t index, Image &image, std::string &err)
{
	Header hd;
	if (index >= starts_.size() || !ParseHeader(starts_[index], hd)) {
		err = "No such page";
		return false;
	}
	int w = hd.w, h = hd.h, ch = hd.kind == 3 || hd.kind == 6 ? 3 : 1;
	if (!CheckSize(w, h, "PNM", err))
		return false;
	size_t pos = hd.data;
	if (hd.kind == 4) {
		size_t stride = (w + 7) / 8;
		if (hd.data + stride * h > data_.size()) {
			err = "PNM is cut short";
			return false;
		}
		image = ImageFromBits(w, h, &data_[hd.data], stride, false, 0, 0);	// 1 is black
		return true;
	}
	std::vector<uint8_t> px((size_t)w * h * ch);
	if (hd.kind == 1) {
		Bytes bits((size_t)(w + 7) / 8 * h, 0);
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				while (pos < hd.end && data_[pos] != '0' && data_[pos] != '1')
					pos++;
				if (pos < hd.end && data_[pos++] == '1')
					bits[(size_t)y * ((w + 7) / 8) + x / 8] |= (uint8_t)(0x80 >> (x & 7));
			}
		image = ImageFromBits(w, h, bits.data(), (w + 7) / 8, false, 0, 0);
		return true;
	}
	bool wide = hd.maxval > 255;
	for (size_t i = 0; i < px.size(); i++) {
		long v = 0;
		if (hd.kind <= 3) {
			if (!Token(pos, v)) {
				err = "PNM is cut short";
				return false;
			}
		} else {
			size_t at = hd.data + i * (wide ? 2 : 1);
			if (at + (wide ? 1 : 0) >= data_.size()) {
				err = "PNM is cut short";
				return false;
			}
			v = wide ? data_[at] << 8 | data_[at + 1] : data_[at];
		}
		px[i] = (uint8_t)(std::min<long>(v, hd.maxval) * 255 / hd.maxval);
	}
	image = ch == 1 ? ImageFromGrey(w, h, px.data(), w, 0, 0) : ImageFromRGB(w, h, px.data(), (size_t)w * 3, 0, 0);
	return true;
}

// -------------------------------------------------------------------- PNG

#ifdef RDOC_HAVE_PNG
struct PngSource
{
	const Bytes *data;
	size_t pos;
};

void PngRead(png_structp png, png_bytep out, png_size_t n)
{
	PngSource *s = (PngSource *)png_get_io_ptr(png);
	if (s->pos + n > s->data->size())
		png_error(png, "PNG is cut short");
	memcpy(out, s->data->data() + s->pos, n);
	s->pos += n;
}

void PngError(png_structp png, png_const_charp msg)
{
	*(std::string *)png_get_error_ptr(png) = msg;
	longjmp(png_jmpbuf(png), 1);
}

void PngWarning(png_structp, png_const_charp) {}

bool DecodePng(const Bytes &data, Image &img, std::string &err)
{
	png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, &err, PngError, PngWarning);
	if (!png)
		return false;
	png_infop info = png_create_info_struct(png);
	PngSource src{&data, 0};
	std::vector<uint8_t> px;
	std::vector<png_bytep> rows;
	if (setjmp(png_jmpbuf(png))) {
		png_destroy_read_struct(&png, &info, nullptr);
		if (err.empty())
			err = "damaged PNG";
		return false;
	}
	png_set_read_fn(png, &src, PngRead);
	png_read_info(png, info);
	png_uint_32 w, h;
	int depth, type, interlace;
	png_get_IHDR(png, info, &w, &h, &depth, &type, &interlace, nullptr, nullptr);
	if (!CheckSize(w, h, "PNG", err)) {
		png_destroy_read_struct(&png, &info, nullptr);
		return false;
	}
	int dpiX = 0, dpiY = 0;
	png_uint_32 rx, ry;
	int unit;
	if (png_get_pHYs(png, info, &rx, &ry, &unit) && unit == PNG_RESOLUTION_METER) {
		dpiX = (int)(rx / 39.3700787 + 0.5);
		dpiY = (int)(ry / 39.3700787 + 0.5);
	}
	bool bilevel = type == PNG_COLOR_TYPE_GRAY && depth == 1 && !png_get_valid(png, info, PNG_INFO_tRNS);
	if (!bilevel) {
		png_set_expand(png);
		png_set_strip_16(png);
	}
	png_set_interlace_handling(png);
	png_read_update_info(png, info);
	size_t rowBytes = png_get_rowbytes(png, info);
	int channels = png_get_channels(png, info);
	px.resize(rowBytes * h);
	rows.resize(h);
	for (png_uint_32 y = 0; y < h; y++)
		rows[y] = &px[y * rowBytes];
	png_read_image(png, rows.data());
	png_read_end(png, nullptr);
	png_destroy_read_struct(&png, &info, nullptr);

	if (bilevel) {
		img = ImageFromBits((int)w, (int)h, px.data(), rowBytes, true, dpiX, dpiY);
		return true;
	}
	// alpha over white
	bool grey = channels <= 2;
	int outCh = grey ? 1 : 3;
	std::vector<uint8_t> out((size_t)w * h * outCh);
	for (png_uint_32 y = 0; y < h; y++)
		for (png_uint_32 x = 0; x < w; x++) {
			const uint8_t *s = &px[y * rowBytes + x * channels];
			int a = channels == 2 ? s[1] : channels == 4 ? s[3] : 255;
			for (int c = 0; c < outCh; c++)
				out[((size_t)y * w + x) * outCh + c] = (uint8_t)((s[c] * a + 255 * (255 - a)) / 255);
		}
	img = grey ? ImageFromGrey((int)w, (int)h, out.data(), w, dpiX, dpiY)
		: ImageFromRGB((int)w, (int)h, out.data(), (size_t)w * 3, dpiX, dpiY);
	return true;
}
#endif

} // namespace

// ------------------------------------------------------------------- JPEG

#ifdef RDOC_HAVE_JPEG
namespace {
struct JpegError
{
	jpeg_error_mgr mgr;
	jmp_buf jump;
	std::string *msg;
};

void JpegErrorExit(j_common_ptr cinfo)
{
	JpegError *e = (JpegError *)cinfo->err;
	char buf[JMSG_LENGTH_MAX];
	(*cinfo->err->format_message)(cinfo, buf);
	*e->msg = buf;
	longjmp(e->jump, 1);
}

void JpegSilent(j_common_ptr, int) {}
} // namespace

bool DecodeJpeg(const uint8_t *data, size_t size, Image &img, std::string &err, bool invertCmyk)
{
	jpeg_decompress_struct cinfo;
	JpegError jerr;
	cinfo.err = jpeg_std_error(&jerr.mgr);
	jerr.mgr.error_exit = JpegErrorExit;
	jerr.mgr.emit_message = JpegSilent;
	jerr.msg = &err;
	std::vector<uint8_t> px;
	if (setjmp(jerr.jump)) {
		jpeg_destroy_decompress(&cinfo);
		return false;
	}
	jpeg_create_decompress(&cinfo);
	jpeg_mem_src(&cinfo, const_cast<unsigned char *>(data), (unsigned long)size);
	jpeg_read_header(&cinfo, TRUE);
	bool cmyk = cinfo.jpeg_color_space == JCS_CMYK || cinfo.jpeg_color_space == JCS_YCCK;
	if (cmyk)
		cinfo.out_color_space = JCS_CMYK;
	else if (cinfo.num_components == 1)
		cinfo.out_color_space = JCS_GRAYSCALE;
	else
		cinfo.out_color_space = JCS_RGB;
	jpeg_start_decompress(&cinfo);
	int w = cinfo.output_width, h = cinfo.output_height, ch = cinfo.output_components;
	if (!CheckSize(w, h, "JPEG", err)) {
		jpeg_destroy_decompress(&cinfo);
		return false;
	}
	px.resize((size_t)w * h * ch);
	while (cinfo.output_scanline < cinfo.output_height) {
		JSAMPROW row = &px[(size_t)cinfo.output_scanline * w * ch];
		jpeg_read_scanlines(&cinfo, &row, 1);
	}
	int dpiX = 0, dpiY = 0;
	if (cinfo.density_unit == 1) {
		dpiX = cinfo.X_density;
		dpiY = cinfo.Y_density;
	} else if (cinfo.density_unit == 2) {
		dpiX = (int)(cinfo.X_density * 2.54 + 0.5);
		dpiY = (int)(cinfo.Y_density * 2.54 + 0.5);
	}
	bool adobe = cinfo.saw_Adobe_marker;
	jpeg_finish_decompress(&cinfo);
	jpeg_destroy_decompress(&cinfo);
	if (ch == 1) {
		img = ImageFromGrey(w, h, px.data(), w, dpiX, dpiY);
	} else if (ch == 3) {
		img = ImageFromRGB(w, h, px.data(), (size_t)w * 3, dpiX, dpiY);
	} else {
		std::vector<uint8_t> rgb((size_t)w * h * 3);
		bool inv = adobe && invertCmyk;
		for (size_t i = 0; i < (size_t)w * h; i++) {
			int c = px[4 * i], m = px[4 * i + 1], y = px[4 * i + 2], k = px[4 * i + 3];
			if (!inv) { c = 255 - c; m = 255 - m; y = 255 - y; k = 255 - k; }
			rgb[3 * i] = (uint8_t)(c * k / 255);
			rgb[3 * i + 1] = (uint8_t)(m * k / 255);
			rgb[3 * i + 2] = (uint8_t)(y * k / 255);
		}
		img = ImageFromRGB(w, h, rgb.data(), (size_t)w * 3, dpiX, dpiY);
		return true;
	}
	img.jpeg.assign(data, data + size);
	return true;
}

Bytes EncodeJpeg(const Image &img, int quality)
{
	jpeg_compress_struct cinfo;
	JpegError jerr;
	std::string msg;
	cinfo.err = jpeg_std_error(&jerr.mgr);
	jerr.mgr.error_exit = JpegErrorExit;
	jerr.msg = &msg;
	unsigned char *buf = nullptr;
	unsigned long size = 0;
	if (setjmp(jerr.jump)) {
		jpeg_destroy_compress(&cinfo);
		free(buf);
		return Bytes();
	}
	jpeg_create_compress(&cinfo);
	jpeg_mem_dest(&cinfo, &buf, &size);
	bool grey = IsGrey(img);
	int w = img.Width(), h = img.Height();
	cinfo.image_width = w;
	cinfo.image_height = h;
	cinfo.input_components = grey ? 1 : 3;
	cinfo.in_color_space = grey ? JCS_GRAYSCALE : JCS_RGB;
	jpeg_set_defaults(&cinfo);
	jpeg_set_quality(&cinfo, quality, TRUE);
	cinfo.density_unit = 1;
	cinfo.X_density = (UINT16)std::max(1, img.DpiX());
	cinfo.Y_density = (UINT16)std::max(1, img.DpiY());
	jpeg_start_compress(&cinfo, TRUE);
	std::vector<uint8_t> row((size_t)w * 3);
	const uint8_t *pal = img.Palette();
	for (int y = 0; y < h; y++) {
		const uint8_t *r = img.Row(y);
		for (int x = 0; x < w; x++) {
			if (grey) {
				row[x] = (uint8_t)PixelGrey(img, r, x);
			} else if (img.Bits() == 24) {
				row[3 * x] = r[3 * x + 2];
				row[3 * x + 1] = r[3 * x + 1];
				row[3 * x + 2] = r[3 * x];
			} else {
				int i = img.Bits() == 8 ? r[x] : img.Bits() == 4 ? (x & 1 ? r[x >> 1] & 15 : r[x >> 1] >> 4)
					: r[x >> 3] >> (7 - (x & 7)) & 1;
				row[3 * x] = pal[4 * i + 2];
				row[3 * x + 1] = pal[4 * i + 1];
				row[3 * x + 2] = pal[4 * i];
			}
		}
		JSAMPROW p = row.data();
		jpeg_write_scanlines(&cinfo, &p, 1);
	}
	jpeg_finish_compress(&cinfo);
	jpeg_destroy_compress(&cinfo);
	Bytes out(buf, buf + size);
	free(buf);
	return out;
}
#else
bool DecodeJpeg(const uint8_t *, size_t, Image &, std::string &err, bool)
{
	err = "JPEG support is not compiled in (libjpeg was not found)";
	return false;
}
Bytes EncodeJpeg(const Image &, int) { return Bytes(); }
#endif

// ------------------------------------------------------------------- TIFF

#ifdef RDOC_HAVE_TIFF
namespace {

struct TiffMem
{
	const Bytes *data;
	toff_t pos;
};

tsize_t TiffRead(thandle_t h, tdata_t buf, tsize_t n)
{
	TiffMem *m = (TiffMem *)h;
	if (m->pos >= m->data->size())
		return 0;
	tsize_t k = (tsize_t)std::min<toff_t>(n, m->data->size() - m->pos);
	memcpy(buf, m->data->data() + m->pos, k);
	m->pos += k;
	return k;
}
tsize_t TiffWrite(thandle_t, tdata_t, tsize_t) { return 0; }
toff_t TiffSeek(thandle_t h, toff_t off, int whence)
{
	TiffMem *m = (TiffMem *)h;
	toff_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? m->pos : m->data->size();
	m->pos = base + off;
	return m->pos;
}
int TiffClose(thandle_t) { return 0; }
toff_t TiffSize(thandle_t h) { return ((TiffMem *)h)->data->size(); }
int TiffMap(thandle_t h, tdata_t *base, toff_t *size)
{
	TiffMem *m = (TiffMem *)h;
	*base = (tdata_t)m->data->data();
	*size = m->data->size();
	return 1;
}
void TiffUnmap(thandle_t, tdata_t, toff_t) {}

thread_local std::string *tiffErr = nullptr;
void TiffErrorHandler(const char *module, const char *fmt, va_list ap)
{
	char buf[512];
	vsnprintf(buf, sizeof buf, fmt, ap);
	if (tiffErr)
		*tiffErr = std::string(module ? module : "TIFF") + ": " + buf;
}

struct TiffHandlers
{
	TIFFErrorHandler e, w;
	TiffHandlers(std::string &err)
	{
		tiffErr = &err;
		e = TIFFSetErrorHandler(TiffErrorHandler);
		w = TIFFSetWarningHandler(nullptr);
	}
	~TiffHandlers()
	{
		TIFFSetErrorHandler(e);
		TIFFSetWarningHandler(w);
		tiffErr = nullptr;
	}
};

class TiffFile : public ImageFile
{
public:
	explicit TiffFile(Bytes &&data) : data_(std::move(data)), mem_{&data_, 0} {}
	~TiffFile() override
	{
		if (tif_)
			TIFFClose(tif_);
	}
	bool Open(std::string &err)
	{
		TiffHandlers hd(err);
		tif_ = TIFFClientOpen("image", "rm", (thandle_t)&mem_, TiffRead, TiffWrite, TiffSeek,
			TiffClose, TiffSize, TiffMap, TiffUnmap);
		if (!tif_)
			return false;
		count_ = TIFFNumberOfDirectories(tif_);
		return count_ > 0;
	}
	size_t PageCount() const override { return count_; }
	const char *Format() const override { return "tiff"; }
	bool ReadPage(size_t index, Image &image, std::string &err) override;
private:
	Bytes data_;
	TiffMem mem_;
	TIFF *tif_ = nullptr;
	size_t count_ = 0;
};

bool TiffFile::ReadPage(size_t index, Image &image, std::string &err)
{
	TiffHandlers hd(err);
	if (index >= count_ || !TIFFSetDirectory(tif_, (tdir_t)index)) {
		if (err.empty())
			err = "No such page";
		return false;
	}
	uint32_t w = 0, h = 0;
	uint16_t bps = 1, spp = 1, photo = PHOTOMETRIC_MINISWHITE, unit = RESUNIT_INCH, orient = ORIENTATION_TOPLEFT;
	float xres = 0, yres = 0;
	TIFFGetField(tif_, TIFFTAG_IMAGEWIDTH, &w);
	TIFFGetField(tif_, TIFFTAG_IMAGELENGTH, &h);
	TIFFGetFieldDefaulted(tif_, TIFFTAG_BITSPERSAMPLE, &bps);
	TIFFGetFieldDefaulted(tif_, TIFFTAG_SAMPLESPERPIXEL, &spp);
	TIFFGetField(tif_, TIFFTAG_PHOTOMETRIC, &photo);
	TIFFGetFieldDefaulted(tif_, TIFFTAG_RESOLUTIONUNIT, &unit);
	TIFFGetField(tif_, TIFFTAG_XRESOLUTION, &xres);
	TIFFGetField(tif_, TIFFTAG_YRESOLUTION, &yres);
	TIFFGetFieldDefaulted(tif_, TIFFTAG_ORIENTATION, &orient);
	if (!CheckSize(w, h, "TIFF", err)) {
		return false;
	}
	double k = unit == RESUNIT_CENTIMETER ? 2.54 : unit == RESUNIT_NONE ? 0 : 1;
	int dpiX = (int)(xres * k + 0.5), dpiY = (int)(yres * k + 0.5);
	if (dpiY == 0)
		dpiY = dpiX;

	bool plain = !TIFFIsTiled(tif_) && spp == 1 && (bps == 1 || bps == 8) &&
		(photo == PHOTOMETRIC_MINISWHITE || photo == PHOTOMETRIC_MINISBLACK);
	if (plain) {
		tsize_t line = TIFFScanlineSize(tif_);
		std::vector<uint8_t> px((size_t)line * h);
		for (uint32_t y = 0; y < h; y++)
			if (TIFFReadScanline(tif_, &px[(size_t)y * line], y) < 0) {
				if (err.empty())
					err = "damaged TIFF data";
				return false;
			}
		if (bps == 1) {
			image = ImageFromBits((int)w, (int)h, px.data(), line, photo == PHOTOMETRIC_MINISBLACK, dpiX, dpiY);
		} else {
			if (photo == PHOTOMETRIC_MINISWHITE)
				for (uint8_t &v : px)
					v = (uint8_t)(255 - v);
			image = ImageFromGrey((int)w, (int)h, px.data(), line, dpiX, dpiY);
		}
		switch (orient) {
		case ORIENTATION_BOTRIGHT: image = Rotate(image, 180); break;
		case ORIENTATION_RIGHTTOP: image = Rotate(image, 90); break;
		case ORIENTATION_LEFTBOT: image = Rotate(image, 270); break;
		default: break;
		}
		return true;
	}
	std::vector<uint32_t> rgba((size_t)w * h);
	if (!TIFFReadRGBAImageOriented(tif_, w, h, rgba.data(), ORIENTATION_TOPLEFT, 0)) {
		if (err.empty())
			err = "TIFF in a form that cannot be read";
		return false;
	}
	bool grey = true;
	std::vector<uint8_t> rgb((size_t)w * h * 3);
	for (size_t i = 0; i < rgba.size(); i++) {
		uint32_t p = rgba[i];
		int a = TIFFGetA(p);
		int r = (TIFFGetR(p) * a + 255 * (255 - a)) / 255;
		int g = (TIFFGetG(p) * a + 255 * (255 - a)) / 255;
		int b = (TIFFGetB(p) * a + 255 * (255 - a)) / 255;
		rgb[3 * i] = (uint8_t)r;
		rgb[3 * i + 1] = (uint8_t)g;
		rgb[3 * i + 2] = (uint8_t)b;
		grey = grey && r == g && g == b;
	}
	if (grey) {
		std::vector<uint8_t> g((size_t)w * h);
		for (size_t i = 0; i < g.size(); i++)
			g[i] = rgb[3 * i];
		image = ImageFromGrey((int)w, (int)h, g.data(), w, dpiX, dpiY);
	} else {
		image = ImageFromRGB((int)w, (int)h, rgb.data(), (size_t)w * 3, dpiX, dpiY);
	}
	return true;
}

} // namespace

bool DecodeCcitt(const uint8_t *data, size_t size, int w, int h, int k, bool blackIs1,
	bool byteAlign, bool endOfLine, Bytes &samples, std::string &err)
{
	// A one-strip TIFF around the data, read with libtiff's fax decoder.
	Bytes t;
	auto u16 = [&t](uint32_t v) { t.push_back((uint8_t)v); t.push_back((uint8_t)(v >> 8)); };
	auto u32 = [&t](uint32_t v) { for (int i = 0; i < 4; i++) t.push_back((uint8_t)(v >> 8 * i)); };
	const int entries = 9;
	t.push_back('I'); t.push_back('I'); u16(42); u32(8);
	u16(entries);
	uint32_t dataOff = 8 + 2 + entries * 12 + 4;
	auto entry = [&](uint16_t tag, uint16_t type, uint32_t value) { u16(tag); u16(type); u32(1); u32(value); };
	entry(256, 4, w);				// ImageWidth
	entry(257, 4, h);				// ImageLength
	entry(258, 3, 1);				// BitsPerSample
	entry(259, 3, k < 0 ? 4 : 3);	// Compression: G4 or G3
	entry(262, 3, 0);				// Photometric: min is white, so 1 is black
	entry(273, 4, dataOff);			// StripOffsets
	entry(278, 4, h);				// RowsPerStrip
	entry(279, 4, (uint32_t)size);	// StripByteCounts
	entry(k < 0 ? 293 : 292, 4, k > 0 ? 1 : 0);	// T6Options / T4Options (2-D)
	u32(0);
	t.insert(t.end(), data, data + size);

	TiffHandlers hd(err);
	TiffMem mem{&t, 0};
	TIFF *tif = TIFFClientOpen("ccitt", "rm", (thandle_t)&mem, TiffRead, TiffWrite, TiffSeek,
		TiffClose, TiffSize, TiffMap, TiffUnmap);
	if (!tif)
		return false;
	int mode = FAXMODE_CLASSIC;
	if (byteAlign)
		mode |= FAXMODE_BYTEALIGN;
	if (!endOfLine && k >= 0)
		mode |= FAXMODE_NOEOL;
	TIFFSetField(tif, TIFFTAG_FAXMODE, mode);
	size_t stride = (w + 7) / 8;
	samples.assign(stride * h, 0);
	bool ok = true;
	for (int y = 0; y < h && ok; y++)
		ok = TIFFReadScanline(tif, &samples[stride * y], y) >= 0;
	TIFFClose(tif);
	if (!ok) {
		// what came before the damage is kept: scans are often cut short
		if (err.empty())
			err = "damaged CCITT data";
	}
	if (!blackIs1)
		for (uint8_t &v : samples)
			v = (uint8_t)~v;
	return true;
}
#else
bool DecodeCcitt(const uint8_t *data, size_t size, int w, int h, int k, bool blackIs1,
	bool byteAlign, bool, Bytes &samples, std::string &err)
{
	// G4 without byte alignment is MMR, which the JBIG2 decoder has
	if (k >= 0 || byteAlign) {
		err = "CCITT G3 fax images need libtiff, which was not found";
		return false;
	}
	size_t used;
	if (!DecodeMmr(data, size, w, h, samples, used, err))
		return false;
	if (!blackIs1)
		for (uint8_t &v : samples)
			v = (uint8_t)~v;
	return true;
}
#endif

#ifdef RDOC_HAVE_OPENJPEG
namespace {

struct JpxSource
{
	const uint8_t *data;
	size_t size, pos;
};

OPJ_SIZE_T JpxRead(void *buf, OPJ_SIZE_T n, void *user)
{
	JpxSource *s = static_cast<JpxSource *>(user);
	if (s->pos >= s->size)
		return (OPJ_SIZE_T)-1;
	n = std::min<OPJ_SIZE_T>(n, s->size - s->pos);
	memcpy(buf, s->data + s->pos, n);
	s->pos += n;
	return n;
}

OPJ_OFF_T JpxSkip(OPJ_OFF_T n, void *user)
{
	JpxSource *s = static_cast<JpxSource *>(user);
	if (n < 0)
		n = -(OPJ_OFF_T)std::min<size_t>((size_t)-n, s->pos);
	else
		n = (OPJ_OFF_T)std::min<size_t>((size_t)n, s->size - s->pos);
	s->pos += n;
	return n;
}

OPJ_BOOL JpxSeek(OPJ_OFF_T n, void *user)
{
	JpxSource *s = static_cast<JpxSource *>(user);
	if (n < 0 || (uint64_t)n > s->size)
		return OPJ_FALSE;
	s->pos = (size_t)n;
	return OPJ_TRUE;
}

void JpxError(const char *msg, void *user)
{
	std::string *e = static_cast<std::string *>(user);
	if (e->empty()) {
		*e = msg;
		while (!e->empty() && (e->back() == '\n' || e->back() == ' '))
			e->pop_back();
	}
}

void JpxQuiet(const char *, void *) {}

} // namespace

bool DecodeJpx(const uint8_t *data, size_t size, bool indices, Jpx &out, std::string &err)
{
	static const uint8_t kJp2[] = {0, 0, 0, 0x0C, 'j', 'P', ' ', ' ', 0x0D, 0x0A, 0x87, 0x0A};
	bool jp2 = size >= sizeof kJp2 && memcmp(data, kJp2, sizeof kJp2) == 0;
	if (!jp2 && !(size >= 2 && data[0] == 0xFF && data[1] == 0x4F)) {
		err = "not JPEG 2000 data";
		return false;
	}
	std::string why;
	opj_codec_t *codec = opj_create_decompress(jp2 ? OPJ_CODEC_JP2 : OPJ_CODEC_J2K);
	opj_set_error_handler(codec, JpxError, &why);
	opj_set_warning_handler(codec, JpxQuiet, nullptr);
	opj_set_info_handler(codec, JpxQuiet, nullptr);
	opj_dparameters_t params;
	opj_set_default_decoder_parameters(&params);
	opj_setup_decoder(codec, &params);
	JpxSource src = {data, size, 0};
	opj_stream_t *stream = opj_stream_create(OPJ_J2K_STREAM_CHUNK_SIZE, OPJ_TRUE);
	opj_stream_set_user_data(stream, &src, nullptr);
	opj_stream_set_user_data_length(stream, size);
	opj_stream_set_read_function(stream, JpxRead);
	opj_stream_set_skip_function(stream, JpxSkip);
	opj_stream_set_seek_function(stream, JpxSeek);
	opj_image_t *image = nullptr;
	bool ok = opj_read_header(stream, codec, &image) != 0;
	if (ok) {
		int64_t w = (int64_t)image->x1 - image->x0, h = (int64_t)image->y1 - image->y0;
		ok = CheckSize(w, h, "JPEG 2000 image", err);
		if (!ok)
			why = err;
	}
	ok = ok && opj_decode(codec, stream, image) && opj_end_decompress(codec, stream);
	opj_stream_destroy(stream);
	opj_destroy_codec(codec);
	if (!ok) {
		err = why.empty() ? "damaged JPEG 2000 image" : "JPEG 2000: " + why;
		if (image)
			opj_image_destroy(image);
		return false;
	}

	std::vector<const opj_image_comp_t *> comps;
	for (OPJ_UINT32 i = 0; i < image->numcomps; i++)
		if (!image->comps[i].alpha && image->comps[i].data && image->comps[i].w && image->comps[i].h)
			comps.push_back(&image->comps[i]);
	if (comps.size() == 2)
		comps.resize(1);	// grey and an undeclared alpha
	if (comps.size() > 4)
		comps.resize(4);
	if (comps.empty()) {
		opj_image_destroy(image);
		err = "JPEG 2000 image without colour components";
		return false;
	}
	// the size of the image is that of the first component times its
	// subsampling; the others are repeated to it
	const opj_image_comp_t *c0 = comps[0];
	int w = (int)c0->w, h = (int)c0->h;
	int n = (int)comps.size();
	out.w = w;
	out.h = h;
	out.n = n;
	out.cmyk = n == 4 && image->color_space == OPJ_CLRSPC_CMYK;
	out.samples.assign((size_t)w * h * n, 0);
	for (int c = 0; c < n; c++) {
		const opj_image_comp_t *cp = comps[c];
		int prec = (int)cp->prec;
		if (prec < 1 || prec > 31)
			prec = 8;
		int64_t offset = cp->sgnd ? (int64_t)1 << (prec - 1) : 0, maxv = ((int64_t)1 << prec) - 1;
		for (int y = 0; y < h; y++) {
			// its pixel under the first component's (x, y)
			size_t cy = std::min<size_t>((size_t)((uint64_t)y * c0->dy / cp->dy), cp->h - 1);
			const OPJ_INT32 *row = cp->data + cy * cp->w;
			uint8_t *o = &out.samples[(size_t)y * w * n + c];
			for (int x = 0; x < w; x++, o += n) {
				size_t cx = std::min<size_t>((size_t)((uint64_t)x * c0->dx / cp->dx), cp->w - 1);
				int64_t v = std::clamp<int64_t>((int64_t)row[cx] + offset, 0, maxv);
				if (indices)
					*o = (uint8_t)std::min<int64_t>(v, 255);
				else if (prec >= 8)
					*o = (uint8_t)(v >> (prec - 8));
				else
					*o = (uint8_t)(v * 255 / maxv);
			}
		}
	}
	if (n == 3 && !indices && image->color_space == OPJ_CLRSPC_SYCC) {
		for (size_t i = 0; i + 2 < out.samples.size(); i += 3) {
			double y = out.samples[i], cb = out.samples[i + 1] - 128.0, cr = out.samples[i + 2] - 128.0;
			out.samples[i] = (uint8_t)std::clamp(y + 1.402 * cr + 0.5, 0.0, 255.0);
			out.samples[i + 1] = (uint8_t)std::clamp(y - 0.344136 * cb - 0.714136 * cr + 0.5, 0.0, 255.0);
			out.samples[i + 2] = (uint8_t)std::clamp(y + 1.772 * cb + 0.5, 0.0, 255.0);
		}
	}
	opj_image_destroy(image);
	return true;
}
#else
bool DecodeJpx(const uint8_t *, size_t, bool, Jpx &, std::string &err)
{
	err = "JPEG 2000 images need openjpeg, which was not found";
	return false;
}
#endif

// ---------------------------------------------------------------- dispatch

namespace {
template <class F>
std::unique_ptr<ImageFile> Single(const char *fmt, Bytes &data, std::string &err, F decode)
{
	Image img;
	if (!decode(data, img, err))
		return nullptr;
	return std::unique_ptr<ImageFile>(new SingleImage(fmt, std::move(img)));
}
} // namespace

std::unique_ptr<ImageFile> OpenBmp(Bytes &&data, std::string &err)
{
	return Single("bmp", data, err, DecodeBmp);
}

std::unique_ptr<ImageFile> OpenPnm(Bytes &&data, std::string &err)
{
	std::unique_ptr<PnmFile> f(new PnmFile(std::move(data)));
	if (!f->Valid()) {
		err = "damaged PNM header";
		return nullptr;
	}
	return f;
}

std::unique_ptr<ImageFile> OpenPng(Bytes &&data, std::string &err)
{
#ifdef RDOC_HAVE_PNG
	return Single("png", data, err, DecodePng);
#else
	(void)data;
	err = "PNG support is not compiled in (libpng was not found)";
	return nullptr;
#endif
}

std::unique_ptr<ImageFile> OpenJpeg(Bytes &&data, std::string &err)
{
	return Single("jpeg", data, err, [](const Bytes &d, Image &img, std::string &e) {
		return DecodeJpeg(d.data(), d.size(), img, e);
	});
}

std::unique_ptr<ImageFile> OpenTiff(Bytes &&data, std::string &err)
{
#ifdef RDOC_HAVE_TIFF
	std::unique_ptr<TiffFile> f(new TiffFile(std::move(data)));
	if (!f->Open(err)) {
		if (err.empty())
			err = "damaged TIFF";
		return nullptr;
	}
	return f;
#else
	(void)data;
	err = "TIFF support is not compiled in (libtiff was not found)";
	return nullptr;
#endif
}

std::unique_ptr<ImageFile> ImageFile::Open(const std::string &path, std::string &err)
{
	return Open(path, Options(), err);
}

std::unique_ptr<ImageFile> ImageFile::Open(const std::string &path, const Options &options, std::string &err)
{
	Bytes data;
	if (!ReadWholeFile(path, data, err))
		return nullptr;
	auto starts = [&data](const char *magic, size_t n) {
		return data.size() >= n && memcmp(data.data(), magic, n) == 0;
	};
	std::unique_ptr<ImageFile> f;
	std::string why;
	if (starts("BM", 2))
		f = OpenBmp(std::move(data), why);
	else if (starts("\x89PNG", 4))
		f = OpenPng(std::move(data), why);
	else if (starts("\xFF\xD8", 2))
		f = OpenJpeg(std::move(data), why);
	else if (starts("II*\0", 4) || starts("MM\0*", 4))
		f = OpenTiff(std::move(data), why);
	else if (starts("\x97JB2\r\n\x1A\n", 8))
		f = OpenJbig2(std::move(data), why);
	else if (data.size() > 2 && data[0] == 'P' && data[1] >= '1' && data[1] <= '6' && isspace(data[2]))
		f = OpenPnm(std::move(data), why);
	else {
		// PDF may have junk before the header
		size_t n = std::min<size_t>(data.size(), 1024);
		bool pdf = false;
		for (size_t i = 0; i + 5 <= n && !pdf; i++)
			pdf = memcmp(&data[i], "%PDF-", 5) == 0;
		if (pdf && options.pdf == PdfDecoder::PyMuPdf)
			f = OpenPdfWithPyMuPdf(path, options, nullptr, why);
		else if (pdf && options.pdf == PdfDecoder::Auto) {
			std::string own;
			f = OpenPdf(std::move(data), own);
			// what rdoc cannot open, or its pages it cannot read, PyMuPDF renders
			std::string py;
			auto rendered = OpenPdfWithPyMuPdf(path, options, std::move(f), py);
			if (rendered)
				f = std::move(rendered);
			else
				why = own.empty() ? py : own + "; PyMuPDF: " + py;
		} else if (pdf)
			f = OpenPdf(std::move(data), why);
		else
			why = "unknown image format (supported: " + InputFormats() + ")";
	}
	if (!f)
		err = path + ": " + why;
	return f;
}

std::string InputFormats()
{
	std::string s = "bmp pnm jbig2";
#ifdef RDOC_HAVE_PNG
	s += " png";
#endif
#ifdef RDOC_HAVE_JPEG
	s += " jpeg";
#endif
#ifdef RDOC_HAVE_TIFF
	s += " tiff";
#endif
	s += " pdf";
	return s;
}

} // namespace rdoc
