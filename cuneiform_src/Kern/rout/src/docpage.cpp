// The CED page as an rdoc::Page: the model the PDF, DOCX and LaTeX writers
// take. Characters go through the same conversion as the text output, in
// UTF-8.
#include "stdafx.h"
#include "rout_own.h"
#include "rdoc.h"
#include "lang_def.h"
#include "recdefs.h"
#include "crling.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace {

struct DocState
{
	rdoc::Page *page = nullptr;
	std::vector<std::vector<rdoc::Block> *> containers;	// column, or cell
	rdoc::Paragraph para;
	bool inPara = false;
	rdoc::Line line;
	bool inLine = false;
	std::shared_ptr<rdoc::Table> table;
	std::vector<int> cellX;		// right edges of the columns, twips (0 unknown)
	CED_section section = nullptr;
	int column = 0;
	// the word being read: its letters, in the codes of the recognizer
	// (those of the dictionaries), and where they are in 'line'
	std::string word;
	size_t wordStart = 0;
};

// Marks the letters of the word just read if the dictionary has it.
void EndWord(DocState &d)
{
	if (d.word.size() >= 2 && d.word.size() < 32 && d.wordStart + d.word.size() <= d.line.glyphs.size()) {
		int32_t check = 0;
		std::string w = d.word;	// the speller wants a buffer of its own
		bool known = RLING_CheckWord((pchar)&w[0], &check) && check > 0;
		if (!known && (rout_opt.Language == PUMA_LANG_RUSENG || rout_opt.SecondDictionary)) {
			check = 0;
			w = d.word;
			known = RLING_CheckSecWord((pchar)&w[0], &check) && check > 0;
		}
		if (known)
			for (size_t i = 0; i < d.word.size(); i++)
				d.line.glyphs[d.wordStart + i].known = true;
	}
	d.word.clear();
}

thread_local DocState *gDoc = nullptr;

const char *IsoLanguage(long lang)
{
	switch (lang) {
	case PUMA_LANG_ENGLISH: return "en";
	case PUMA_LANG_GERMAN: return "de";
	case PUMA_LANG_FRENCH: return "fr";
	case PUMA_LANG_RUSSIAN: case PUMA_LANG_RUSENG: return "ru";
	case PUMA_LANG_SWEDISH: return "sv";
	case PUMA_LANG_SPANISH: return "es";
	case PUMA_LANG_ITALIAN: return "it";
	case PUMA_LANG_UKRAINIAN: return "uk";
	case PUMA_LANG_SERBIAN: return "sr";
	case PUMA_LANG_CROATIAN: return "hr";
	case PUMA_LANG_POLISH: return "pl";
	case PUMA_LANG_DANISH: return "da";
	case PUMA_LANG_PORTUGUESE: return "pt";
	case PUMA_LANG_DUTCH: return "nl";
	case PUMA_LANG_CZECH: return "cs";
	case PUMA_LANG_ROMAN: return "ro";
	case PUMA_LANG_HUNGAR: return "hu";
	case PUMA_LANG_BULGAR: return "bg";
	case PUMA_LANG_SLOVENIAN: return "sl";
	case PUMA_LANG_LATVIAN: return "lv";
	case PUMA_LANG_LITHUANIAN: return "lt";
	case PUMA_LANG_ESTONIAN: return "et";
	case PUMA_LANG_TURKISH: return "tr";
	default: return "";
	}
}

std::vector<rdoc::Block> &Container()
{
	return *gDoc->containers.back();
}

void EndParagraph()
{
	EndWord(*gDoc);
	if (!gDoc->inPara)
		return;
	if (gDoc->inLine) {
		gDoc->para.lines.push_back(gDoc->line);
		gDoc->inLine = false;
	}
	if (!gDoc->para.lines.empty() && !gDoc->containers.empty()) {
		rdoc::Block b;
		b.kind = rdoc::Block::kParagraph;
		b.paragraph = gDoc->para;
		Container().push_back(std::move(b));
	}
	gDoc->para.lines.clear();
}

rdoc::Family FamilyOf(long fontNum)
{
	uchar num = 0, pitch = 0, charset = 0;
	char *name = nullptr;
	long fonts = CED_GetNumOfFonts(rout_br.PageHandle);
	for (long i = 0; i < fonts; i++)
		if (CED_GetFont(rout_br.PageHandle, i, &num, &pitch, &charset, &name) && num == fontNum) {
			switch (pitch & 0xF0) {
			case 0x20: return rdoc::Family::Sans;		// FF_SWISS
			case 0x30: return rdoc::Family::Mono;		// FF_MODERN
			default: return rdoc::Family::Serif;
			}
		}
	return rdoc::Family::Serif;
}

std::string CharText(CED_char ch)
{
	// one character through OneChar, into a small buffer of our own
	RoutMemory save = rout_mem;
	Byte buf[64];
	rout_mem.MemStart = rout_mem.MemCur = buf;
	rout_mem.MemEnd = buf + sizeof buf;
	OneChar(ch);
	std::string s((const char *)buf, rout_mem.MemCur - buf);
	rout_mem = save;
	return s;
}

Bool Static_MakeDocPage(Handle hObject, long reason)
{
	DocState &d = *gDoc;
	switch (reason) {
	case BROWSE_SECTION_START: {
		d.section = static_cast<CED_section>(hObject);
		d.page->sections.emplace_back();
		d.column = 0;
		break;
	}
	case BROWSE_COLUMN_START: {
		rdoc::Section &s = d.page->sections.back();
		s.columns.emplace_back();
		rdoc::Column &c = s.columns.back();
		if (CED_GetCountColumn(d.section) > 1) {
			c.widthTw = std::max(0, (int)CED_GetSnakeColumnWidth(d.section, d.column));
			c.spacingTw = std::max(0, (int)CED_GetSnakeColumnSpacing(d.section, d.column));
		}
		d.containers.assign(1, &c.blocks);
		d.column++;
		break;
	}
	case BROWSE_COLUMN_END:
		EndParagraph();
		d.containers.clear();
		break;

	case BROWSE_TABLE_START: {
		EndParagraph();
		d.table = std::make_shared<rdoc::Table>();
		int rows = rout_br.TableRows, cols = rout_br.TableCols;
		d.table->rowHeights.assign(rows, 0);
		for (int r = 0; r < rows; r++) {
			int left = 0, height = 0, a, b, c, e, f, g, h, i, gaph = 0, pos = 0;
			Bool32 header = 0;
			CED_para row = CED_GetTableRow(static_cast<CED_para>(hObject), r);
			if (row && CED_GetTableRowParams(row, &left, &height, &a, &b, &c, &e, &f, &g, &h, &i, &gaph, &pos, &header))
				d.table->rowHeights[r] = std::abs(height);
		}
		d.cellX.assign(cols + 1, 0);
		rdoc::Block b;
		b.kind = rdoc::Block::kTable;
		b.table = d.table;
		Container().push_back(b);
		break;
	}
	case BROWSE_CELL_START: {
		EndParagraph();
		CED_para cell = rout_br.CellHandle;
		rdoc::Cell c;
		c.row = rout_br.IndexTableRow;
		c.col = rout_br.IndexTableCol;
		int rows = 0, cols = 0;
		for (int r = c.row; r < rout_br.TableRows &&
				rout_br.LogicalCells[r * rout_br.TableCols + c.col] == rout_br.IndexTableCell; r++)
			rows++;
		for (int k = c.col; k < rout_br.TableCols &&
				rout_br.LogicalCells[c.row * rout_br.TableCols + k] == rout_br.IndexTableCell; k++)
			cols++;
		c.rows = std::max(1, rows);
		c.cols = std::max(1, cols);
		int cellX = 0, merging = 0, valign = 0, lt = 0, lw = 0, rt = 0, rw = 0, tt = 0, tw = 0, bt = 0, bw = 0, shading = 0, color = 0;
		EDBOX layout;
		if (cell && CED_GetCellParams(cell, &cellX, &merging, &valign, &lt, &lw, &rt, &rw, &tt, &tw, &bt, &bw,
				&layout, &shading, &color)) {
			c.border[0] = lt != ED_BRDR_NONE && lw > 0;
			c.border[1] = rt != ED_BRDR_NONE && rw > 0;
			c.border[2] = tt != ED_BRDR_NONE && tw > 0;
			c.border[3] = bt != ED_BRDR_NONE && bw > 0;
			if (cellX > 0 && c.col + c.cols < (int)d.cellX.size())
				d.cellX[c.col + c.cols] = std::max(d.cellX[c.col + c.cols], cellX);
		}
		d.table->cells.push_back(c);
		d.containers.push_back(&d.table->cells.back().blocks);
		break;
	}
	case BROWSE_CELL_END:
		EndParagraph();
		d.containers.pop_back();
		break;
	case BROWSE_TABLE_END: {
		// column widths from the right edges the cells gave
		std::vector<int> &x = d.cellX;
		int cols = (int)x.size() - 1;
		for (int k = 1; k <= cols; k++) {
			if (x[k] > x[k - 1])
				continue;
			int next = k;
			while (next <= cols && x[next] <= x[k - 1])
				next++;
			int to = next <= cols ? x[next] : x[k - 1] + 1440 * (next - k + 1);
			for (int j = k; j < next && j <= cols; j++)
				x[j] = x[k - 1] + (to - x[k - 1]) * (j - k + 1) / (next - k + 1);
		}
		d.table->colWidths.clear();
		for (int k = 0; k < cols; k++)
			d.table->colWidths.push_back(std::max(1, x[k + 1] - x[k]));
		d.table.reset();
		break;
	}

	case BROWSE_PARAGRAPH_START: {
		EndParagraph();
		CED_para p = static_cast<CED_para>(hObject);
		rdoc::Paragraph para;
		switch (CED_GetAlignment(p) & ALIGN_MASK) {
		case ALIGN_CENTER: para.align = rdoc::Align::Center; break;
		case ALIGN_RIGHT: para.align = rdoc::Align::Right; break;
		case ALIGN_LEFT | ALIGN_RIGHT: para.align = rdoc::Align::Justify; break;
		default: para.align = rdoc::Align::Left;
		}
		EDRECT ind = CED_GetIndent(p);
		para.leftIndent = ind.left;
		para.rightIndent = ind.right;
		para.firstIndent = ind.top;
		EDSIZE iv = CED_GetInterval(p);
		para.spaceBefore = iv.cx;
		para.spaceAfter = iv.cy;
		d.para = para;
		d.inPara = true;
		break;
	}
	case BROWSE_PARAGRAPH_END:
		EndParagraph();
		d.inPara = false;
		break;
	case BROWSE_LINE_START:
		EndWord(d);
		if (d.inLine)
			d.para.lines.push_back(d.line);
		d.line = rdoc::Line();
		d.line.hardBreak = rout_br.EdLineHardBreak != 0;
		d.inLine = true;
		break;
	case BROWSE_LINE_END:
		EndWord(d);
		if (d.inLine)
			d.para.lines.push_back(d.line);
		d.inLine = false;
		break;
	case BROWSE_CHAR: {
		CED_char ch = static_cast<CED_char>(hObject);
		long lang = CED_GetCharFontLang(ch);
		if (lang != rout_opt.Language)
			SetLanguage(lang);
		if (rout_br.EdCharHidden) {
			// the hyphen of a word broken at the line's end: hidden, as the
			// word is joined in a paragraph; the line keeps that it had one
			if (d.inLine && CharText(ch) == "-")
				d.line.brokenWord = true;
			break;
		}
		rdoc::Glyph g;
		g.text = CharText(ch);
		if (g.text.empty())
			break;
		EDRECT r = CED_GetCharLayout(ch);
		if (r.left >= 0 && r.right > r.left && r.bottom > r.top) {
			g.box.left = r.left;
			g.box.top = r.top;
			g.box.right = r.right;
			g.box.bottom = r.bottom;
		}
		// 0 is what letters not confirmed (by the dictionary, ...) get, not
		// a measure: unknown
		if (LETTER *alt = CED_GetAlternatives(ch))
			if (alt[0].probability > 0)
				g.confidence = alt[0].probability * 100 / 255;
		long attr = CED_GetCharFontAttribs(ch);
		g.style.bold = (attr & ED_BOLD) != 0;
		g.style.italic = (attr & ED_ITALIC) != 0;
		g.style.underline = (attr & ED_ULINED) != 0;
		int hp = CED_GetCharFontHeight(ch);
		g.style.halfPoints = hp > 0 ? hp : 24;
		g.style.family = FamilyOf(CED_GetCharFontNum(ch));
		if (!d.inLine) {
			EndWord(d);
			d.line = rdoc::Line();
			d.inLine = true;
		}
		// one glyph a letter: its code makes the word for the dictionary
		LETTER *alt0 = CED_GetAlternatives(ch);
		Byte code = alt0 ? alt0->alternative : 0;
		if (alt0 && IsLetter(code) && g.text.size() <= 4) {
			if (d.word.empty())
				d.wordStart = d.line.glyphs.size();
			d.word += (char)code;
		} else
			EndWord(d);
		d.line.glyphs.push_back(g);
		break;
	}
	case BROWSE_PICTURE: {
		if (!rout_br.PictureData || rout_br.PictureLength < 40 || d.containers.empty())
			break;
		// the paragraph so far, the picture, then the rest of the paragraph
		rdoc::Paragraph props = d.para;
		bool line = d.inLine;
		EndParagraph();
		auto pic = std::make_shared<rdoc::Picture>();
		pic->image.dib.assign(rout_br.PictureData, rout_br.PictureData + rout_br.PictureLength);
		pic->widthTw = rout_br.PictureGoal.cx;
		pic->heightTw = rout_br.PictureGoal.cy;
		rdoc::Block b;
		b.kind = rdoc::Block::kPicture;
		b.picture = pic;
		Container().push_back(b);
		d.para = props;
		d.para.lines.clear();
		if (line) {
			d.line = rdoc::Line();
			d.inLine = true;
		}
		break;
	}
	default:
		break;
	}
	return TRUE;
}

} // namespace

ROUT_FUNC(Bool32) ROUT_MakeDocPage(rdoc::Page *page)
{
	ClearError();
	if (!rout_br.PageHandle) {
		PAGE_NOT_LOADED;
		return FALSE;
	}
	if (!page)
		return FALSE;
	CED_page hPage = rout_br.PageHandle;
	EDSIZE size = CED_GetPageSize(hPage);
	if (size.cx > 0 && size.cy > 0) {
		page->widthTw = size.cx;
		page->heightTw = size.cy;
	}
	EDRECT m = CED_GetPageBorders(hPage);
	if (m.left >= 0 && m.right >= 0 && m.top >= 0 && m.bottom >= 0 &&
			m.left + m.right < page->widthTw && m.top + m.bottom < page->heightTw) {
		page->marginLeftTw = m.left;
		page->marginRightTw = m.right;
		page->marginTopTw = m.top;
		page->marginBottomTw = m.bottom;
	}
	EDSIZE img = CED_GetPageImageSize(hPage);
	page->imageWidth = img.cx;
	page->imageHeight = img.cy;
	EDSIZE dpi = CED_GetPageDpi(hPage);
	if (dpi.cx > 0)
		page->dpiX = dpi.cx;
	if (dpi.cy > 0)
		page->dpiY = dpi.cy;
	page->language = IsoLanguage(CED_GetPageRecogLang(hPage));

	// characters as for UTF-8 text
	long format = rout_opt.Format, code = rout_opt.ActiveCode;
	SetFormat(ROUT_FMT_Text);
	SetActiveCode(ROUT_CODE_UTF8);
	DocState state;
	state.page = page;
	gDoc = &state;
	Bool32 ok = BrowsePage(Static_MakeDocPage, FALSE, FALSE) && !gwLowRC_rout;
	gDoc = nullptr;
	if (format)
		SetFormat(format);
	if (code)
		SetActiveCode(code);
	return ok;
}
