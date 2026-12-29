/*
 * rdoc: images in, documents out.
 *
 * Reading: page images from BMP, PNM, PNG, JPEG, TIFF (multi-page) and
 * scanned PDF files, as DIBs that PUMA_XOpen takes.
 * Writing: a recognized document (one or more pages, filled by rout from
 * CED pages) as searchable PDF (page image with invisible text), DOCX or
 * LaTeX.
 *
 * All coordinates of glyphs and pictures are pixels of the page image, with
 * the origin at its top left corner; sizes of layout are twips (1/1440 in).
 */
#ifndef RDOC_H
#define RDOC_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#if defined(_WIN32)
#  ifdef __RDOC__
#    define RDOC_API __declspec(dllexport)
#  else
#    define RDOC_API __declspec(dllimport)
#  endif
#elif defined(HAVE_GCCVISIBILITY)
#  define RDOC_API __attribute__((visibility("default")))
#else
#  define RDOC_API
#endif

namespace rdoc {

// ---------------------------------------------------------------- images

// A page image as a packed DIB: BITMAPINFOHEADER, palette, bottom-up rows
// padded to 4 bytes. 1 bit (palette entry 0 black), 8 bit grey or 24 bit.
struct RDOC_API Image
{
	std::vector<uint8_t> dib;
	std::vector<uint8_t> jpeg;	// the JPEG the image came from, if it did unchanged
	int Width() const;
	int Height() const;
	int Bits() const;
	int DpiX() const;
	int DpiY() const;
	bool Empty() const { return dib.size() < 40; }
	const uint8_t *Palette() const;		// nullptr for 24 bit
	const uint8_t *Row(int y) const;	// y from the top
	uint8_t *Row(int y);
	int Stride() const;

	// New image of w x h at the given depth, rows zeroed (black for 1 bit).
	static Image Make(int w, int h, int bits, int dpiX, int dpiY);
};

// A file of page images.
class RDOC_API ImageFile
{
public:
	virtual ~ImageFile();
	// How PDF files are decoded: by rdoc's own reader (pages with a scanned
	// image), by PyMuPDF (MuPDF renders the whole page: text-only and
	// vector pages, encrypted files without a user password, any filter),
	// or by rdoc's reader with PyMuPDF for what it cannot read.
	enum class PdfDecoder { Builtin, PyMuPdf, Auto };
	struct Options
	{
		PdfDecoder pdf = PdfDecoder::Builtin;
		int pdfDpi = 300;		// PyMuPDF: pages without an image are rendered at this
		std::string python;	// the interpreter with PyMuPDF; empty: $CF_PYTHON, else python3
	};
	// nullptr and a message in err if the file is not one rdoc can read.
	static std::unique_ptr<ImageFile> Open(const std::string &path, std::string &err);
	static std::unique_ptr<ImageFile> Open(const std::string &path, const Options &options, std::string &err);
	// Whether the interpreter (as in Options) imports PyMuPDF; err says why not.
	static bool PyMuPdfAvailable(const std::string &python, std::string &err);
	virtual size_t PageCount() const = 0;
	// Page index from 0.
	virtual bool ReadPage(size_t index, Image &image, std::string &err) = 0;
	// Short name of the format: "bmp", "tiff", "pdf", ...
	virtual const char *Format() const = 0;
};

// ------------------------------------------------------------- geometry

// The direction of the text lines of a page (geometry.cpp).
struct SkewEstimate
{
	// Counterclockwise turn of the lines, -45 to 45 degrees: turn the page
	// by -degrees to straighten them.
	double degrees = 0;
	// The lines run down the page: it lies on its side (turned 90 or 270).
	bool vertical = false;
	// How far the best angle stands out from the average one (0: no text
	// was found; text gives several times 1), and how much clearer the
	// lines are along the chosen axis than across it.
	double strength = 0, axisRatio = 0;
	// the strength of the best angle across the chosen axis
	double crossStrength = 0;
};
RDOC_API SkewEstimate EstimateSkew(const Image &img);
// The page turned counterclockwise by any angle on a larger canvas filled
// with white; 1 bit pages stay 1 bit, other palette pages become grey.
RDOC_API Image RotateBy(const Image &img, double degrees);
// Turned clockwise by 90, 180 or 270 degrees.
RDOC_API Image Turn(const Image &img, int clockwise);
// Shrunk by averaging to at most maxSide pixels a side, its resolution with
// it; grey (8 bits) unless in colour. The page as it is when no larger.
RDOC_API Image Shrink(const Image &img, int maxSide);
// Enlarged by the factor (more than 1), bilinear; grey (8 bits) unless in
// colour, its resolution with it. 1 bit pages are returned as they are.
RDOC_API Image Enlarge(const Image &img, double factor);
// The usual height of the letters of the page in pixels (the median of
// the parts of the ink of a letter's proportions); 0 if not known.
RDOC_API int LetterHeight(const Image &img);
// Rows top to top + height - 1 of the page.
RDOC_API Image CropRows(const Image &img, int top, int height);
// The part left, top, width x height of the page (kept inside it).
RDOC_API Image CropRect(const Image &img, int left, int top, int width, int height);
// The page with everything outside the rectangle made white (paper).
RDOC_API Image KeepRect(const Image &img, int left, int top, int width, int height);
// The top of the band of 'height' rows with the most ink.
RDOC_API int InkiestBand(const Image &img, int height);

// Photos of pages (photo.cpp). A JPEG taken by a camera (its EXIF names
// one), and how far its EXIF says to turn it clockwise (0, 90, 180, 270);
// both need the JPEG the image came from (Image::jpeg).
RDOC_API bool IsCameraPhoto(const Image &img);
RDOC_API int ExifTurn(const Image &img);
// A photo made a page as the Android app makes it: the page found against
// a darker table and drawn square on at its true proportions, its uneven
// light levelled to black text on white, its curved lines (a book's spine,
// a bottle, waves) straightened and its pressed letters widened; 8 bit grey
// at 300 dpi. 'done' says which of these were done.
RDOC_API Image PreparePhoto(const Image &img, std::string &done);

// Grey and colour pages made black and white (binarize.cpp), before the
// recognizer's own threshold, which makes the strokes of grey scans too
// bold: one Otsu threshold for the page; Sauvola's, from the mean and
// spread of grey near each point (windowPx a side, odd); or the page
// divided by its paper and then Otsu's, as for photos; auto: the paper
// for blurred pages, Sauvola for sharp ones. 1 bit, palette entry 0 black.
// 1 bit pages are returned as they are.
enum class Binarization { Auto, Otsu, Sauvola, Paper };
RDOC_API Image Binarize(const Image &img, Binarization method, int windowPx = 0);

// The image as a PNG file.
RDOC_API bool WritePng(const Image &img, const std::string &path, std::string &err);

// Image file formats compiled in, as "bmp pnm png jpeg tiff pdf".
RDOC_API std::string InputFormats();

// --------------------------------------------------------------- document

struct Box
{
	int left = -1, top = -1, right = -1, bottom = -1;
	bool Valid() const { return left >= 0 && right > left && bottom > top; }
};

enum class Family { Serif, Sans, Mono };

struct Style
{
	bool bold = false, italic = false, underline = false;
	int halfPoints = 24;	// font size
	Family family = Family::Serif;
	bool operator==(const Style &o) const
	{
		return bold == o.bold && italic == o.italic && underline == o.underline &&
			halfPoints == o.halfPoints && family == o.family;
	}
	bool operator!=(const Style &o) const { return !(*this == o); }
};

struct Glyph
{
	std::string text;	// UTF-8, usually one character
	Box box;			// none for spaces the formatter put in
	Style style;
	int confidence = -1;	// of the recognizer, 0-100; -1 if not known
	bool known = false;		// part of a word the dictionary has
};

struct RDOC_API Line
{
	std::vector<Glyph> glyphs;
	bool hardBreak = false;	// the line ends here in the original too
	bool brokenWord = false;	// its last word goes on in the next line: the hyphen the
								// formatter hid is not among the glyphs (TSV puts it back)
	Box BoundingBox() const;
};

enum class Align { Left, Right, Center, Justify };

struct RDOC_API Paragraph
{
	Align align = Align::Left;
	int leftIndent = 0, rightIndent = 0, firstIndent = 0;	// twips
	int spaceBefore = 0, spaceAfter = 0;					// twips
	std::vector<Line> lines;
	bool Empty() const;
};

struct Picture
{
	Image image;
	Box box;				// where it is on the page image, if known
	int widthTw = 0, heightTw = 0;	// size to show it at
};

struct Table;

struct Block
{
	enum Kind { kParagraph, kTable, kPicture } kind = kParagraph;
	Paragraph paragraph;
	std::shared_ptr<Table> table;
	std::shared_ptr<Picture> picture;
};

struct Cell
{
	int row = 0, col = 0, rows = 1, cols = 1;
	bool border[4] = {false, false, false, false};	// left, right, top, bottom
	std::vector<Block> blocks;
};

struct RDOC_API Table
{
	std::vector<int> colWidths;		// twips
	std::vector<int> rowHeights;	// twips
	std::vector<Cell> cells;		// each logical cell once, row by row
	bool Ruled() const;
};

struct Column
{
	int widthTw = 0, spacingTw = 0;
	std::vector<Block> blocks;
};

struct Section
{
	std::vector<Column> columns;
};

struct Page
{
	int widthTw = 11906, heightTw = 16838;	// A4 if nothing better is known
	int marginLeftTw = 1134, marginRightTw = 1134, marginTopTw = 1134, marginBottomTw = 1134;
	std::string language;	// ISO 639-1 code: "en", "uk", ...
	Image image;			// the page as scanned (for PDF), may be empty
	int imageWidth = 0, imageHeight = 0;	// pixels the boxes refer to
	int dpiX = 300, dpiY = 300;
	std::vector<Section> sections;
};

// The boxes of the page, and the image size they refer to, times factor:
// back to the pixels of the image before it was shrunk, for formats that
// give pixels (TSV).
RDOC_API void ScaleBoxes(Page &page, double factor);

struct Document
{
	std::string title;
	std::vector<Page> pages;
};

// Paths of pictures written next to a LaTeX file are <stem>_files/pictN.png.
RDOC_API bool WritePdf(const Document &doc, const std::string &path, std::string &err);
RDOC_API bool WriteDocx(const Document &doc, const std::string &path, std::string &err);
RDOC_API bool WriteLatex(const Document &doc, const std::string &path, std::string &err);
// Plain text: a line of the page a line, a blank line after a paragraph, a
// table's rows a line each with tabs between the cells; pages apart by form
// feeds. HTML: paragraphs, tables and pictures (PNG inside the file).
RDOC_API bool WriteText(const Document &doc, const std::string &path, std::string &err);
RDOC_API bool WriteHtml(const Document &doc, const std::string &path, std::string &err);
// Tesseract's TSV: page, block, paragraph, line and word rows with boxes in
// the pixels of the page image; a word's confidence is that of its least sure
// letter, -1 when none of its letters has one.
// With 'charConfs' a 13th field, char_confs: each character's confidence,
// comma-separated, one a Unicode character of the word (-1 unknown).
RDOC_API bool WriteTsv(const Document &doc, const std::string &path, std::string &err, bool charConfs = false);
// The cells of the tables, a tab-separated row each:
//   page table row col rows cols left top width height text
// (from 0; rows and cols the span; the box in the pixels of the page image,
// -1 for an empty cell; \\, \t and \n in the text are '\', tab and newline:
// a new line ends each paragraph of a cell but the last).
RDOC_API bool WriteCells(const Document &doc, const std::string &path, std::string &err);
// Makes the page one table, for an image known to hold one: the largest
// table found, with the rest as rows across it above or below; with no
// table found, one built from the words, in columns where they line up.
RDOC_API void MakeOneTable(Page &p);

} // namespace rdoc

#endif
