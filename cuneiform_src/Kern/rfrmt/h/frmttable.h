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

// Tables in the formatter (frmttable.cpp).
//
// ExtractTables takes the words that lie in a table out of the page's text
// fragments and sorts them into the table's cells. The tables are the
// ruled ones the layout found (TYPE_DESC blocks) and borderless ones found
// here from words that line up in columns. Each table then becomes one
// FT_TABLE fragment of the RTF page, and WriteTable writes it to the CED
// page as a table.

#ifndef __FRMTTABLE_H__
#define __FRMTTABLE_H__

#include <memory>
#include <vector>

#include "rfrmtfile.h"

struct FrmtTableLine
{
	RECT rect{};
	std::vector<std::unique_ptr<CWord>> words;	// left to right
};

struct FrmtTableCell
{
	int row = 0, col = 0, rows = 1, cols = 1;	// in grid units
	bool border[4] = {};						// left, right, top, bottom
	std::vector<FrmtTableLine> lines;			// top to bottom
};

struct FrmtTable
{
	RECT rect{};				// ideal pixels, relative to the template
	std::vector<int> xs, ys;	// the grid lines
	std::vector<int> owner;		// grid unit (r * columns + c) -> cell
	std::vector<FrmtTableCell> cells;
	bool ruled = false;
	uint32_t userNumber = 0;	// of the first fragment it took words from

	int Rows() const { return (int)ys.size() - 1; }
	int Cols() const { return (int)xs.size() - 1; }
};

// The tables of the current page.
std::vector<FrmtTable> &FrmtTables();

// Finds the page's tables and moves their words out of the text fragments.
// Updates the page's counts; drops fragments and strings left empty.
void ExtractTables(CFPage &page);

#endif
