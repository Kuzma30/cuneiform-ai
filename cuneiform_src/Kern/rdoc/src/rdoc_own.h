// rdoc internals: shared by the readers and writers.
#ifndef RDOC_OWN_H
#define RDOC_OWN_H

#include "rdoc.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace rdoc {

typedef std::vector<uint8_t> Bytes;

inline uint16_t Get16LE(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
inline uint32_t Get32LE(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
inline void Put16LE(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
inline void Put32LE(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

bool ReadWholeFile(const std::string &path, Bytes &data, std::string &err);
bool WriteWholeFile(const std::string &path, const std::string &data, std::string &err);

// Pixels to a DIB image: 8 bit grey, 8 bit RGB triples, or bits packed MSB
// first where 'oneIsWhite' tells what a set bit means.
Image ImageFromGrey(int w, int h, const uint8_t *data, size_t stride, int dpiX, int dpiY);
Image ImageFromRGB(int w, int h, const uint8_t *data, size_t stride, int dpiX, int dpiY);
Image ImageFromBits(int w, int h, const uint8_t *data, size_t stride, bool oneIsWhite, int dpiX, int dpiY);

// Sets the resolution in the DIB header (nothing if a value is not positive).
void SetDpi(Image &img, int dpiX, int dpiY);
// 90, 180 or 270 degrees clockwise.
Image Rotate(const Image &src, int degrees);
// The recognizer's coordinates are 16 bit; and a damaged or hostile file must
// not make the reader ask for gigabytes. False (with err) if w x h is beyond.
bool CheckSize(int64_t w, int64_t h, const char *what, std::string &err);

// Grey value 0..255 of pixel x of a row of the image.
int PixelGrey(const Image &img, const uint8_t *row, int x);
// The Otsu threshold of a histogram of 256 grey levels (photo.cpp).
int OtsuThreshold(const int *hist);
// A grey page divided by its paper (the brightest near each point,
// smoothed), then one Otsu threshold: 0 and 255 only (photo.cpp).
void LevelPaper(std::vector<uint8_t> &grey, int w, int h);
// True if a 24-bit image has only grey pixels; a 8-bit one with a grey palette.
bool IsGrey(const Image &img);

// zlib
bool Inflate(const uint8_t *data, size_t size, Bytes &out);
Bytes Deflate(const uint8_t *data, size_t size, int level = 6);
uint32_t Crc32(const uint8_t *data, size_t size, uint32_t crc = 0);

// PNG of the image (1 bit, grey or RGB as it is).
Bytes EncodePng(const Image &img);
// JPEG, if compiled with libjpeg; empty otherwise.
Bytes EncodeJpeg(const Image &img, int quality);
bool DecodeJpeg(const uint8_t *data, size_t size, Image &img, std::string &err, bool invertCmyk = true);

// JPEG 2000, a JP2 file or a bare codestream, if compiled with openjpeg.
// The colour components as decoded (alpha channels dropped, palettes
// applied), each brought to the size of the image and to 8 bits, unless
// indices is set (samples of an Indexed colour space are kept as they are);
// sYCC becomes RGB. Samples interleaved, n a pixel.
struct Jpx
{
	int w = 0, h = 0, n = 0;
	bool cmyk = false;	// what the file says, when n is 4
	Bytes samples;
};
bool DecodeJpx(const uint8_t *data, size_t size, bool indices, Jpx &out, std::string &err);

// A bilevel page: 1 is black, rows of (w + 7) / 8 bytes, as JBIG2 has it.
struct Bilevel
{
	int w = 0, h = 0, dpiX = 0, dpiY = 0;
	Bytes bits;
};
// JBIG2 (ITU T.88) as PDF embeds it: segments without the file header,
// those of the JBIG2Globals stream first (globals may be null).
bool DecodeJbig2Embedded(const uint8_t *data, size_t size, const uint8_t *globals, size_t globalsSize,
	Bilevel &page, std::string &err);
// MMR (ITU T.6, CCITT G4) coded w x h bitmap, 1 is black; an EOFB ends it
// early. used: the bytes taken, the last one whole.
bool DecodeMmr(const uint8_t *data, size_t size, int w, int h, Bytes &bits, size_t &used, std::string &err);

// Readers, each nullptr if the data is not its format.
std::unique_ptr<ImageFile> OpenBmp(Bytes &&data, std::string &err);
std::unique_ptr<ImageFile> OpenPnm(Bytes &&data, std::string &err);
std::unique_ptr<ImageFile> OpenPng(Bytes &&data, std::string &err);
std::unique_ptr<ImageFile> OpenJpeg(Bytes &&data, std::string &err);
std::unique_ptr<ImageFile> OpenTiff(Bytes &&data, std::string &err);
std::unique_ptr<ImageFile> OpenPdf(Bytes &&data, std::string &err);
// A PDF file rendered by PyMuPDF (pdf_pymupdf.cpp); with a fallback, only
// the pages the fallback cannot read.
std::unique_ptr<ImageFile> OpenPdfWithPyMuPdf(const std::string &path, const ImageFile::Options &options,
	std::unique_ptr<ImageFile> fallback, std::string &err);
std::unique_ptr<ImageFile> OpenJbig2(Bytes &&data, std::string &err);

// Decodes CCITT G3/G4 data (K as in PDF) with libtiff into packed rows of
// samples: black is 1 if blackIs1, else 0, as the PDF filter gives them.
bool DecodeCcitt(const uint8_t *data, size_t size, int w, int h, int k, bool blackIs1,
	bool byteAlign, bool endOfLine, Bytes &samples, std::string &err);

// Escaping
std::string XmlEscape(const std::string &s);

// UTF-8 to code points (bad bytes become U+FFFD).
std::vector<uint32_t> CodePoints(const std::string &s);

// Text of a line: glyphs joined, spaces kept.
std::string LineText(const Line &line);

// Zip archive written in memory (stored or deflated entries).
class ZipWriter
{
public:
	void Add(const std::string &name, const std::string &data, bool compress = true);
	void Add(const std::string &name, const Bytes &data, bool compress = true);
	std::string Finish();
private:
	struct Entry { std::string name; uint32_t crc, csize, usize, offset; uint16_t method; };
	std::string out_;
	std::vector<Entry> entries_;
};

} // namespace rdoc

#endif
