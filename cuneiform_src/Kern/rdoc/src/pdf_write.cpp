// Searchable PDF: each page is its image, with the recognized text laid
// over it invisibly (rendering mode 3) where it was found, so that the text
// can be searched, selected and copied.
//
// The text is set in Type3 fonts whose glyphs draw nothing; a ToUnicode map
// gives each code its character. A font has 256 codes, so a document with
// more distinct characters gets more fonts. Code 32 is the space in each.
#include "rdoc_own.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>

namespace rdoc {

namespace {

std::string Num(double v)
{
	char buf[32];
	snprintf(buf, sizeof buf, "%.3f", v);
	std::string s = buf;
	while (s.size() > 1 && s.back() == '0')
		s.pop_back();
	if (s.back() == '.')
		s.pop_back();
	if (s == "-0")
		s = "0";
	return s;
}

// Codes for characters, font by font.
class Codes
{
public:
	struct Code { int font, code; };
	Code Get(uint32_t cp)
	{
		if (cp == ' ')
			return Code{0, 32};
		auto it = map_.find(cp);
		if (it != map_.end())
			return it->second;
		Code c;
		if (cp > 32 && cp < 127) {
			c = Code{0, (int)cp};	// ASCII keeps its code in the first font
		} else {
			if (free_.empty() || free_.back().empty())
				NewFont();
			c = Code{(int)fonts_.size() - 1, free_.back().back()};
			free_.back().pop_back();
		}
		if (c.font >= (int)fonts_.size())
			NewFont();
		fonts_[c.font][c.code] = cp;
		map_[cp] = c;
		return c;
	}
	size_t Fonts() const { return std::max<size_t>(1, fonts_.size()); }
	const std::map<int, uint32_t> &FontCodes(size_t f) const
	{
		thread_local static const std::map<int, uint32_t> none;
		return f < fonts_.size() ? fonts_[f] : none;
	}

private:
	void NewFont()
	{
		fonts_.emplace_back();
		fonts_.back()[32] = ' ';
		std::vector<int> f;
		bool first = fonts_.size() == 1;
		for (int c = 255; c >= 0; c--)
			if (c != 32 && !(first && c > 32 && c < 127))
				f.push_back(c);
		free_.push_back(f);
	}
	std::map<uint32_t, Code> map_;
	std::vector<std::map<int, uint32_t>> fonts_;
	std::vector<std::vector<int>> free_;
};

void CollectLines(const std::vector<Block> &blocks, std::vector<const Line *> &out)
{
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph)
			for (const Line &l : b.paragraph.lines)
				out.push_back(&l);
		else if (b.kind == Block::kTable && b.table)
			for (const Cell &c : b.table->cells)
				CollectLines(c.blocks, out);
	}
}

int JpegComponents(const Bytes &j)
{
	for (size_t i = 2; i + 9 < j.size();) {
		if (j[i] != 0xFF) {
			i++;
			continue;
		}
		int m = j[i + 1];
		if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7) || m == 0xFF) {
			i += m == 0xFF ? 1 : 2;
			continue;
		}
		size_t len = j[i + 2] << 8 | j[i + 3];
		if ((m >= 0xC0 && m <= 0xC3) || (m >= 0xC5 && m <= 0xC7) || (m >= 0xC9 && m <= 0xCB) || (m >= 0xCD && m <= 0xCF))
			return j[i + 9];
		i += 2 + len;
	}
	return 0;
}

class PdfOut
{
public:
	int Reserve()
	{
		objs_.emplace_back();
		return (int)objs_.size();
	}
	void Set(int id, const std::string &body) { objs_[id - 1] = body; }
	int Add(const std::string &body)
	{
		objs_.push_back(body);
		return (int)objs_.size();
	}
	int AddStream(const std::string &dict, const std::string &data, bool compress)
	{
		std::string d = data, extra;
		if (compress && !data.empty()) {
			Bytes z = Deflate((const uint8_t *)data.data(), data.size(), 9);
			if (!z.empty() && z.size() < data.size()) {
				d.assign(z.begin(), z.end());
				extra = "/Filter/FlateDecode";
			}
		}
		return Add("<<" + dict + extra + "/Length " + std::to_string(d.size()) + ">>\nstream\n" + d + "\nendstream");
	}
	std::string Finish(int root, int info)
	{
		std::string out = "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
		std::vector<size_t> offs;
		for (size_t i = 0; i < objs_.size(); i++) {
			offs.push_back(out.size());
			out += std::to_string(i + 1) + " 0 obj\n" + objs_[i] + "\nendobj\n";
		}
		size_t xref = out.size();
		out += "xref\n0 " + std::to_string(objs_.size() + 1) + "\n0000000000 65535 f \n";
		char buf[32];
		for (size_t o : offs) {
			snprintf(buf, sizeof buf, "%010zu 00000 n \n", o);
			out += buf;
		}
		out += "trailer\n<</Size " + std::to_string(objs_.size() + 1) + "/Root " + std::to_string(root) +
			" 0 R/Info " + std::to_string(info) + " 0 R>>\nstartxref\n" + std::to_string(xref) + "\n%%EOF\n";
		return out;
	}
private:
	std::vector<std::string> objs_;
};

std::string PdfString(const std::string &utf8)
{
	// UTF-16BE with BOM, hex
	std::string s = "<FEFF";
	char buf[8];
	for (uint32_t cp : CodePoints(utf8)) {
		if (cp >= 0x10000) {
			cp -= 0x10000;
			snprintf(buf, sizeof buf, "%04X", 0xD800 + (cp >> 10));
			s += buf;
			cp = 0xDC00 + (cp & 0x3FF);
		}
		snprintf(buf, sizeof buf, "%04X", cp);
		s += buf;
	}
	return s + ">";
}

std::string ImageObject(PdfOut &pdf, const Image &img)
{
	int w = img.Width(), h = img.Height();
	std::string dict = "/Type/XObject/Subtype/Image/Width " + std::to_string(w) + "/Height " + std::to_string(h);
	int comps = img.jpeg.empty() ? 0 : JpegComponents(img.jpeg);
	if (comps == 1 || comps == 3) {
		std::string data(img.jpeg.begin(), img.jpeg.end());
		return std::to_string(pdf.AddStream(dict + (comps == 1 ? "/ColorSpace/DeviceGray" : "/ColorSpace/DeviceRGB") +
			"/BitsPerComponent 8/Filter/DCTDecode", data, false));
	}
	if (img.Bits() == 1) {
		const uint8_t *pal = img.Palette();
		bool invert = pal[0] > pal[4];	// PDF: 0 is black
		size_t n = (w + 7) / 8;
		std::string data;
		data.reserve(n * h);
		for (int y = 0; y < h; y++) {
			const uint8_t *r = img.Row(y);
			for (size_t i = 0; i < n; i++)
				data += (char)(invert ? ~r[i] : r[i]);
		}
		return std::to_string(pdf.AddStream(dict + "/ColorSpace/DeviceGray/BitsPerComponent 1", data, true));
	}
	bool grey = IsGrey(img);
	Bytes jpeg = EncodeJpeg(img, 85);
	if (!jpeg.empty())
		return std::to_string(pdf.AddStream(dict + (grey ? "/ColorSpace/DeviceGray" : "/ColorSpace/DeviceRGB") +
			"/BitsPerComponent 8/Filter/DCTDecode", std::string(jpeg.begin(), jpeg.end()), false));
	std::string data;
	data.reserve((size_t)w * h * (grey ? 1 : 3));
	const uint8_t *pal = img.Palette();
	for (int y = 0; y < h; y++) {
		const uint8_t *r = img.Row(y);
		for (int x = 0; x < w; x++) {
			if (grey) {
				data += (char)PixelGrey(img, r, x);
			} else if (img.Bits() == 24) {
				data += (char)r[3 * x + 2];
				data += (char)r[3 * x + 1];
				data += (char)r[3 * x];
			} else {
				int i = img.Bits() == 8 ? r[x] : r[x >> 1] >> (x & 1 ? 0 : 4) & 15;
				data += (char)pal[4 * i + 2];
				data += (char)pal[4 * i + 1];
				data += (char)pal[4 * i];
			}
		}
	}
	return std::to_string(pdf.AddStream(dict + (grey ? "/ColorSpace/DeviceGray" : "/ColorSpace/DeviceRGB") +
		"/BitsPerComponent 8", data, true));
}

} // namespace

bool WritePdf(const Document &doc, const std::string &path, std::string &err)
{
	PdfOut pdf;
	Codes codes;
	int catalog = pdf.Reserve();
	int pagesId = pdf.Reserve();
	int glyph = pdf.AddStream("", "500 0 d0", false);	// draws nothing
	std::vector<int> pageIds;
	int fontsDict = pdf.Reserve();

	for (const Page &page : doc.pages) {
		bool hasImage = !page.image.Empty();
		int imgW = page.imageWidth > 0 ? page.imageWidth : hasImage ? page.image.Width() : 0;
		int imgH = page.imageHeight > 0 ? page.imageHeight : hasImage ? page.image.Height() : 0;
		// the image's own resolution: CED keeps it rounded down
		int dpiX = hasImage && page.image.DpiX() > 0 ? page.image.DpiX() : page.dpiX > 0 ? page.dpiX : 300;
		int dpiY = hasImage && page.image.DpiY() > 0 ? page.image.DpiY() : page.dpiY > 0 ? page.dpiY : 300;
		double W = imgW ? imgW * 72.0 / dpiX : page.widthTw / 20.0;
		double H = imgH ? imgH * 72.0 / dpiY : page.heightTw / 20.0;
		double sx = imgW ? W / imgW : 0, sy = imgH ? H / imgH : 0;

		std::ostringstream c;
		std::string xobj;
		if (hasImage) {
			std::string id = ImageObject(pdf, page.image);
			c << "q " << Num(W) << " 0 0 " << Num(H) << " 0 0 cm /Im0 Do Q\n";
			xobj = "/XObject<</Im0 " + id + " 0 R>>";
		}
		std::vector<const Line *> lines;
		for (const Section &s : page.sections)
			for (const Column &col : s.columns)
				CollectLines(col.blocks, lines);
		if (imgW && imgH && !lines.empty()) {
			c << "BT 3 Tr\n";
			for (const Line *ln : lines) {
				Box lb = ln->BoundingBox();
				if (!lb.Valid())
					continue;
				double size = std::max(1.0, (lb.bottom - lb.top) * sy);
				double base = H - lb.bottom * sy;
				// words: glyphs with boxes, separated by spaces
				struct Word { std::vector<uint32_t> cps; int left, right; };
				std::vector<Word> words;
				bool sep = true;
				for (const Glyph &g : ln->glyphs) {
					bool space = g.text.empty() || g.text == " ";
					if (space || !g.box.Valid()) {
						sep = sep || space;
						if (!space && !words.empty() && !sep)	// boxless letter: keep it
							for (uint32_t cp : CodePoints(g.text))
								words.back().cps.push_back(cp);
						continue;
					}
					if (sep || words.empty()) {
						words.push_back(Word{{}, g.box.left, g.box.right});
						sep = false;
					}
					Word &w = words.back();
					for (uint32_t cp : CodePoints(g.text))
						w.cps.push_back(cp);
					w.left = std::min(w.left, g.box.left);
					w.right = std::max(w.right, g.box.right);
				}
				for (size_t i = 0; i < words.size(); i++) {
					Word &w = words[i];
					if (i + 1 < words.size())
						w.cps.push_back(' ');	// the space reaches to the next word
					double x0 = w.left * sx;
					double x1 = (i + 1 < words.size() ? words[i + 1].left : w.right) * sx;
					double natural = w.cps.size() * 0.5 * size;
					double tz = natural > 0 ? std::max(1.0, 100.0 * (x1 - x0) / natural) : 100;
					c << Num(tz) << " Tz 1 0 0 1 " << Num(x0) << ' ' << Num(base) << " Tm";
					int font = -1;
					std::string hex;
					auto flush = [&]() {
						if (!hex.empty())
							c << " <" << hex << "> Tj";
						hex.clear();
					};
					for (uint32_t cp : w.cps) {
						Codes::Code code = codes.Get(cp);
						if (code.font != font) {
							flush();
							font = code.font;
							c << " /F" << font << ' ' << Num(size) << " Tf";
						}
						char buf[4];
						snprintf(buf, sizeof buf, "%02X", code.code);
						hex += buf;
					}
					flush();
					c << '\n';
				}
			}
			c << "ET\n";
		}
		int contents = pdf.AddStream("", c.str(), true);
		int pg = pdf.Add("<</Type/Page/Parent " + std::to_string(pagesId) + " 0 R/MediaBox[0 0 " + Num(W) + ' ' + Num(H) +
			"]/Resources<</Font " + std::to_string(fontsDict) + " 0 R" + xobj + "/ProcSet[/PDF/Text/ImageB/ImageC/ImageI]>>/Contents " +
			std::to_string(contents) + " 0 R>>");
		pageIds.push_back(pg);
	}

	// fonts
	std::string fonts = "<<";
	for (size_t f = 0; f < codes.Fonts(); f++) {
		std::ostringstream cmap;
		const std::map<int, uint32_t> &fc = codes.FontCodes(f);
		cmap << "/CIDInit/ProcSet findresource begin\n12 dict begin\nbegincmap\n"
			"/CIDSystemInfo<</Registry(Adobe)/Ordering(UCS)/Supplement 0>>def\n"
			"/CMapName/Adobe-Identity-UCS def\n/CMapType 2 def\n"
			"1 begincodespacerange\n<00><FF>\nendcodespacerange\n";
		std::vector<std::pair<int, uint32_t>> entries(fc.begin(), fc.end());
		for (size_t i = 0; i < entries.size(); i += 100) {
			size_t n = std::min<size_t>(100, entries.size() - i);
			cmap << n << " beginbfchar\n";
			for (size_t k = i; k < i + n; k++) {
				char buf[40];
				uint32_t cp = entries[k].second;
				if (cp >= 0x10000)
					snprintf(buf, sizeof buf, "<%02X><%04X%04X>\n", entries[k].first,
						0xD800 + ((cp - 0x10000) >> 10), 0xDC00 + ((cp - 0x10000) & 0x3FF));
				else
					snprintf(buf, sizeof buf, "<%02X><%04X>\n", entries[k].first, cp);
				cmap << buf;
			}
			cmap << "endbfchar\n";
		}
		cmap << "endcmap\nCMapName currentdict/CMap defineresource pop\nend\nend\n";
		int toUni = pdf.AddStream("", cmap.str(), true);
		std::string procs = "<<", diffs = "[0", widths = "[";
		for (int i = 0; i < 256; i++) {
			procs += "/g" + std::to_string(i) + ' ' + std::to_string(glyph) + " 0 R";
			diffs += "/g" + std::to_string(i);
			widths += "500 ";
		}
		int font = pdf.Add("<</Type/Font/Subtype/Type3/Name/F" + std::to_string(f) +
			"/FontBBox[0 0 0 0]/FontMatrix[0.001 0 0 0.001 0 0]/CharProcs" + procs + ">>" +
			"/Encoding<</Type/Encoding/Differences" + diffs + "]>>/FirstChar 0/LastChar 255/Widths" + widths +
			"]/Resources<<>>/ToUnicode " + std::to_string(toUni) + " 0 R>>");
		fonts += "/F" + std::to_string(f) + ' ' + std::to_string(font) + " 0 R";
	}
	pdf.Set(fontsDict, fonts + ">>");

	std::string kids;
	for (int id : pageIds)
		kids += std::to_string(id) + " 0 R ";
	pdf.Set(pagesId, "<</Type/Pages/Kids[" + kids + "]/Count " + std::to_string(pageIds.size()) + ">>");
	pdf.Set(catalog, "<</Type/Catalog/Pages " + std::to_string(pagesId) + " 0 R>>");
	std::string info = "<</Producer(Cuneiform)/Creator(Cuneiform OCR)";
	if (!doc.title.empty())
		info += "/Title" + PdfString(doc.title);
	int infoId = pdf.Add(info + ">>");
	return WriteWholeFile(path, pdf.Finish(catalog, infoId), err);
}

} // namespace rdoc
