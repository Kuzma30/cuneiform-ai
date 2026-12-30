// LaTeX: an article with the recognized text; tables as tabular with
// \multicolumn / \multirow and the borders they had, pictures as PNG files
// next to the .tex (<stem>_files/), columns with multicol, one page per page.
// Runs with pdflatex (inputenc, fontenc T1/T2A) or with xelatex/lualatex
// (fontspec).
#include "rdoc_own.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <sstream>

namespace rdoc {

namespace {

const char *BabelName(const std::string &iso)
{
	thread_local static const std::map<std::string, const char *> names = {
		{"en", "english"}, {"de", "ngerman"}, {"fr", "french"}, {"ru", "russian"}, {"sv", "swedish"},
		{"es", "spanish"}, {"it", "italian"}, {"uk", "ukrainian"}, {"sr", "serbianc"}, {"hr", "croatian"},
		{"pl", "polish"}, {"da", "danish"}, {"pt", "portuguese"}, {"nl", "dutch"}, {"cs", "czech"},
		{"ro", "romanian"}, {"hu", "magyar"}, {"bg", "bulgarian"}, {"sl", "slovene"}, {"lv", "latvian"},
		{"lt", "lithuanian"}, {"et", "estonian"}, {"tr", "turkish"}};
	auto it = names.find(iso);
	return it == names.end() ? nullptr : it->second;
}

std::string Pt(double twips)
{
	char buf[32];
	snprintf(buf, sizeof buf, "%.1fpt", twips / 20.0);
	return buf;
}

std::string Escape(const std::string &s)
{
	std::string r;
	char prev = 0;
	for (char c : s) {
		switch (c) {
		case '\\': r += "\\textbackslash{}"; break;
		case '{': r += "\\{"; break;
		case '}': r += "\\}"; break;
		case '$': r += "\\$"; break;
		case '&': r += "\\&"; break;
		case '#': r += "\\#"; break;
		case '%': r += "\\%"; break;
		case '_': r += "\\_"; break;
		case '^': r += "\\textasciicircum{}"; break;
		case '~': r += "\\textasciitilde{}"; break;
		case '<': r += "\\textless{}"; break;
		case '>': r += "\\textgreater{}"; break;
		case '|': r += "\\textbar{}"; break;
		case '"': r += "\\textquotedbl{}"; break;
		case '-':
			r += prev == '-' ? "{}-" : "-";	// no -- ligatures the page did not have
			break;
		case '\t': r += ' '; break;
		default:
			if ((unsigned char)c >= 0x20)
				r += c;
		}
		prev = c;
	}
	return r;
}

class LatexBuilder
{
public:
	// the pictures' folder is named after the stem, without the characters
	// TeX reads specially in a file name (%, # and & would break it)
	LatexBuilder(const std::string &dir, const std::string &stem) : dir_(dir), stem_(stem)
	{
		for (char &c : stem_)
			if (strchr("%#&{}\\~^$", c))
				c = '_';
	}
	bool Build(const Document &doc, std::string &out, std::string &err);

private:
	void Blocks(const std::vector<Block> &blocks, double width, bool inCell = false);
	void Paragraph(const rdoc::Paragraph &p, bool inCell);
	void Table(const rdoc::Table &t, double width);
	bool Picture(const rdoc::Picture &pic, double width);
	std::string Runs(const Line &ln, bool inCell);
	std::string SizeCommand(int halfPoints) const;

	std::string dir_, stem_;
	std::ostringstream o_;
	int baseSize_ = 24;
	int pictures_ = 0;
	std::string err_;
};

std::string LatexBuilder::SizeCommand(int hp) const
{
	// the sizes the formatter guesses vary: only clear headings and small print
	double r = (double)hp / baseSize_;
	if (r < 0.7) return "\\small";
	if (r <= 1.45) return "";
	if (r <= 1.8) return "\\Large";
	if (r <= 2.2) return "\\LARGE";
	return "\\huge";
}

std::string LatexBuilder::Runs(const Line &ln, bool inCell)
{
	std::string out, text;
	Style style;
	bool have = false;
	auto flush = [&]() {
		if (text.empty())
			return;
		std::string t = Escape(text);
		// the document's fonts, not the ones the recognizer guessed
		if (have) {
			if (style.bold) t = "\\textbf{" + t + "}";
			if (style.italic) t = "\\textit{" + t + "}";
			if (style.underline) t = "\\underline{" + t + "}";
			std::string size = inCell ? std::string() : SizeCommand(style.halfPoints);
			if (!size.empty()) t = "{" + size + " " + t + "}";
		}
		out += t;
		text.clear();
	};
	for (const Glyph &g : ln.glyphs) {
		if (g.text == " ") {
			text += ' ';
			continue;
		}
		if (have && g.style != style)
			flush();
		style = g.style;
		have = true;
		text += g.text;
	}
	flush();
	return out;
}

void LatexBuilder::Paragraph(const rdoc::Paragraph &p, bool inCell)
{
	if (p.Empty())
		return;
	std::string body;
	bool any = false, breakPending = false;
	for (const Line &ln : p.lines) {
		std::string t = Runs(ln, inCell);
		size_t a = t.find_first_not_of(' ');
		if (a == std::string::npos) {
			breakPending = breakPending || ln.hardBreak;
			continue;
		}
		if (breakPending && any)
			body += "\\\\\n";
		else if (any && body.back() != ' ')
			body += ' ';
		body += any ? t : t.substr(a);
		any = true;
		breakPending = ln.hardBreak;
	}
	while (!body.empty() && body.back() == ' ')
		body.pop_back();
	std::string pre;
	switch (p.align) {
	case Align::Center: pre = "\\centering "; break;
	case Align::Right: pre = "\\raggedleft "; break;
	case Align::Left: pre = "\\raggedright "; break;
	default: break;
	}
	if (p.leftIndent > 0 && !inCell)
		pre += "\\leftskip=" + Pt(p.leftIndent) + "\\relax ";
	if (p.firstIndent > 0 && !inCell)
		pre += "\\hspace*{" + Pt(p.firstIndent) + "}";
	if (pre.empty())
		o_ << body << "\n\n";
	else
		o_ << "{" << pre << body << "\\par}\n\n";
}

bool LatexBuilder::Picture(const rdoc::Picture &pic, double width)
{
	if (pic.image.Empty())
		return true;
	std::string rel = stem_ + "_files/pict" + std::to_string(++pictures_) + ".png";
	std::error_code ec;
	std::filesystem::create_directories(std::filesystem::path(dir_) / (stem_ + "_files"), ec);
	Bytes png = EncodePng(pic.image);
	if (!WriteWholeFile((std::filesystem::path(dir_) / rel).string(), std::string(png.begin(), png.end()), err_))
		return false;
	double w = pic.widthTw;
	if (w <= 0) {
		int dx = pic.image.DpiX() > 0 ? pic.image.DpiX() : 300;
		w = pic.image.Width() * 1440.0 / dx;
	}
	o_ << "\\noindent\\includegraphics[width=" << Pt(std::min(w, width)) << "]{" << rel << "}\n\n";
	return true;
}

void LatexBuilder::Table(const rdoc::Table &t, double width)
{
	int rows = (int)t.rowHeights.size(), cols = (int)t.colWidths.size();
	if (!rows || !cols)
		return;
	std::vector<int> owner((size_t)rows * cols, -1);
	for (size_t i = 0; i < t.cells.size(); i++) {
		const Cell &c = t.cells[i];
		for (int r = c.row; r < c.row + c.rows && r < rows; r++)
			for (int k = c.col; k < c.col + c.cols && k < cols; k++)
				owner[(size_t)r * cols + k] = (int)i;
	}
	auto at = [&](int r, int k) -> const Cell * {
		if (r < 0 || r >= rows || k < 0 || k >= cols)
			return nullptr;
		int id = owner[(size_t)r * cols + k];
		return id < 0 ? nullptr : &t.cells[id];
	};
	// widths, fitted to the space there is
	double total = 0;
	for (int w : t.colWidths)
		total += w;
	double scale = total > width && total > 0 ? width / total : 1;
	const double pad = 240;	// 2 \tabcolsep, in twips
	auto spanWidth = [&](int k, int n) {
		double w = 0;
		for (int j = k; j < k + n && j < cols; j++)
			w += t.colWidths[j] * scale;
		return std::max(200.0, w - pad);
	};
	// horizontal rule above row r (r == rows: below the last)
	auto rule = [&](int r) {
		std::vector<bool> on(cols, false);
		for (int k = 0; k < cols; k++) {
			const Cell *up = at(r - 1, k), *down = at(r, k);
			if (up == down && up)
				continue;	// inside a merged cell
			on[k] = (up && up->row + up->rows - 1 == r - 1 && up->border[3]) || (down && down->row == r && down->border[2]);
		}
		if (std::all_of(on.begin(), on.end(), [](bool b) { return b; }))
			return std::string("\\hline\n");
		std::string s;
		for (int k = 0; k < cols;) {
			if (!on[k]) { k++; continue; }
			int e = k;
			while (e + 1 < cols && on[e + 1])
				e++;
			s += "\\cline{" + std::to_string(k + 1) + "-" + std::to_string(e + 1) + "}";
			k = e + 1;
		}
		return s.empty() ? s : s + "\n";
	};
	o_ << "\\noindent\\begin{tabular}{";
	for (int k = 0; k < cols; k++)
		o_ << "p{" << Pt(spanWidth(k, 1)) << "}";
	o_ << "}\n" << rule(0);
	for (int r = 0; r < rows; r++) {
		bool first = true;
		for (int k = 0; k < cols;) {
			const Cell *c = at(r, k);
			int span = c ? std::min(c->cols, cols - k) : 1;
			if (!first)
				o_ << " & ";
			first = false;
			const Cell *left = at(r, k - 1);
			bool leftBar = c && c->border[0] && (k == 0 || !left || !left->border[1]);
			bool rightBar = c && c->border[1];
			std::string spec = std::string(leftBar ? "|" : "") + "p{" + Pt(spanWidth(k, span)) + "}" + (rightBar ? "|" : "");
			std::string content;
			if (c && c->row == r) {
				std::ostringstream save;
				save.swap(o_);
				Blocks(c->blocks, spanWidth(k, span), true);
				std::string inner = o_.str();
				o_.swap(save);
				while (!inner.empty() && (inner.back() == '\n' || inner.back() == ' '))
					inner.pop_back();
				// paragraphs in a cell: \par is fine in p{}; not in \multirow
				if (c->rows > 1) {
					size_t p;
					while ((p = inner.find("\n\n")) != std::string::npos)
						inner.replace(p, 2, "\\newline ");
					content = "\\multirow{" + std::to_string(c->rows) + "}{" + Pt(spanWidth(k, span)) + "}{" + inner + "}";
				} else
					content = inner;
			}
			o_ << "\\multicolumn{" << span << "}{" << spec << "}{" << content << "}";
			k += span;
		}
		o_ << " \\\\\n" << rule(r + 1);
	}
	o_ << "\\end{tabular}\n\n";
}

void LatexBuilder::Blocks(const std::vector<Block> &blocks, double width, bool inCell)
{
	for (const Block &b : blocks) {
		switch (b.kind) {
		case Block::kParagraph: Paragraph(b.paragraph, inCell); break;
		case Block::kTable: if (b.table) Table(*b.table, width); break;
		case Block::kPicture: if (b.picture && !Picture(*b.picture, width)) return; break;
		}
	}
}

bool LatexBuilder::Build(const Document &doc, std::string &out, std::string &err)
{
	// the usual size, for relative sizes
	std::map<int, size_t> sizes;
	bool cyrillic = false;
	std::set<std::string> langs;
	std::function<void(const std::vector<Block> &)> scan = [&](const std::vector<Block> &bs) {
		for (const Block &b : bs) {
			if (b.kind == Block::kParagraph)
				for (const Line &l : b.paragraph.lines)
					for (const Glyph &g : l.glyphs) {
						if (g.text != " ")
							sizes[g.style.halfPoints]++;
						for (unsigned char ch : g.text)
							cyrillic = cyrillic || ch == 0xD0 || ch == 0xD1 || ch == 0xD2 || ch == 0xD3;
					}
			else if (b.kind == Block::kTable && b.table)
				for (const Cell &c : b.table->cells)
					scan(c.blocks);
		}
	};
	for (const Page &p : doc.pages) {
		for (const Section &s : p.sections)
			for (const Column &c : s.columns)
				scan(c.blocks);
		if (BabelName(p.language))
			langs.insert(p.language);
	}
	size_t best = 0;
	for (auto &kv : sizes)
		if (kv.second > best) {
			best = kv.second;
			baseSize_ = kv.first;
		}
	int pt = baseSize_ <= 21 ? 10 : baseSize_ <= 23 ? 11 : 12;

	const Page *first = doc.pages.empty() ? nullptr : &doc.pages[0];
	Page def;
	if (!first)
		first = &def;
	std::string main = BabelName(first->language) ? first->language : "en";
	langs.insert("en");
	std::string babel;
	for (const std::string &l : langs)
		if (l != main)
			babel += std::string(BabelName(l)) + ",";
	babel += BabelName(main);

	o_ << "% Recognized by Cuneiform\n"
		<< "\\documentclass[" << pt << "pt]{article}\n"
		<< "\\usepackage[paperwidth=" << Pt(first->widthTw) << ",paperheight=" << Pt(first->heightTw)
		<< ",left=" << Pt(first->marginLeftTw) << ",right=" << Pt(first->marginRightTw)
		<< ",top=" << Pt(first->marginTopTw) << ",bottom=" << Pt(first->marginBottomTw) << "]{geometry}\n"
		<< "\\usepackage{iftex}\n"
		<< "\\ifPDFTeX\n"
		<< "  \\usepackage[" << (cyrillic ? "T2A," : "") << "T1]{fontenc}\n"
		<< "  \\usepackage[utf8]{inputenc}\n"
		<< "\\else\n"
		<< "  \\usepackage{fontspec}\n"
		<< (cyrillic ? "  \\IfFontExistsTF{CMU Serif}{\\setmainfont{CMU Serif}}{}\n" : "")
		<< "\\fi\n"
		<< "\\usepackage[" << babel << "]{babel}\n"
		<< "\\usepackage{graphicx}\n\\usepackage{multirow}\n\\usepackage{multicol}\n\\usepackage{array}\n"
		<< "\\setlength{\\parindent}{0pt}\n\\setlength{\\parskip}{0.5\\baselineskip}\n"
		<< "\\pagestyle{empty}\n";
	if (!doc.title.empty())
		o_ << "\\title{" << Escape(doc.title) << "}\n";
	o_ << "\\begin{document}\n\n";
	for (size_t pi = 0; pi < doc.pages.size(); pi++) {
		const Page &p = doc.pages[pi];
		if (pi)
			o_ << "\\clearpage\n\n";
		double textWidth = p.widthTw - p.marginLeftTw - p.marginRightTw;
		for (const Section &s : p.sections) {
			size_t n = s.columns.size();
			if (n > 1)
				o_ << "\\begin{multicols}{" << n << "}\n";
			for (size_t c = 0; c < n; c++) {
				double w = n > 1 ? (s.columns[c].widthTw > 0 ? s.columns[c].widthTw : textWidth / n) : textWidth;
				Blocks(s.columns[c].blocks, w);
				if (!err_.empty()) {
					err = err_;
					return false;
				}
				if (n > 1 && c + 1 < n)
					o_ << "\\columnbreak\n\n";
			}
			if (n > 1)
				o_ << "\\end{multicols}\n\n";
		}
	}
	o_ << "\\end{document}\n";
	out = o_.str();
	return true;
}

} // namespace

bool WriteLatex(const Document &doc, const std::string &path, std::string &err)
{
	std::filesystem::path p(path);
	std::string dir = p.parent_path().string();
	if (dir.empty())
		dir = ".";
	LatexBuilder b(dir, p.stem().string());
	std::string out;
	if (!b.Build(doc, out, err))
		return false;
	return WriteWholeFile(path, out, err);
}

} // namespace rdoc
