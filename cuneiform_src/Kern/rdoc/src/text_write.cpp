// Plain text and HTML of a document, for pages made of the user's zones
// (cuneiform --zones), which are a document of blocks and not Cuneiform's
// own edited page.
//
// WriteText: a line of text a line of the page, a blank line after each
//   paragraph, a table's rows a line each with tabs between the cells (a
//   cell's paragraphs joined by spaces); pages apart by form feeds.
// WriteHtml: paragraphs, tables (with their spans, ruled) and pictures (PNG,
//   in the file itself as data: URLs); pages apart by rules.
#include "rdoc_own.h"

#include <cstdio>

namespace rdoc {

namespace {

bool IsBlank(const Glyph &g)
{
	return g.text.empty() || g.text == " " || g.text == "\t" || g.text == "\xC2\xA0";
}

std::string PlainLine(const Line &l)
{
	std::string t;
	for (const Glyph &g : l.glyphs) {
		if (IsBlank(g)) {
			if (!t.empty() && t.back() != ' ')
				t += ' ';
		} else
			t += g.text;
	}
	while (!t.empty() && t.back() == ' ')
		t.pop_back();
	return t;
}

std::string CellText(const std::vector<Block> &blocks)
{
	std::string s;
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph)
			for (const Line &l : b.paragraph.lines) {
				std::string t = PlainLine(l);
				if (t.empty())
					continue;
				if (!s.empty())
					s += ' ';
				s += t;
			}
		else if (b.kind == Block::kTable && b.table)
			for (const Cell &c : b.table->cells) {
				std::string t = CellText(c.blocks);
				if (t.empty())
					continue;
				if (!s.empty())
					s += ' ';
				s += t;
			}
	}
	return s;
}

void BlocksText(const std::vector<Block> &blocks, std::string &out)
{
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph) {
			bool any = false;
			for (const Line &l : b.paragraph.lines) {
				std::string t = PlainLine(l);
				if (t.empty())
					continue;
				out += t + "\n";
				any = true;
			}
			if (any)
				out += "\n";
		} else if (b.kind == Block::kTable && b.table) {
			int row = -1;
			for (const Cell &c : b.table->cells) {
				if (c.row != row) {
					if (row >= 0)
						out += "\n";
					row = c.row;
				} else
					out += "\t";
				out += CellText(c.blocks);
			}
			if (row >= 0)
				out += "\n\n";
		}
	}
}

std::string Html(const std::string &s)
{
	std::string o;
	for (char c : s) {
		if (c == '&')
			o += "&amp;";
		else if (c == '<')
			o += "&lt;";
		else if (c == '>')
			o += "&gt;";
		else if (c == '"')
			o += "&quot;";
		else
			o += c;
	}
	return o;
}

std::string Base64(const Bytes &b)
{
	thread_local static const char *digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string o;
	o.reserve((b.size() + 2) / 3 * 4);
	for (size_t i = 0; i < b.size(); i += 3) {
		uint32_t v = b[i] << 16 | (i + 1 < b.size() ? b[i + 1] << 8 : 0) | (i + 2 < b.size() ? b[i + 2] : 0);
		o += digits[v >> 18 & 63];
		o += digits[v >> 12 & 63];
		o += i + 1 < b.size() ? digits[v >> 6 & 63] : '=';
		o += i + 2 < b.size() ? digits[v & 63] : '=';
	}
	return o;
}

void BlocksHtml(const std::vector<Block> &blocks, std::string &out)
{
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph) {
			std::string p;
			for (const Line &l : b.paragraph.lines) {
				std::string t = PlainLine(l);
				if (t.empty())
					continue;
				if (!p.empty())
					p += "<br>\n";
				p += Html(t);
			}
			if (!p.empty())
				out += "<p>" + p + "</p>\n";
		} else if (b.kind == Block::kTable && b.table) {
			out += "<table>\n";
			int row = -1;
			for (const Cell &c : b.table->cells) {
				if (c.row != row) {
					out += row >= 0 ? "</tr>\n<tr>" : "<tr>";
					row = c.row;
				}
				out += "<td";
				if (c.rows > 1)
					out += " rowspan=\"" + std::to_string(c.rows) + "\"";
				if (c.cols > 1)
					out += " colspan=\"" + std::to_string(c.cols) + "\"";
				out += ">";
				std::string inner;
				BlocksHtml(c.blocks, inner);
				// a cell of one paragraph without its <p>
				if (inner.compare(0, 3, "<p>") == 0 && inner.find("<p>", 3) == std::string::npos)
					inner = inner.substr(3, inner.size() - 3 - 5);
				out += inner + "</td>";
			}
			out += row >= 0 ? "</tr>\n</table>\n" : "</table>\n";
		} else if (b.kind == Block::kPicture && b.picture && !b.picture->image.Empty()) {
			Bytes png = EncodePng(b.picture->image);
			if (png.empty())
				continue;
			int w = b.picture->image.Width(), dpi = b.picture->image.DpiX() > 0 ? b.picture->image.DpiX() : 300;
			// shown at its size on paper (96 CSS pixels an inch)
			out += "<p><img alt=\"\" style=\"max-width:100%;width:" + std::to_string(w * 96 / dpi) +
				"px\" src=\"data:image/png;base64," + Base64(png) + "\"></p>\n";
		}
	}
}

bool Save(const std::string &text, const std::string &path, std::string &err)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) {
		err = "cannot write " + path;
		return false;
	}
	bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
	ok = fclose(f) == 0 && ok;
	if (!ok)
		err = "cannot write " + path;
	return ok;
}

} // namespace

bool WriteText(const Document &doc, const std::string &path, std::string &err)
{
	std::string out;
	for (size_t i = 0; i < doc.pages.size(); i++) {
		if (i > 0)
			out += "\f";
		for (const Section &s : doc.pages[i].sections)
			for (const Column &c : s.columns)
				BlocksText(c.blocks, out);
	}
	return Save(out, path, err);
}

bool WriteHtml(const Document &doc, const std::string &path, std::string &err)
{
	std::string out = "<!DOCTYPE html>\n<html";
	if (!doc.pages.empty() && !doc.pages[0].language.empty())
		out += " lang=\"" + Html(doc.pages[0].language) + "\"";
	out += ">\n<head>\n<meta charset=\"utf-8\">\n<title>" + Html(doc.title) + "</title>\n"
		"<style>table{border-collapse:collapse}td{border:1px solid #888;padding:2px 6px;vertical-align:top}</style>\n"
		"</head>\n<body>\n";
	for (size_t i = 0; i < doc.pages.size(); i++) {
		if (i > 0)
			out += "<hr>\n";
		for (const Section &s : doc.pages[i].sections)
			for (const Column &c : s.columns)
				BlocksHtml(c.blocks, out);
	}
	out += "</body>\n</html>\n";
	return Save(out, path, err);
}

} // namespace rdoc
