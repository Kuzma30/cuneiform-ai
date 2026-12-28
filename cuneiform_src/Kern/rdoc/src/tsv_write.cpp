// TSV as Tesseract writes it (tesseract ... tsv), so that programs reading
// Tesseract's word boxes read Cuneiform's: a row per page, block, paragraph,
// line and word, with 12 tab-separated fields
//   level page_num block_num par_num line_num word_num left top width height conf text
// Levels 1 (page) to 4 (line) have conf -1 and no text. A block is a paragraph
// of the page or of a table cell, in reading order; words are the runs of
// letters between spaces. Boxes are in the pixels of the page image.
// With 'charConfs' a 13th field, char_confs, gives each character's own
// confidence, comma-separated, one for each Unicode character of the text
// (-1 when unknown): what a reader marking uncertain letters needs.
#include "rdoc_own.h"

#include <algorithm>
#include <sstream>

namespace rdoc {

namespace {

struct Rect
{
	int left = 0, top = 0, right = 0, bottom = 0;
	bool any = false;
	void Add(const Box &b)
	{
		if (!b.Valid())
			return;
		if (!any) {
			left = b.left; top = b.top; right = b.right; bottom = b.bottom;
			any = true;
			return;
		}
		left = std::min(left, b.left);
		top = std::min(top, b.top);
		right = std::max(right, b.right);
		bottom = std::max(bottom, b.bottom);
	}
	void Add(const Rect &r)
	{
		if (!r.any)
			return;
		Box b;
		b.left = r.left; b.top = r.top; b.right = r.right; b.bottom = r.bottom;
		Add(b);
	}
};

struct Word
{
	std::string text;
	Rect box;
	int conf = 100;
	bool known = false;	// some letter had a confidence
	std::string confs;	// each character's, comma-separated
};

// The Unicode characters in a piece of UTF-8 (its bytes that start one).
int CodePoints(const std::string &s)
{
	int n = 0;
	for (unsigned char c : s)
		if ((c & 0xC0) != 0x80)
			n++;
	return n;
}

class TsvWriter
{
public:
	TsvWriter(std::ostringstream &o, bool charConfs) : o_(o), charConfs_(charConfs) {}

	void Page(const rdoc::Page &p, int number)
	{
		page_ = number;
		block_ = 0;
		Row(1, 0, 0, 0, 0, Rect{0, 0, std::max(p.imageWidth, 0), std::max(p.imageHeight, 0), true}, -1, "");
		for (const Section &s : p.sections)
			for (const Column &c : s.columns)
				Blocks(c.blocks);
	}

private:
	void Blocks(const std::vector<Block> &blocks)
	{
		for (const Block &b : blocks) {
			if (b.kind == Block::kParagraph)
				Paragraph(b.paragraph);
			else if (b.kind == Block::kTable && b.table)
				for (const Cell &c : b.table->cells)
					Blocks(c.blocks);
		}
	}

	static std::vector<Word> Words(const Line &l)
	{
		std::vector<Word> words;
		Word w;
		auto flush = [&] {
			if (!w.text.empty() && w.box.any)
				words.push_back(w);
			w = Word();
		};
		for (const Glyph &g : l.glyphs) {
			bool space = g.text.empty() || g.text == " " || g.text == "\t" ||
				g.text == "\xC2\xA0";	// no-break space
			if (space) {
				flush();
				continue;
			}
			w.text += g.text;
			w.box.Add(g.box);
			for (int k = CodePoints(g.text); k > 0; k--) {
				if (!w.confs.empty())
					w.confs += ',';
				w.confs += std::to_string(g.confidence >= 0 ? g.confidence : -1);
			}
			if (g.confidence >= 0) {
				w.conf = w.known ? std::min(w.conf, g.confidence) : g.confidence;
				w.known = true;
			}
		}
		flush();
		return words;
	}

	void Paragraph(const rdoc::Paragraph &p)
	{
		std::vector<std::vector<Word>> lines;
		Rect box;
		for (const Line &l : p.lines) {
			lines.push_back(Words(l));
			// the page's line: a word broken at its end keeps its hyphen,
			// as in Tesseract's TSV
			if (l.brokenWord && !lines.back().empty()) {
				Word &last = lines.back().back();
				last.text += '-';
				if (!last.confs.empty())
					last.confs += ',';
				last.confs += "-1";
			}
			for (const Word &w : lines.back())
				box.Add(w.box);
		}
		if (!box.any)
			return;
		++block_;
		Row(2, block_, 0, 0, 0, box, -1, "");
		Row(3, block_, 1, 0, 0, box, -1, "");
		int line = 0;
		for (const auto &words : lines) {
			Rect lb;
			for (const Word &w : words)
				lb.Add(w.box);
			if (!lb.any)
				continue;
			++line;
			Row(4, block_, 1, line, 0, lb, -1, "");
			int n = 0;
			for (const Word &w : words)
				Row(5, block_, 1, line, ++n, w.box, w.known ? w.conf : -1, w.text, w.confs);
		}
	}

	void Row(int level, int block, int par, int line, int word, const Rect &r, int conf, const std::string &text,
		const std::string &confs = std::string())
	{
		o_ << level << '\t' << page_ << '\t' << block << '\t' << par << '\t' << line << '\t' << word << '\t'
		   << r.left << '\t' << r.top << '\t' << r.right - r.left << '\t' << r.bottom - r.top << '\t'
		   << conf << '\t' << text;
		if (charConfs_)
			o_ << '\t' << confs;
		o_ << '\n';
	}

	std::ostringstream &o_;
	bool charConfs_;
	int page_ = 0, block_ = 0;
};

} // namespace

bool WriteTsv(const Document &doc, const std::string &path, std::string &err, bool charConfs)
{
	std::ostringstream o;
	o << "level\tpage_num\tblock_num\tpar_num\tline_num\tword_num\tleft\ttop\twidth\theight\tconf\ttext"
	  << (charConfs ? "\tchar_confs\n" : "\n");
	TsvWriter w(o, charConfs);
	for (size_t i = 0; i < doc.pages.size(); i++)
		w.Page(doc.pages[i], (int)i + 1);
	return WriteWholeFile(path, o.str(), err);
}

} // namespace rdoc
