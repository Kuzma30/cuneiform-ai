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

// Ruled table search.
//
// The release never had the table finder (RLTABLE) that SearchTables used
// to call. This one works from the lines the line search has found: lines
// that cross each other make a grid, and a grid of at least two cells is a
// table. Each table goes to the page as a TYPE_DESC block (TABLE_DESC):
// the levels of its horizontal and vertical lines in ideal (deskewed) page
// coordinates, and which pieces of the inner lines are missing, which is
// how merged cells show. The layout then keeps the table area free of
// pictures, and the formatter puts the recognised words into the cells.

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <numeric>
#include <vector>

#include "rstuff.h"
#include "rsfunc.h"
#include "rsglobaldata.h"
#include "cpage.h"
#include "cline.h"
#include "lnsdefs.h"
#include "polyblock.h"
#include "puma.h"

namespace {

struct Rule {
	bool hor;
	int pos;		// y of a horizontal rule, x of a vertical one
	int a, b;		// extent along the rule, a < b
	CLINE_line handle;
};

int Find(std::vector<int> &parent, int i)
{
	while (parent[i] != i)
		i = parent[i] = parent[parent[i]];
	return i;
}

// Levels of the rules, nearby ones taken as one; sorted.
std::vector<int> Levels(std::vector<int> v, int tol)
{
	std::sort(v.begin(), v.end());
	std::vector<int> out;
	for (size_t i = 0; i < v.size();) {
		size_t j = i;
		long sum = 0;
		while (j < v.size() && v[j] - v[i] <= tol)
			sum += v[j++];
		out.push_back((int)(sum / (long)(j - i)));
		i = j;
	}
	return out;
}

bool Covers(const std::vector<Rule> &rules, bool hor, int level, int at, int tol)
{
	for (const Rule &r : rules)
		if (r.hor == hor && std::abs(r.pos - level) <= tol &&
				r.a - tol <= at && at <= r.b + tol)
			return true;
	return false;
}

// A table from one group of crossing rules; false if it is not one.
bool MakeTable(const std::vector<Rule> &rules, int tol, int open, TABLE_DESC &t)
{
	std::vector<int> hy, vx;
	int left = INT32_MAX, right = INT32_MIN, top = INT32_MAX, bottom = INT32_MIN;
	for (const Rule &r : rules) {
		(r.hor ? hy : vx).push_back(r.pos);
		if (r.hor) {
			left = std::min(left, r.a);
			right = std::max(right, r.b);
		} else {
			top = std::min(top, r.a);
			bottom = std::max(bottom, r.b);
		}
	}
	std::vector<int> ys = Levels(hy, tol), xs = Levels(vx, tol);
	// A side with no rule of its own ends where the crossing rules end, if
	// they run on far enough to hold a column (or row); less is overshoot.
	if (!xs.empty() && left < xs.front() - open)
		xs.insert(xs.begin(), left);
	if (!xs.empty() && right > xs.back() + open)
		xs.push_back(right);
	if (!ys.empty() && top < ys.front() - open)
		ys.insert(ys.begin(), top);
	if (!ys.empty() && bottom > ys.back() + open)
		ys.push_back(bottom);

	int nH = (int)ys.size(), nV = (int)xs.size();
	if (nH < 2 || nV < 2 || (nH - 1) * (nV - 1) < 2)
		return false;	// a box is a frame, not a table
	if (nH > MaxHorLines || nV > MaxVerLines)
		return false;
	for (int i = 1; i < nH; i++)
		if (ys[i] - ys[i - 1] < 2 * tol)
			return false;
	for (int i = 1; i < nV; i++)
		if (xs[i] - xs[i - 1] < 2 * tol)
			return false;

	memset(&t, 0, sizeof t);
	t.nHorLines = nH;
	t.nVerLines = nV;
	t.nCell = (nH - 1) * (nV - 1);
	t.RectTable.left = xs.front();
	t.RectTable.right = xs.back();
	t.RectTable.top = ys.front();
	t.RectTable.bottom = ys.back();
	t.RectFieldSearch = t.RectTable;
	for (int i = 0; i < nH; i++)
		t.HorLine[i].Level = ys[i];
	for (int i = 0; i < nV; i++)
		t.VerLine[i].Level = xs[i];

	// Which pieces of the rules are there: horizontal line i over column c,
	// vertical line k over row r. A missing inner piece merges two cells.
	for (int i = 0; i < nH; i++)
		for (int c = 0; c < nV - 1; c++)
			if (!Covers(rules, true, ys[i], (xs[c] + xs[c + 1]) / 2, tol))
				t.TypeHorBound[i * MaxVerLines + c] = CELL_BOUND_PSEVDO;
	for (int k = 0; k < nV; k++)
		for (int r = 0; r < nH - 1; r++)
			if (!Covers(rules, false, xs[k], (ys[r] + ys[r + 1]) / 2, tol))
				t.TypeVerBound[k * MaxHorLines + r] = CELL_BOUND_PSEVDO;

	// A merge must leave rectangular cells; where it would not, keep the
	// grid cells apart.
	int nR = nH - 1, nC = nV - 1;
	std::vector<int> parent(nR * nC);
	std::iota(parent.begin(), parent.end(), 0);
	for (int r = 0; r < nR; r++)
		for (int c = 0; c < nC; c++) {
			if (c + 1 < nC && t.TypeVerBound[(c + 1) * MaxHorLines + r])
				parent[Find(parent, r * nC + c)] = Find(parent, r * nC + c + 1);
			if (r + 1 < nR && t.TypeHorBound[(r + 1) * MaxVerLines + c])
				parent[Find(parent, r * nC + c)] = Find(parent, (r + 1) * nC + c);
		}
	std::vector<int> r0(nR * nC, nR), r1(nR * nC, -1), c0(nR * nC, nC), c1(nR * nC, -1), n(nR * nC, 0);
	for (int r = 0; r < nR; r++)
		for (int c = 0; c < nC; c++) {
			int g = Find(parent, r * nC + c);
			r0[g] = std::min(r0[g], r); r1[g] = std::max(r1[g], r);
			c0[g] = std::min(c0[g], c); c1[g] = std::max(c1[g], c);
			n[g]++;
		}
	int groups = 0;
	for (int g = 0; g < nR * nC; g++)
		if (n[g]) {
			groups++;
			if (n[g] != (r1[g] - r0[g] + 1) * (c1[g] - c0[g] + 1))
				for (int r = r0[g]; r <= r1[g]; r++)
					for (int c = c0[g]; c <= c1[g]; c++) {
						if (r > r0[g]) t.TypeHorBound[r * MaxVerLines + c] = 0;
						if (c > c0[g]) t.TypeVerBound[c * MaxHorLines + r] = 0;
					}
		}
	if (groups < 2)
		return false;	// a box with stubs in it

	for (int r = 0; r < nR; r++)
		for (int c = 0; c < nC; c++) {
			TABLE_CELL_DESC &cell = t.Cell[r * nC + c];
			cell.TypeBound[TABLE_CELL_TOP] = t.TypeHorBound[r * MaxVerLines + c];
			cell.TypeBound[TABLE_CELL_BOT] = t.TypeHorBound[(r + 1) * MaxVerLines + c];
			cell.TypeBound[TABLE_CELL_LEF] = t.TypeVerBound[c * MaxHorLines + r];
			cell.TypeBound[TABLE_CELL_RIG] = t.TypeVerBound[(c + 1) * MaxHorLines + r];
		}
	t.TypeTablDetail = TTD_AsInImage;
	t.Active = 1;
	return true;
}

} // namespace

Bool32 SearchTables(PRSPreProcessImage Image)
{
	if (!ProgressStepTables(1, 20))
		return FALSE;
	if (Image->pgnNumberTables)
		*Image->pgnNumberTables = 0;
	if (Image->gnTables == PUMA_TABLE_NONE || !Image->phCLINE || !*Image->phCLINE)
		return TRUE;

	CPAGE_page hPage = Image->hCPAGE;
	PAGEINFO info = {};
	GetPageInfo(hPage, &info);
	int dpi = info.DPIY ? (int)info.DPIY : 300;
	int tol = std::max(dpi / 30, 6);				// ~0.85 mm
	int minLen = std::max(dpi / 6, 3 * tol);		// ~4 mm
	int open = std::max(dpi / 4, 3 * tol);			// ~6 mm
	int inc = info.Incline2048;

	std::vector<Rule> rules;
	for (CLINE_line h = CLINE_GetFirstLine(*Image->phCLINE); h; h = CLINE_GetNextLine(h)) {
		CPDLine d = CLINE_GetLineData(h);
		if (!d || (d->Flags & (LI_NOISE | LI_IsFalse | LI_COVERED)) || d->FlagBad)
			continue;
		if (d->Dir != LD_Horiz && d->Dir != LD_Verti)
			continue;
		// to ideal coordinates, as the layout and the recognition use
		int x1 = d->Line.Beg_X, y1 = d->Line.Beg_Y, x2 = d->Line.End_X, y2 = d->Line.End_Y;
		y1 = y1 - x1 * inc / 2048; x1 = x1 + y1 * inc / 2048;
		y2 = y2 - x2 * inc / 2048; x2 = x2 + y2 * inc / 2048;
		Rule r;
		r.hor = d->Dir == LD_Horiz;
		r.pos = r.hor ? (y1 + y2) / 2 : (x1 + x2) / 2;
		r.a = r.hor ? std::min(x1, x2) : std::min(y1, y2);
		r.b = r.hor ? std::max(x1, x2) : std::max(y1, y2);
		r.handle = h;
		if (r.b - r.a >= minLen)
			rules.push_back(r);
	}

	// Rules that cross belong to the same table.
	int n = (int)rules.size();
	std::vector<int> parent(n);
	std::iota(parent.begin(), parent.end(), 0);
	for (int i = 0; i < n; i++)
		for (int j = 0; j < n; j++) {
			const Rule &h = rules[i], &v = rules[j];
			if (!h.hor || v.hor)
				continue;
			if (h.a - tol <= v.pos && v.pos <= h.b + tol &&
					v.a - tol <= h.pos && h.pos <= v.b + tol)
				parent[Find(parent, i)] = Find(parent, j);
		}

	int found = 0;
	auto desc = std::make_unique<TABLE_DESC>();
	for (int root = 0; root < n; root++) {
		if (Find(parent, root) != root)
			continue;
		std::vector<Rule> group;
		for (int i = 0; i < n; i++)
			if (Find(parent, i) == root)
				group.push_back(rules[i]);
		if (!MakeTable(group, tol, open, *desc))
			continue;
		if (!CPAGE_CreateBlock(hPage, TYPE_DESC, 0, 0, desc.get(), sizeof(TABLE_DESC)))
			continue;
		found++;
		// the rules are the table's: not underlines, not column separators
		for (const Rule &r : group) {
			DLine d = *CLINE_GetLineData(r.handle);
			d.Flags |= LI_IsAtTable;
			CLINE_SetLineData(r.handle, &d);
		}
	}
	if (Image->pgnNumberTables)
		*Image->pgnNumberTables = found;
	return TRUE;
}
