// The cells of tables, and a page made one table.
//
// WriteCells: one tab-separated row per logical cell of each table, row by row
//   page table row col rows cols left top width height text
// row and col count from 0, rows and cols are the cell's span; the box, in
// the pixels of the page image, is that of the cell's letters (all -1 for an
// empty cell); the text has the cell's lines joined by spaces and its
// paragraphs by \n, with '\', tab and newline written \\, \t and \n.
//
// MakeOneTable: for a page known to be a table (a block a user marked so):
// the largest table Cuneiform found keeps its cells and what lies outside it
// becomes rows across the whole table, above or below; without a table found
// one is made from the words: lines side by side make a row, and runs of
// words apart by more than a letter's height make columns where they line up.
#include "rdoc_own.h"

#include <algorithm>
#include <climits>
#include <sstream>

namespace rdoc {

namespace {

void Add(Box &to, const Box &b)
{
	if (!b.Valid())
		return;
	if (!to.Valid()) {
		to = b;
		return;
	}
	to.left = std::min(to.left, b.left);
	to.top = std::min(to.top, b.top);
	to.right = std::max(to.right, b.right);
	to.bottom = std::max(to.bottom, b.bottom);
}

bool IsSpace(const Glyph &g)
{
	return g.text.empty() || g.text == " " || g.text == "\t" || g.text == "\xC2\xA0";
}

Box BlocksBox(const std::vector<Block> &blocks);

Box ParagraphBox(const Paragraph &p)
{
	Box b;
	for (const Line &l : p.lines)
		Add(b, l.BoundingBox());
	return b;
}

Box BlockBox(const Block &b)
{
	if (b.kind == Block::kParagraph)
		return ParagraphBox(b.paragraph);
	Box box;
	if (b.kind == Block::kTable && b.table)
		for (const Cell &c : b.table->cells)
			Add(box, BlocksBox(c.blocks));
	return box;
}

Box BlocksBox(const std::vector<Block> &blocks)
{
	Box b;
	for (const Block &x : blocks)
		Add(b, BlockBox(x));
	return b;
}

std::string Trimmed(const std::string &s)
{
	size_t a = s.find_first_not_of(' '), z = s.find_last_not_of(' ');
	return a == std::string::npos ? std::string() : s.substr(a, z - a + 1);
}

std::string CellLineText(const Line &l)
{
	std::string t;
	for (const Glyph &g : l.glyphs) {
		if (IsSpace(g)) {
			if (!t.empty() && t.back() != ' ')
				t += ' ';
		} else
			t += g.text;
	}
	return Trimmed(t);
}

void BlocksText(const std::vector<Block> &blocks, std::vector<std::string> &paragraphs)
{
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph) {
			std::string p;
			for (const Line &l : b.paragraph.lines) {
				std::string t = CellLineText(l);
				if (t.empty())
					continue;
				if (!p.empty())
					p += ' ';
				p += t;
			}
			if (!p.empty())
				paragraphs.push_back(p);
		} else if (b.kind == Block::kTable && b.table)
			for (const Cell &c : b.table->cells)
				BlocksText(c.blocks, paragraphs);
	}
}

std::string Escaped(const std::string &s)
{
	std::string o;
	for (char c : s) {
		if (c == '\\')
			o += "\\\\";
		else if (c == '\t')
			o += "\\t";
		else if (c == '\n')
			o += "\\n";
		else if (c != '\r')
			o += c;
	}
	return o;
}

void PageTables(const std::vector<Block> &blocks, std::vector<const Table *> &out)
{
	for (const Block &b : blocks)
		if (b.kind == Block::kTable && b.table)
			out.push_back(b.table.get());
}

// ---------------------------------------------------------------- one table

struct Word
{
	std::vector<Glyph> glyphs;
	Box box;
};

struct Chunk	// words of a row close together: a cell's worth
{
	std::vector<Word> words;
	Box box;
};

struct Row
{
	std::vector<Line> lines;
	Box box;
	std::vector<Chunk> chunks;
};

std::vector<Word> Words(const Line &l)
{
	std::vector<Word> words;
	Word w;
	auto flush = [&] {
		if (!w.glyphs.empty() && w.box.Valid())
			words.push_back(w);
		w = Word();
	};
	for (const Glyph &g : l.glyphs) {
		if (IsSpace(g)) {
			flush();
			continue;
		}
		w.glyphs.push_back(g);
		Add(w.box, g.box);
	}
	flush();
	return words;
}

void AllLines(const std::vector<Block> &blocks, std::vector<Line> &out)
{
	for (const Block &b : blocks) {
		if (b.kind == Block::kParagraph) {
			for (const Line &l : b.paragraph.lines)
				if (l.BoundingBox().Valid())
					out.push_back(l);
		} else if (b.kind == Block::kTable && b.table)
			for (const Cell &c : b.table->cells)
				AllLines(c.blocks, out);
	}
}

std::vector<Block> PageBlocks(const Page &p)
{
	std::vector<Block> all;
	for (const Section &s : p.sections)
		for (const Column &c : s.columns)
			all.insert(all.end(), c.blocks.begin(), c.blocks.end());
	return all;
}

int ToTwips(int px, int dpi)
{
	return (int)((int64_t)std::max(px, 1) * 1440 / (dpi > 0 ? dpi : 300));
}

// A paragraph of the chunk's words, a line for each line they came from
// (the words keep their order: top to bottom, then left to right).
Block ChunkBlock(const Chunk &c)
{
	Block b;
	Line line;
	int lineTop = INT_MIN, lineBottom = INT_MIN;
	for (const Word &w : c.words) {
		bool same = lineTop != INT_MIN && w.box.top < lineBottom && w.box.bottom > lineTop;
		if (!same && !line.glyphs.empty()) {
			b.paragraph.lines.push_back(line);
			line = Line();
		}
		if (!line.glyphs.empty()) {
			Glyph space;
			space.text = " ";
			space.style = w.glyphs.front().style;
			line.glyphs.push_back(space);
		}
		line.glyphs.insert(line.glyphs.end(), w.glyphs.begin(), w.glyphs.end());
		lineTop = w.box.top;
		lineBottom = w.box.bottom;
	}
	if (!line.glyphs.empty())
		b.paragraph.lines.push_back(line);
	return b;
}

std::shared_ptr<Table> TableFromLines(std::vector<Line> lines, int dpiX, int dpiY)
{
	auto t = std::make_shared<Table>();
	if (lines.empty())
		return t;
	// rows: lines that overlap vertically by half the lower one
	std::sort(lines.begin(), lines.end(), [](const Line &a, const Line &b) {
		Box x = a.BoundingBox(), y = b.BoundingBox();
		return x.top != y.top ? x.top < y.top : x.left < y.left;
	});
	std::vector<Row> rows;
	std::vector<int> heights;
	for (const Line &l : lines) {
		Box b = l.BoundingBox();
		heights.push_back(b.bottom - b.top);
		if (!rows.empty()) {
			Box &r = rows.back().box;
			int overlap = std::min(r.bottom, b.bottom) - std::max(r.top, b.top);
			int shorter = std::min(r.bottom - r.top, b.bottom - b.top);
			if (overlap * 2 >= shorter) {
				rows.back().lines.push_back(l);
				Add(r, b);
				continue;
			}
		}
		rows.emplace_back();
		rows.back().lines.push_back(l);
		rows.back().box = b;
	}
	std::nth_element(heights.begin(), heights.begin() + heights.size() / 2, heights.end());
	const int gap = std::max(heights[heights.size() / 2], 4);
	// chunks: the words of a row left to right, cut at gaps wider than a line
	for (Row &r : rows) {
		std::vector<Word> words;
		for (const Line &l : r.lines)
			for (Word &w : Words(l))
				words.push_back(std::move(w));
		std::stable_sort(words.begin(), words.end(), [](const Word &a, const Word &b) {
			return a.box.left < b.box.left;
		});
		for (Word &w : words) {
			if (r.chunks.empty() || w.box.left - r.chunks.back().box.right > gap)
				r.chunks.emplace_back();
			Add(r.chunks.back().box, w.box);
			r.chunks.back().words.push_back(std::move(w));
		}
		for (Chunk &c : r.chunks)	// reading order inside a chunk
			std::stable_sort(c.words.begin(), c.words.end(), [](const Word &a, const Word &b) {
				int am = (a.box.top + a.box.bottom) / 2, bm = (b.box.top + b.box.bottom) / 2;
				if (am < b.box.top || bm > a.box.bottom)
					return am < bm;
				return a.box.left < b.box.left;
			});
	}
	// columns: the spans of chunks in rows of several, merged where they meet
	struct Span { int left, right; };
	std::vector<Span> spans;
	bool several = false;
	for (const Row &r : rows)
		several = several || r.chunks.size() > 1;
	for (const Row &r : rows)
		if (r.chunks.size() > 1 || !several)
			for (const Chunk &c : r.chunks)
				spans.push_back({c.box.left, c.box.right});
	std::sort(spans.begin(), spans.end(), [](const Span &a, const Span &b) { return a.left < b.left; });
	std::vector<Span> cols;
	for (const Span &s : spans) {
		if (!cols.empty() && s.left <= cols.back().right)
			cols.back().right = std::max(cols.back().right, s.right);
		else
			cols.push_back(s);
	}
	const int ncols = (int)cols.size();
	// the cells: a chunk takes the columns it reaches into; chunks meeting in
	// one column share the cell
	struct Placed { int col, cols; Chunk chunk; };
	for (size_t ri = 0; ri < rows.size(); ri++) {
		std::vector<Placed> placed;
		for (const Chunk &c : rows[ri].chunks) {
			int first = -1, last = -1;
			for (int k = 0; k < ncols; k++)
				if (c.box.left < cols[k].right && c.box.right > cols[k].left) {
					if (first < 0)
						first = k;
					last = k;
				}
			if (first < 0) {	// between columns: the nearest
				int best = INT_MAX;
				for (int k = 0; k < ncols; k++) {
					int d = std::min(std::abs(c.box.left - cols[k].right), std::abs(cols[k].left - c.box.right));
					if (d < best) {
						best = d;
						first = last = k;
					}
				}
			}
			if (!placed.empty() && first <= placed.back().col + placed.back().cols - 1) {
				Placed &p = placed.back();
				int end = std::max(p.col + p.cols, last + 1);
				p.cols = end - p.col;
				for (const Word &w : c.words)
					p.chunk.words.push_back(w);
				Add(p.chunk.box, c.box);
			} else
				placed.push_back({first, last - first + 1, c});
		}
		int at = 0;
		for (const Placed &p : placed) {
			for (; at < p.col; at++) {
				Cell e;
				e.row = (int)ri;
				e.col = at;
				t->cells.push_back(e);
			}
			Cell cell;
			cell.row = (int)ri;
			cell.col = p.col;
			cell.cols = p.cols;
			cell.blocks.push_back(ChunkBlock(p.chunk));
			t->cells.push_back(cell);
			at = p.col + p.cols;
		}
		for (; at < ncols; at++) {
			Cell e;
			e.row = (int)ri;
			e.col = at;
			t->cells.push_back(e);
		}
		int top = ri == 0 ? rows[ri].box.top : (rows[ri - 1].box.bottom + rows[ri].box.top) / 2;
		int bottom = ri + 1 == rows.size() ? rows[ri].box.bottom : (rows[ri].box.bottom + rows[ri + 1].box.top) / 2;
		t->rowHeights.push_back(ToTwips(bottom - top, dpiY));
	}
	for (int k = 0; k < ncols; k++) {
		int left = k == 0 ? cols[k].left : (cols[k - 1].right + cols[k].left) / 2;
		int right = k + 1 == ncols ? cols[k].right : (cols[k].right + cols[k + 1].left) / 2;
		t->colWidths.push_back(ToTwips(right - left, dpiX));
	}
	return t;
}

} // namespace

bool WriteCells(const Document &doc, const std::string &path, std::string &err)
{
	std::ostringstream o;
	o << "page\ttable\trow\tcol\trows\tcols\tleft\ttop\twidth\theight\ttext\n";
	for (size_t pi = 0; pi < doc.pages.size(); pi++) {
		std::vector<const Table *> tables;
		for (const Section &s : doc.pages[pi].sections)
			for (const Column &c : s.columns)
				PageTables(c.blocks, tables);
		for (size_t ti = 0; ti < tables.size(); ti++)
			for (const Cell &c : tables[ti]->cells) {
				Box b = BlocksBox(c.blocks);
				std::vector<std::string> paragraphs;
				BlocksText(c.blocks, paragraphs);
				std::string text;
				for (const std::string &p : paragraphs)
					text += (text.empty() ? "" : "\n") + p;
				o << pi + 1 << '\t' << ti + 1 << '\t' << c.row << '\t' << c.col << '\t'
				  << c.rows << '\t' << c.cols << '\t';
				if (b.Valid())
					o << b.left << '\t' << b.top << '\t' << b.right - b.left << '\t' << b.bottom - b.top;
				else
					o << "-1\t-1\t-1\t-1";
				o << '\t' << Escaped(text) << '\n';
			}
	}
	return WriteWholeFile(path, o.str(), err);
}

void MakeOneTable(Page &p)
{
	const std::vector<Block> all = PageBlocks(p);
	const std::vector<Block> *blocks = &all;
	// the largest table found
	int best = -1;
	size_t most = 0;
	for (size_t i = 0; i < blocks->size(); i++) {
		const Block &b = (*blocks)[i];
		if (b.kind == Block::kTable && b.table && b.table->cells.size() > most) {
			most = b.table->cells.size();
			best = (int)i;
		}
	}
	std::shared_ptr<Table> t;
	if (best < 0) {
		std::vector<Line> lines;
		AllLines(*blocks, lines);
		t = TableFromLines(std::move(lines), p.dpiX, p.dpiY);
	} else {
		t = std::make_shared<Table>(*(*blocks)[best].table);
		Box tb = BlockBox((*blocks)[best]);
		std::vector<Block> above, below;
		for (size_t i = 0; i < blocks->size(); i++) {
			if ((int)i == best)
				continue;
			const Block &b = (*blocks)[i];
			std::vector<Line> lines;
			AllLines({b}, lines);
			if (lines.empty())
				continue;
			Block para;
			para.paragraph.lines = lines;
			Box bb = ParagraphBox(para.paragraph);
			bool before = !tb.Valid() || (bb.top + bb.bottom) / 2 < (tb.top + tb.bottom) / 2;
			(before ? above : below).push_back(para);
		}
		const int ncols = std::max<int>(1, (int)t->colWidths.size());
		if (t->colWidths.empty())
			t->colWidths.push_back(ToTwips(tb.Valid() ? tb.right - tb.left : p.imageWidth, p.dpiX));
		for (Cell &c : t->cells)
			c.row += (int)above.size();
		std::vector<Cell> cells;
		std::vector<int> heights;
		auto across = [&](const Block &b, int row) {
			Cell c;
			c.row = row;
			c.cols = ncols;
			c.blocks.push_back(b);
			Box bb = ParagraphBox(b.paragraph);
			heights.push_back(ToTwips(bb.bottom - bb.top, p.dpiY));
			return c;
		};
		for (size_t i = 0; i < above.size(); i++)
			cells.push_back(across(above[i], (int)i));
		std::vector<int> rowHeights = heights;
		heights.clear();
		cells.insert(cells.end(), t->cells.begin(), t->cells.end());
		rowHeights.insert(rowHeights.end(), t->rowHeights.begin(), t->rowHeights.end());
		int next = (int)rowHeights.size();
		for (size_t i = 0; i < below.size(); i++)
			cells.push_back(across(below[i], next + (int)i));
		rowHeights.insert(rowHeights.end(), heights.begin(), heights.end());
		t->cells = std::move(cells);
		t->rowHeights = std::move(rowHeights);
	}
	Block one;
	one.kind = Block::kTable;
	one.table = t;
	Section s;
	s.columns.emplace_back();
	s.columns.back().blocks.push_back(one);
	s.columns.back().widthTw = p.sections.empty() || p.sections.front().columns.empty()
		? p.widthTw - p.marginLeftTw - p.marginRightTw : p.sections.front().columns.front().widthTw;
	p.sections.clear();
	if (!t->cells.empty())
		p.sections.push_back(s);
}

} // namespace rdoc
