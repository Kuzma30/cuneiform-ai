// DOCX (Office Open XML): paragraphs with their alignment, indents and
// character styles, tables with merged cells and borders, pictures, page
// sections with columns; each page starts a new page.
#include "rdoc_own.h"

#include <algorithm>
#include <sstream>

namespace rdoc {

namespace {

const char *FontName(Family f)
{
	switch (f) {
	case Family::Sans: return "Arial";
	case Family::Mono: return "Courier New";
	default: return "Times New Roman";
	}
}

class DocxBuilder
{
public:
	explicit DocxBuilder(ZipWriter &zip) : zip_(zip) {}
	void Body(const Document &doc);
	std::string Xml() const { return body_.str(); }
	std::string Rels() const { return rels_; }

private:
	void Blocks(const std::vector<Block> &blocks);
	void Paragraph(const rdoc::Paragraph &p);
	void Table(const rdoc::Table &t);
	void PictureParagraph(const rdoc::Picture &pic);
	void Run(const Style &s, const std::string &text);
	std::string SectPr(const Page &page, const Section &sec, bool newPage);

	ZipWriter &zip_;
	std::ostringstream body_;
	std::string rels_;
	int pictures_ = 0;
};

void DocxBuilder::Run(const Style &s, const std::string &text)
{
	if (text.empty())
		return;
	body_ << "<w:r><w:rPr><w:rFonts w:ascii=\"" << FontName(s.family) << "\" w:hAnsi=\"" << FontName(s.family)
		<< "\" w:cs=\"" << FontName(s.family) << "\"/>";
	if (s.bold)
		body_ << "<w:b/><w:bCs/>";
	if (s.italic)
		body_ << "<w:i/><w:iCs/>";
	body_ << "<w:sz w:val=\"" << s.halfPoints << "\"/><w:szCs w:val=\"" << s.halfPoints << "\"/>";
	if (s.underline)	// after the size: Word keeps to the schema's order
		body_ << "<w:u w:val=\"single\"/>";
	body_ << "</w:rPr>";
	body_ << "<w:t xml:space=\"preserve\">" << XmlEscape(text) << "</w:t></w:r>";
}

void DocxBuilder::Paragraph(const rdoc::Paragraph &p)
{
	body_ << "<w:p><w:pPr>";
	if (p.spaceBefore || p.spaceAfter)
		body_ << "<w:spacing w:before=\"" << std::max(0, p.spaceBefore) << "\" w:after=\"" << std::max(0, p.spaceAfter) << "\"/>";
	if (p.leftIndent || p.rightIndent || p.firstIndent) {
		body_ << "<w:ind w:left=\"" << std::max(0, p.leftIndent) << "\" w:right=\"" << std::max(0, p.rightIndent) << '"';
		if (p.firstIndent > 0)
			body_ << " w:firstLine=\"" << p.firstIndent << '"';
		else if (p.firstIndent < 0)
			body_ << " w:hanging=\"" << -p.firstIndent << '"';
		body_ << "/>";
	}
	thread_local static const char *jc[] = {"left", "right", "center", "both"};
	body_ << "<w:jc w:val=\"" << jc[(int)p.align] << "\"/></w:pPr>";
	for (size_t li = 0; li < p.lines.size(); li++) {
		const Line &ln = p.lines[li];
		std::string text;
		Style style;
		bool have = false;
		for (const Glyph &g : ln.glyphs) {
			if (have && g.style != style && g.text != " ") {
				Run(style, text);
				text.clear();
				have = false;
			}
			if (!have && g.text != " ") {
				style = g.style;
				have = true;
			}
			text += g.text;
		}
		if (!text.empty())
			Run(have ? style : Style(), text);
		if (ln.hardBreak && li + 1 < p.lines.size())
			body_ << "<w:r><w:br/></w:r>";
	}
	body_ << "</w:p>";
}

void DocxBuilder::PictureParagraph(const rdoc::Picture &pic)
{
	if (pic.image.Empty())
		return;
	int n = ++pictures_;
	std::string name = "media/image" + std::to_string(n) + ".png";
	zip_.Add("word/" + name, EncodePng(pic.image), false);
	std::string rid = "rIdImg" + std::to_string(n);
	rels_ += "<Relationship Id=\"" + rid + "\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" Target=\"" + name + "\"/>";
	int wTw = pic.widthTw, hTw = pic.heightTw;
	if (wTw <= 0 || hTw <= 0) {
		int dx = pic.image.DpiX() > 0 ? pic.image.DpiX() : 300, dy = pic.image.DpiY() > 0 ? pic.image.DpiY() : 300;
		wTw = pic.image.Width() * 1440 / dx;
		hTw = pic.image.Height() * 1440 / dy;
	}
	long long cx = (long long)wTw * 635, cy = (long long)hTw * 635;	// EMU
	body_ << "<w:p><w:r><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\">"
		<< "<wp:extent cx=\"" << cx << "\" cy=\"" << cy << "\"/><wp:docPr id=\"" << n << "\" name=\"Picture " << n << "\"/>"
		<< "<a:graphic xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\">"
		<< "<a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
		<< "<pic:pic xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
		<< "<pic:nvPicPr><pic:cNvPr id=\"" << n << "\" name=\"image" << n << ".png\"/><pic:cNvPicPr/></pic:nvPicPr>"
		<< "<pic:blipFill><a:blip r:embed=\"" << rid << "\"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill>"
		<< "<pic:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"" << cx << "\" cy=\"" << cy << "\"/></a:xfrm>"
		<< "<a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></pic:spPr></pic:pic></a:graphicData></a:graphic>"
		<< "</wp:inline></w:drawing></w:r></w:p>";
}

void DocxBuilder::Table(const rdoc::Table &t)
{
	int rows = (int)t.rowHeights.size(), cols = (int)t.colWidths.size();
	if (rows == 0 || cols == 0)
		return;
	std::vector<int> owner((size_t)rows * cols, -1);
	for (size_t i = 0; i < t.cells.size(); i++) {
		const Cell &c = t.cells[i];
		for (int r = c.row; r < c.row + c.rows && r < rows; r++)
			for (int k = c.col; k < c.col + c.cols && k < cols; k++)
				owner[(size_t)r * cols + k] = (int)i;
	}
	int total = 0;
	for (int w : t.colWidths)
		total += w;
	body_ << "<w:tbl><w:tblPr><w:tblW w:w=\"" << total << "\" w:type=\"dxa\"/><w:tblLayout w:type=\"fixed\"/>"
		<< "<w:tblCellMar><w:left w:w=\"60\" w:type=\"dxa\"/><w:right w:w=\"60\" w:type=\"dxa\"/></w:tblCellMar></w:tblPr><w:tblGrid>";
	for (int w : t.colWidths)
		body_ << "<w:gridCol w:w=\"" << w << "\"/>";
	body_ << "</w:tblGrid>";
	for (int r = 0; r < rows; r++) {
		body_ << "<w:tr><w:trPr><w:trHeight w:val=\"" << std::max(0, t.rowHeights[r]) << "\"/></w:trPr>";
		for (int k = 0; k < cols;) {
			int id = owner[(size_t)r * cols + k];
			if (id < 0) {	// a hole: an empty cell
				body_ << "<w:tc><w:tcPr><w:tcW w:w=\"" << t.colWidths[k] << "\" w:type=\"dxa\"/></w:tcPr><w:p/></w:tc>";
				k++;
				continue;
			}
			const Cell &c = t.cells[id];
			int span = std::min(c.cols, cols - k);
			int width = 0;
			for (int j = k; j < k + span; j++)
				width += t.colWidths[j];
			body_ << "<w:tc><w:tcPr><w:tcW w:w=\"" << width << "\" w:type=\"dxa\"/>";
			if (span > 1)
				body_ << "<w:gridSpan w:val=\"" << span << "\"/>";
			if (c.rows > 1)
				body_ << (r == c.row ? "<w:vMerge w:val=\"restart\"/>" : "<w:vMerge/>");
			thread_local static const char *side[] = {"left", "right", "top", "bottom"};
			body_ << "<w:tcBorders>";
			for (int s : {2, 0, 3, 1})
				body_ << "<w:" << side[s] << (c.border[s] ? " w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"000000\"/>" : " w:val=\"nil\"/>");
			body_ << "</w:tcBorders></w:tcPr>";
			if (r == c.row) {
				Blocks(c.blocks);
				if (c.blocks.empty() || c.blocks.back().kind != Block::kParagraph)
					body_ << "<w:p/>";	// a cell ends with a paragraph
			} else
				body_ << "<w:p/>";
			body_ << "</w:tc>";
			k += span;
		}
		body_ << "</w:tr>";
	}
	body_ << "</w:tbl>";
}

void DocxBuilder::Blocks(const std::vector<Block> &blocks)
{
	for (const Block &b : blocks) {
		switch (b.kind) {
		case Block::kParagraph:
			Paragraph(b.paragraph);
			break;
		case Block::kTable:
			if (b.table)
				Table(*b.table);
			break;
		case Block::kPicture:
			if (b.picture)
				PictureParagraph(*b.picture);
			break;
		}
	}
}

std::string DocxBuilder::SectPr(const Page &page, const Section &sec, bool newPage)
{
	std::ostringstream s;
	s << "<w:sectPr><w:type w:val=\"" << (newPage ? "nextPage" : "continuous") << "\"/>"
		<< "<w:pgSz w:w=\"" << page.widthTw << "\" w:h=\"" << page.heightTw << '"';
	if (page.widthTw > page.heightTw)
		s << " w:orient=\"landscape\"";
	s << "/><w:pgMar w:top=\"" << page.marginTopTw << "\" w:right=\"" << page.marginRightTw << "\" w:bottom=\""
		<< page.marginBottomTw << "\" w:left=\"" << page.marginLeftTw << "\" w:header=\"0\" w:footer=\"0\" w:gutter=\"0\"/>";
	if (sec.columns.size() > 1) {
		s << "<w:cols w:num=\"" << sec.columns.size() << "\" w:equalWidth=\"0\">";
		for (const Column &c : sec.columns)
			s << "<w:col w:w=\"" << std::max(c.widthTw, 360) << "\" w:space=\"" << std::max(c.spacingTw, 0) << "\"/>";
		s << "</w:cols>";
	}
	s << "</w:sectPr>";
	return s.str();
}

void DocxBuilder::Body(const Document &doc)
{
	// A section's properties go with its last paragraph, the last
	// section's with the body; 'type' tells how a section starts.
	struct Ref { const Page *page; const Section *sec; bool first; };
	std::vector<Ref> secs;
	thread_local static const Section empty;
	for (const Page &p : doc.pages) {
		if (p.sections.empty())
			secs.push_back(Ref{&p, &empty, true});
		for (size_t i = 0; i < p.sections.size(); i++)
			secs.push_back(Ref{&p, &p.sections[i], i == 0});
	}
	for (size_t i = 0; i < secs.size(); i++) {
		const Section &sec = *secs[i].sec;
		for (size_t c = 0; c < sec.columns.size(); c++) {
			Blocks(sec.columns[c].blocks);
			if (c + 1 < sec.columns.size())
				body_ << "<w:p><w:r><w:br w:type=\"column\"/></w:r></w:p>";
		}
		std::string pr = SectPr(*secs[i].page, sec, secs[i].first);
		if (i + 1 < secs.size())
			body_ << "<w:p><w:pPr>" << pr << "</w:pPr></w:p>";
		else
			body_ << pr;
	}
}

} // namespace

bool WriteDocx(const Document &doc, const std::string &path, std::string &err)
{
	ZipWriter zip;
	zip.Add("[Content_Types].xml",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
		"<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
		"<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
		"<Default Extension=\"png\" ContentType=\"image/png\"/>"
		"<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
		"<Override PartName=\"/word/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/>"
		"<Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/>"
		"<Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\"/>"
		"</Types>");
	zip.Add("_rels/.rels",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		"<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/>"
		"<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>"
		"<Relationship Id=\"rId3\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/extended-properties\" Target=\"docProps/app.xml\"/>"
		"</Relationships>");
	zip.Add("docProps/core.xml",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" "
		"xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><dc:title>" + XmlEscape(doc.title) + "</dc:title>"
		"<dc:creator>Cuneiform</dc:creator></cp:coreProperties>");
	zip.Add("docProps/app.xml",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<Properties xmlns=\"http://schemas.openxmlformats.org/officeDocument/2006/extended-properties\">"
		"<Application>Cuneiform</Application><Pages>" + std::to_string(doc.pages.size()) + "</Pages></Properties>");
	std::string lang = doc.pages.empty() || doc.pages[0].language.empty() ? "en" : doc.pages[0].language;
	zip.Add("word/styles.xml",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">"
		"<w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii=\"Times New Roman\" w:hAnsi=\"Times New Roman\" w:cs=\"Times New Roman\"/>"
		"<w:sz w:val=\"24\"/><w:szCs w:val=\"24\"/><w:lang w:val=\"" + lang + "\"/></w:rPr></w:rPrDefault>"
		"<w:pPrDefault><w:pPr><w:spacing w:after=\"0\" w:line=\"240\" w:lineRule=\"auto\"/></w:pPr></w:pPrDefault></w:docDefaults>"
		"<w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/></w:style>"
		"<w:style w:type=\"table\" w:default=\"1\" w:styleId=\"TableNormal\"><w:name w:val=\"Normal Table\"/>"
		"<w:tblPr><w:tblCellMar><w:left w:w=\"108\" w:type=\"dxa\"/><w:right w:w=\"108\" w:type=\"dxa\"/></w:tblCellMar></w:tblPr></w:style>"
		"</w:styles>");

	DocxBuilder b(zip);
	b.Body(doc);
	zip.Add("word/document.xml",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" "
		"xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" "
		"xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\"><w:body>" + b.Xml() +
		"</w:body></w:document>");
	zip.Add("word/_rels/document.xml.rels",
		"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
		"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		"<Relationship Id=\"rIdStyles\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>" +
		b.Rels() + "</Relationships>");
	return WriteWholeFile(path, zip.Finish(), err);
}

} // namespace rdoc
