/*
Copyright (c) 2026, Cuneiform contributors
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice,
      this list of conditions and the following disclaimer in the documentation
      and/or other materials provided with the distribution.
    * Neither the name of the Cognitive Technologies nor the names of its
      contributors may be used to endorse or promote products derived from this
      software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

// Tables in the formatter: see frmttable.h.

#include "stdafx.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>
#include <numeric>

#include "globus.h"
#include "creatertf.h"
#include "cpage.h"
#include "polyblock.h"
#include "ced.h"
#include "edfile.h"
#include "rtfedwrite.h"
#include "cstrdefs.h"
#include "frmtstate.h"
#include "frmttable.h"

int16_t get_font_name(int16_t FontNumber);

std::vector<FrmtTable> &FrmtTables()
{
	thread_local static std::vector<FrmtTable> tables;
	return tables;
}

namespace {

int Width(const RECT &r) { return r.right - r.left; }
int Height(const RECT &r) { return r.bottom - r.top; }

void Unite(RECT &a, const RECT &b)
{
	if (a.right <= a.left || a.bottom <= a.top) {
		a = b;
		return;
	}
	a.left = std::min(a.left, b.left);
	a.top = std::min(a.top, b.top);
	a.right = std::max(a.right, b.right);
	a.bottom = std::max(a.bottom, b.bottom);
}

RECT WordRect(const CWord *w)
{
	RECT r{};
	for (const CChar *c : w->m_arChars)
		Unite(r, c->m_rectChar);
	return r;
}

int Find(std::vector<int> &parent, int i)
{
	while (parent[i] != i)
		i = parent[i] = parent[parent[i]];
	return i;
}

// Cells of a grid whose unit (r,c) joins its right neighbour if joinRight
// says so and the one below if joinDown does. The joined groups must be
// rectangles (the layout makes sure of that for ruled tables).
template <class Right, class Down>
void MakeCells(FrmtTable &t, Right joinRight, Down joinDown)
{
	int nR = t.Rows(), nC = t.Cols();
	std::vector<int> parent(nR * nC);
	std::iota(parent.begin(), parent.end(), 0);
	for (int r = 0; r < nR; r++)
		for (int c = 0; c < nC; c++) {
			if (c + 1 < nC && joinRight(r, c))
				parent[Find(parent, r * nC + c)] = Find(parent, r * nC + c + 1);
			if (r + 1 < nR && joinDown(r, c))
				parent[Find(parent, r * nC + c)] = Find(parent, (r + 1) * nC + c);
		}
	t.owner.assign(nR * nC, -1);
	std::map<int, int> cellOf;
	for (int r = 0; r < nR; r++)
		for (int c = 0; c < nC; c++) {
			int g = Find(parent, r * nC + c);
			auto it = cellOf.find(g);
			if (it == cellOf.end()) {
				it = cellOf.emplace(g, (int)t.cells.size()).first;
				t.cells.emplace_back();
				t.cells.back().row = r;
				t.cells.back().col = c;
			}
			FrmtTableCell &cell = t.cells[it->second];
			cell.rows = std::max(cell.rows, r - cell.row + 1);
			cell.cols = std::max(cell.cols, c - cell.col + 1);
			t.owner[r * nC + c] = it->second;
		}
}

// The ruled tables the layout found.
void RuledTables(std::vector<FrmtTable> &tables)
{
	CPAGE_page hPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage());
	auto desc = std::make_unique<TABLE_DESC>();
	int dx = frmt_st.TemplateOffset.x, dy = frmt_st.TemplateOffset.y;
	for (CPAGE_block h = CPAGE_GetBlockFirst(hPage, TYPE_DESC); h;
			h = CPAGE_GetBlockNext(hPage, h, TYPE_DESC)) {
		if (CPAGE_GetBlockData(hPage, h, TYPE_DESC, desc.get(), sizeof(TABLE_DESC)) != sizeof(TABLE_DESC))
			continue;
		const TABLE_DESC &d = *desc;
		if (d.nHorLines < 2 || d.nVerLines < 2 || d.nHorLines > MaxHorLines || d.nVerLines > MaxVerLines)
			continue;
		FrmtTable t;
		t.ruled = true;
		for (int i = 0; i < d.nHorLines; i++)
			t.ys.push_back(d.HorLine[i].Level - dy);
		for (int i = 0; i < d.nVerLines; i++)
			t.xs.push_back(d.VerLine[i].Level - dx);
		t.rect.left = t.xs.front();
		t.rect.right = t.xs.back();
		t.rect.top = t.ys.front();
		t.rect.bottom = t.ys.back();
		auto horMissing = [&d](int line, int col) { return d.TypeHorBound[line * MaxVerLines + col] & CELL_BOUND_PSEVDO; };
		auto verMissing = [&d](int line, int row) { return d.TypeVerBound[line * MaxHorLines + row] & CELL_BOUND_PSEVDO; };
		MakeCells(t, [&](int r, int c) { return verMissing(c + 1, r) != 0; },
		             [&](int r, int c) { return horMissing(r + 1, c) != 0; });
		for (FrmtTableCell &cell : t.cells) {
			bool l = true, rr = true, tp = true, b = true;
			for (int r = cell.row; r < cell.row + cell.rows; r++) {
				l = l && !verMissing(cell.col, r);
				rr = rr && !verMissing(cell.col + cell.cols, r);
			}
			for (int c = cell.col; c < cell.col + cell.cols; c++) {
				tp = tp && !horMissing(cell.row, c);
				b = b && !horMissing(cell.row + cell.rows, c);
			}
			cell.border[0] = l; cell.border[1] = rr; cell.border[2] = tp; cell.border[3] = b;
		}
		tables.push_back(std::move(t));
	}
}

bool Inside(const RECT &r, int x, int y)
{
	return r.left <= x && x < r.right && r.top <= y && y < r.bottom;
}

// Borderless tables: runs of text rows that split into the same columns.
//
// A row is the words of all strings on one level, whatever fragment they
// are in. It splits where the gap between words is far wider than a word
// space. Rows in a run must split at least in two and follow each other at
// line distance; the run's columns are the stretches its pieces cover,
// separated by gaps that run through every row. Few words to a cell tell a
// table from text set in columns.
void BorderlessTables(CFPage &page, std::vector<FrmtTable> &tables)
{
	std::vector<int> heights;
	for (CFragment *f : page.m_arFrags)
		for (CFString *s : f->m_arStrings)
			for (CWord *w : s->m_arWords)
				for (CChar *c : w->m_arChars)
					if (Height(c->m_rectChar) > 3)
						heights.push_back(Height(c->m_rectChar));
	if (heights.size() < 20)
		return;
	std::nth_element(heights.begin(), heights.begin() + heights.size() / 2, heights.end());
	int H = heights[heights.size() / 2];
	// A column gap is far wider than a word space. The space is measured on
	// the page: in a typewriter face (Courier) it is as wide as a letter, and
	// two follow a full stop, so a gap a little over a letter's height would
	// split every line of text into cells.
	std::vector<int> spaces;
	for (CFragment *f : page.m_arFrags)
		for (CFString *s : f->m_arStrings)
			for (size_t i = 1; i < s->m_arWords.size(); i++) {
				RECT a = WordRect(s->m_arWords[i - 1]), b = WordRect(s->m_arWords[i]);
				if (Width(a) > 0 && Width(b) > 0 && b.left > a.right)
					spaces.push_back(b.left - a.right);
			}
	int space = 0;
	if (spaces.size() >= 10) {
		std::nth_element(spaces.begin(), spaces.begin() + spaces.size() / 2, spaces.end());
		space = spaces[spaces.size() / 2];
	}
	int gapCol = std::max({3, H * 8 / 5, space * 5 / 2});

	struct Piece { int l, r, words; };
	struct Row { int t, b; std::vector<Piece> pieces; };
	struct Line { int t, b; std::vector<RECT> words; };

	std::vector<Line> lines;
	for (CFragment *f : page.m_arFrags)
		for (CFString *s : f->m_arStrings) {
			Line ln{INT32_MAX, INT32_MIN, {}};
			for (CWord *w : s->m_arWords) {
				RECT r = WordRect(w);
				if (Width(r) <= 0)
					continue;
				bool inTable = false;
				for (const FrmtTable &t : tables)
					inTable = inTable || Inside(t.rect, (r.left + r.right) / 2, (r.top + r.bottom) / 2);
				if (inTable)
					continue;
				ln.words.push_back(r);
				ln.t = std::min<int>(ln.t, r.top);
				ln.b = std::max<int>(ln.b, r.bottom);
			}
			if (!ln.words.empty())
				lines.push_back(std::move(ln));
		}
	std::sort(lines.begin(), lines.end(), [](const Line &a, const Line &b) { return a.t + a.b < b.t + b.b; });

	// strings on one level make a row
	std::vector<Row> rows;
	std::vector<std::vector<RECT>> rowWords;
	for (Line &ln : lines) {
		if (!rows.empty()) {
			Row &last = rows.back();
			int ov = std::min(last.b, ln.b) - std::max(last.t, ln.t);
			if (2 * ov >= std::min(last.b - last.t, ln.b - ln.t)) {
				last.t = std::min(last.t, ln.t);
				last.b = std::max(last.b, ln.b);
				rowWords.back().insert(rowWords.back().end(), ln.words.begin(), ln.words.end());
				continue;
			}
		}
		rows.push_back(Row{ln.t, ln.b, {}});
		rowWords.push_back(ln.words);
	}
	for (size_t i = 0; i < rows.size(); i++) {
		std::vector<RECT> &ws = rowWords[i];
		std::sort(ws.begin(), ws.end(), [](const RECT &a, const RECT &b) { return a.left < b.left; });
		for (const RECT &w : ws) {
			std::vector<Piece> &ps = rows[i].pieces;
			if (!ps.empty() && w.left - ps.back().r < gapCol) {
				ps.back().r = std::max<int>(ps.back().r, w.right);
				ps.back().words++;
			} else
				ps.push_back(Piece{(int)w.left, (int)w.right, 1});
		}
	}

	for (size_t i = 0; i < rows.size();) {
		if (rows[i].pieces.size() < 2) {
			i++;
			continue;
		}
		size_t j = i + 1;
		while (j < rows.size() && rows[j].pieces.size() >= 2 &&
				rows[j].t - rows[j - 1].b < 3 * H)
			j++;
		size_t first = i, end = j;
		i = j;
		if (end - first < 3)
			continue;

		// columns: what the pieces cover
		std::vector<std::pair<int, int>> spans;
		int words = 0, pieces = 0;
		for (size_t k = first; k < end; k++)
			for (const Piece &p : rows[k].pieces) {
				spans.push_back({p.l, p.r});
				words += p.words;
				pieces++;
			}
		std::sort(spans.begin(), spans.end());
		std::vector<std::pair<int, int>> cols;
		for (auto &s : spans) {
			if (!cols.empty() && s.first <= cols.back().second)
				cols.back().second = std::max(cols.back().second, s.second);
			else
				cols.push_back(s);
		}
		if (cols.size() < 2)
			continue;
		int width = cols.back().second - cols.front().first;
		bool wide = false;
		for (auto &s : spans)
			wide = wide || 5 * (s.second - s.first) > 3 * width;
		// text in columns: long lines of many words
		if (wide || 2 * words > 7 * pieces)
			continue;
		// each row must use at least half of the columns
		bool sparse = false;
		for (size_t k = first; k < end; k++)
			sparse = sparse || 2 * rows[k].pieces.size() < cols.size();
		if (sparse)
			continue;

		FrmtTable t;
		int pad = std::max(2, H / 2);
		t.xs.push_back(cols.front().first - pad);
		for (size_t c = 1; c < cols.size(); c++)
			t.xs.push_back((cols[c - 1].second + cols[c].first) / 2);
		t.xs.push_back(cols.back().second + pad);
		t.ys.push_back(rows[first].t - pad);
		for (size_t k = first + 1; k < end; k++)
			t.ys.push_back((rows[k - 1].b + rows[k].t) / 2);
		t.ys.push_back(rows[end - 1].b + pad);
		t.rect.left = t.xs.front();
		t.rect.right = t.xs.back();
		t.rect.top = t.ys.front();
		t.rect.bottom = t.ys.back();
		MakeCells(t, [](int, int) { return false; }, [](int, int) { return false; });
		tables.push_back(std::move(t));
	}
}

int Index(const std::vector<int> &lines, int v)
{
	int i = (int)(std::upper_bound(lines.begin(), lines.end(), v) - lines.begin()) - 1;
	return std::max(0, std::min(i, (int)lines.size() - 2));
}

} // namespace

void ExtractTables(CFPage &page)
{
	std::vector<FrmtTable> &tables = FrmtTables();
	tables.clear();
	RuledTables(tables);
	BorderlessTables(page, tables);
	if (tables.empty())
		return;

	// Words go to cells; a cell's words from one string make one line.
	struct Pending { const CFString *from; std::unique_ptr<CWord> word; RECT rect; };
	std::vector<std::vector<std::vector<Pending>>> pending(tables.size());
	for (size_t i = 0; i < tables.size(); i++)
		pending[i].resize(tables[i].cells.size());

	for (size_t fi = 0; fi < page.m_arFrags.size();) {
		CFragment *f = page.m_arFrags[fi];
		for (size_t si = 0; si < f->m_arStrings.size();) {
			CFString *s = f->m_arStrings[si];
			bool changed = false;
			for (size_t wi = 0; wi < s->m_arWords.size();) {
				RECT r = WordRect(s->m_arWords[wi]);
				int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
				size_t ti = 0;
				while (ti < tables.size() && !Inside(tables[ti].rect, x, y))
					ti++;
				if (ti == tables.size()) {
					wi++;
					continue;
				}
				FrmtTable &t = tables[ti];
				int cell = t.owner[Index(t.ys, y) * t.Cols() + Index(t.xs, x)];
				if (!t.userNumber || f->m_wUserNumber < t.userNumber)
					t.userNumber = f->m_wUserNumber;
				pending[ti][cell].push_back(Pending{s, std::unique_ptr<CWord>(s->m_arWords.release(wi)), r});
				changed = true;
			}
			if (s->m_arWords.empty()) {
				delete f->m_arStrings.release(si);
				continue;
			}
			if (changed) {
				s->m_wWordsCount = (uint16_t)s->m_arWords.size();
				RECT rs{};
				for (CWord *w : s->m_arWords)
					Unite(rs, WordRect(w));
				s->m_rectString = rs;
			}
			si++;
		}
		f->m_wStringsCount = (uint16_t)f->m_arStrings.size();
		if (f->m_arStrings.empty()) {
			delete page.m_arFrags.release(fi);
			continue;
		}
		if (!(f->m_Flags & CSTR_STR_NEGATIVE)) {
			RECT rf{};
			for (CFString *s : f->m_arStrings)
				Unite(rf, s->m_rectString);
			f->m_rectFrag = rf;
		}
		fi++;
	}

	for (size_t ti = 0; ti < tables.size(); ti++)
		for (size_t ci = 0; ci < tables[ti].cells.size(); ci++) {
			std::vector<Pending> &ws = pending[ti][ci];
			std::vector<FrmtTableLine> &lines = tables[ti].cells[ci].lines;
			std::map<const CFString *, size_t> lineOf;
			for (Pending &p : ws) {
				auto it = lineOf.find(p.from);
				if (it == lineOf.end()) {
					it = lineOf.emplace(p.from, lines.size()).first;
					lines.emplace_back();
				}
				Unite(lines[it->second].rect, p.rect);
				lines[it->second].words.push_back(std::move(p.word));
			}
			std::sort(lines.begin(), lines.end(), [](const FrmtTableLine &a, const FrmtTableLine &b) {
				return a.rect.top + a.rect.bottom < b.rect.top + b.rect.bottom; });
			// pieces of one line from different fragments go together
			for (size_t k = 1; k < lines.size();) {
				RECT &a = lines[k - 1].rect, &b = lines[k].rect;
				int ov = std::min(a.bottom, b.bottom) - std::max(a.top, b.top);
				if (2 * ov >= std::min(Height(a), Height(b))) {
					Unite(a, b);
					for (auto &w : lines[k].words)
						lines[k - 1].words.push_back(std::move(w));
					lines.erase(lines.begin() + k);
				} else
					k++;
			}
			for (FrmtTableLine &ln : lines)
				std::stable_sort(ln.words.begin(), ln.words.end(),
					[](const std::unique_ptr<CWord> &a, const std::unique_ptr<CWord> &b) {
						return WordRect(a.get()).left < WordRect(b.get()).left; });
		}

	// a borderless table nothing went into is no table
	for (size_t ti = tables.size(); ti-- > 0;) {
		bool any = false;
		for (const FrmtTableCell &c : tables[ti].cells)
			any = any || !c.lines.empty();
		if (!any && !tables[ti].ruled)
			tables.erase(tables.begin() + ti);
	}

	page.Count.Frags = (uint16_t)page.m_arFrags.size();
	page.Count.Strings = page.Count.Words = page.Count.Chars = 0;
	for (CFragment *f : page.m_arFrags)
		for (CFString *s : f->m_arStrings) {
			page.Count.Strings++;
			for (CWord *w : s->m_arWords) {
				page.Count.Words++;
				page.Count.Chars += (uint16_t)w->m_arChars.size();
			}
		}
}

// Writes table IndexTable to the CED page. Placed like a picture: in the
// column when the sector is laid out in columns, else in a frame of its own.
Bool WriteTable(uint32_t IndexTable, RtfSectorInfo *SectorInfo, Bool OutPutTypeFrame)
{
	std::vector<FrmtTable> &tables = FrmtTables();
	if (frmt_st.RtfWriteMode || IndexTable >= tables.size())
		return TRUE;
	FrmtTable &t = tables[IndexTable];
	float tw = frmt_st.Twips;
	EDRECT indent = {0, 0, 0, 0};
	EDSIZE interval = {0, 0};
	EDBOX playout = {-1, -1, -1, -1};

	if (SectorInfo->FlagInColumn || (OutPutTypeFrame && SectorInfo->FlagFictiveParagraph)) {
		CED_para hPara = CED_CreateParagraph(SectorInfo->hEDSector, SectorInfo->hColumn, -1, indent,
			SectorInfo->userNum, -1, interval, playout, -1, -1, -1, -1, FALSE);
		CED_CreateLine(hPara, 0, 6);
		SectorInfo->FlagFictiveParagraph = FALSE;
	}
	CED_para hObject;
	if ((frmt_st.FlagMode & USE_NONE) || SectorInfo->CountFragments == 1 || SectorInfo->FlagInColumn)
		hObject = SectorInfo->hColumn;
	else {
		EDBOX box;
		box.x = std::max(0, (int)(t.rect.left * tw - SectorInfo->Offset.x));
		box.y = std::max(0, (int)(t.rect.top * tw - SectorInfo->Offset.y));
		box.w = (int)(Width(t.rect) * tw);
		box.h = (int)(Height(t.rect) * tw);
		hObject = CED_CreateFrame(SectorInfo->hEDSector, SectorInfo->hColumn, box, 0x22, -1, 0, 0);
	}
	SectorInfo->hObject = hObject;

	CED_para hTable = CED_CreateTable(SectorInfo->hEDSector, hObject);
	if (!hTable)
		return FALSE;

	// Point sizes are guessed word by word, and figures (as tall as capitals)
	// come out larger than words; one size for the table, but for headings.
	std::vector<int> sizes;
	for (FrmtTableCell &cell : t.cells)
		for (FrmtTableLine &ln : cell.lines)
			for (auto &w : ln.words)
				if (w->m_wFontPointSize)
					sizes.push_back(w->m_wFontPointSize);
	int tableSize = 0;
	if (!sizes.empty()) {
		std::nth_element(sizes.begin(), sizes.begin() + sizes.size() / 2, sizes.end());
		tableSize = sizes[sizes.size() / 2];
	}
	auto pointSize = [&](const CWord *w) {
		if ((frmt_st.FlagMode & NOSIZE) || !w->m_wFontPointSize)
			return DefFontSize;
		int s = w->m_wFontPointSize;
		return 2 * (2 * s >= 3 * tableSize ? s : tableSize);
	};

	const int brdrW = t.ruled ? 15 : 0;
	int nR = t.Rows(), nC = t.Cols();
	for (int r = 0; r < nR; r++) {
		int rowHeight = (int)((t.ys[r + 1] - t.ys[r]) * tw);
		CED_para hRow = CED_CreateTableRow(SectorInfo->hEDSector, hTable, 0, rowHeight,
			0, 0, 0, 0, 0, 0, 0, 0, 108, -1, FALSE);
		if (!hRow)
			return FALSE;
		for (int c = 0; c < nC; c++) {
			int id = t.owner[r * nC + c];
			FrmtTableCell &cell = t.cells[id];
			if (c != cell.col)
				continue;	// part of a cell to the left
			int last = cell.col + cell.cols;
			int cellX = (int)((t.xs[last] - t.xs[0]) * tw);
			int merging = cell.rows == 1 ? 0 : r == cell.row ? ED_CELL_MRGF : ED_CELL_MRG;
			auto brdr = [&](int side) { return t.ruled && cell.border[side] ? ED_BRDR_SINGLE : 0; };
			EDBOX layout;
			layout.x = (int)(t.xs[cell.col] * tw);
			layout.y = (int)(t.ys[cell.row] * tw);
			layout.w = (int)((t.xs[last] - t.xs[cell.col]) * tw);
			layout.h = (int)((t.ys[cell.row + cell.rows] - t.ys[cell.row]) * tw);
			CED_para hCell = CED_CreateCell(SectorInfo->hEDSector, hRow, cellX, merging, 0,
				brdr(0), brdrW, brdr(1), brdrW, brdr(2), brdrW, brdr(3), brdrW, layout, -1, -1);
			if (!hCell)
				return FALSE;

			CED_para hPara = CED_CreateParagraph(SectorInfo->hEDSector, hCell, TP_LEFT_ALLIGN, indent,
				SectorInfo->userNum, -1, interval, playout, -1, -1, -1, -1, FALSE);
			if (merging == ED_CELL_MRG || cell.lines.empty()) {
				CED_CreateLine(hPara, FALSE, DefFontSize);
				continue;
			}
			for (size_t li = 0; li < cell.lines.size(); li++) {
				FrmtTableLine &ln = cell.lines[li];
				int lineSize = ln.words.empty() ? DefFontSize : pointSize(ln.words[0].get());
				// every line of a cell is a line of its own (rout's table text
				// starts a cell line only at a hard break)
				CED_line hLine = CED_CreateLine(hPara, TRUE, lineSize);
				for (size_t wi = 0; wi < ln.words.size(); wi++) {
					CWord *w = ln.words[wi].get();
					int size = pointSize(w);
					int font = get_font_name(w->m_wFontNumber);
					int attribs = 0;
					if (w->m_wFontNumber & TG_EDW_UNDERLINE)
						attribs |= TG_EDW_UNDERLINE;
					if (!(frmt_st.FlagMode & NOBOLD) && (w->m_wFontNumber & TG_EDW_BOLD))
						attribs |= TG_EDW_BOLD;
					if (!(frmt_st.FlagMode & NOCURSIV) && (w->m_wFontNumber & TG_EDW_ITALIC))
						attribs |= TG_EDW_ITALIC;
					letterEx letters[REC_MAX_VERS];
					EDRECT box;
					if (wi) {	// word space
						box.left = box.right = box.top = box.bottom = -1;
						letters[0].alternative = ' ';
						letters[0].probability = 0;
						CED_CreateChar(hLine, box, letters, size, font, attribs, -1, -1, -1);
					}
					for (CChar *ch : w->m_arChars) {
						int n = std::min<int>(std::max<int>(ch->m_wCountAlt, 1), REC_MAX_VERS);
						for (int a = 0; a < n; a++) {
							letters[a].alternative = ch->m_chrVersions[a].m_bChar;
							letters[a].probability = ch->m_chrVersions[a].m_bProbability | 1;
						}
						letters[n - 1].probability &= 0xFE;
						box.left = ch->m_RealRectChar.left + frmt_st.TemplateOffset.x;
						box.right = ch->m_RealRectChar.right + frmt_st.TemplateOffset.x;
						box.top = ch->m_RealRectChar.top + frmt_st.TemplateOffset.y;
						box.bottom = ch->m_RealRectChar.bottom + frmt_st.TemplateOffset.y;
						CED_CreateChar(hLine, box, letters, size, font, attribs, ch->m_blanguage, -1, -1);
					}
				}
			}
		}
	}
	return TRUE;
}
