/*
Copyright (c) 1993-2008, Cognitive Technologies
All rights reserved.

Разрешается повторное распространение и использование как в виде исходного кода,
так и в двоичной форме, с изменениями или без, при соблюдении следующих условий:

      * При повторном распространении исходного кода должны оставаться указанное
        выше уведомление об авторском праве, этот список условий и последующий
        отказ от гарантий.
      * При повторном распространении двоичного кода в документации и/или в
        других материалах, поставляемых при распространении, должны сохраняться
        указанная выше информация об авторском праве, этот список условий и
        последующий отказ от гарантий.
      * Ни название Cognitive Technologies, ни имена ее сотрудников не могут
        быть использованы в качестве средства поддержки и/или продвижения
        продуктов, основанных на этом ПО, без предварительного письменного
        разрешения.

ЭТА ПРОГРАММА ПРЕДОСТАВЛЕНА ВЛАДЕЛЬЦАМИ АВТОРСКИХ ПРАВ И/ИЛИ ДРУГИМИ ЛИЦАМИ "КАК
ОНА ЕСТЬ" БЕЗ КАКОГО-ЛИБО ВИДА ГАРАНТИЙ, ВЫРАЖЕННЫХ ЯВНО ИЛИ ПОДРАЗУМЕВАЕМЫХ,
ВКЛЮЧАЯ ГАРАНТИИ КОММЕРЧЕСКОЙ ЦЕННОСТИ И ПРИГОДНОСТИ ДЛЯ КОНКРЕТНОЙ ЦЕЛИ, НО НЕ
ОГРАНИЧИВАЯСЬ ИМИ. НИ ВЛАДЕЛЕЦ АВТОРСКИХ ПРАВ И НИ ОДНО ДРУГОЕ ЛИЦО, КОТОРОЕ
МОЖЕТ ИЗМЕНЯТЬ И/ИЛИ ПОВТОРНО РАСПРОСТРАНЯТЬ ПРОГРАММУ, НИ В КОЕМ СЛУЧАЕ НЕ
НЕСЁТ ОТВЕТСТВЕННОСТИ, ВКЛЮЧАЯ ЛЮБЫЕ ОБЩИЕ, СЛУЧАЙНЫЕ, СПЕЦИАЛЬНЫЕ ИЛИ
ПОСЛЕДОВАВШИЕ УБЫТКИ, СВЯЗАННЫЕ С ИСПОЛЬЗОВАНИЕМ ИЛИ ПОНЕСЕННЫЕ ВСЛЕДСТВИЕ
НЕВОЗМОЖНОСТИ ИСПОЛЬЗОВАНИЯ ПРОГРАММЫ (ВКЛЮЧАЯ ПОТЕРИ ДАННЫХ, ИЛИ ДАННЫЕ,
СТАВШИЕ НЕГОДНЫМИ, ИЛИ УБЫТКИ И/ИЛИ ПОТЕРИ ДОХОДОВ, ПОНЕСЕННЫЕ ИЗ-ЗА ДЕЙСТВИЙ
ТРЕТЬИХ ЛИЦ И/ИЛИ ОТКАЗА ПРОГРАММЫ РАБОТАТЬ СОВМЕСТНО С ДРУГИМИ ПРОГРАММАМИ,
НО НЕ ОГРАНИЧИВАЯСЬ ЭТИМИ СЛУЧАЯМИ), НО НЕ ОГРАНИЧИВАЯСЬ ИМИ, ДАЖЕ ЕСЛИ ТАКОЙ
ВЛАДЕЛЕЦ ИЛИ ДРУГОЕ ЛИЦО БЫЛИ ИЗВЕЩЕНЫ О ВОЗМОЖНОСТИ ТАКИХ УБЫТКОВ И ПОТЕРЬ.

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


// HTML.cpp

//********************************************************************
//
// HTML.cpp - формат HTML
//
// This file creation date: 27.05.99
// By Eugene Pliskin pliskin@cs.isa.ac.ru
//********************************************************************


#include <string.h>
#include <string>
#include <sstream>
#include <vector>

#include "stdafx.h"
#include "rout_own.h"
#include "compat_defs.h"

thread_local static std::string gPageFilesFolder;

using namespace std;

static Bool Static_MakeHTML(Handle hObject, long reason);

static Bool FontStyle(ulong newStyle);
static Bool BeginParagraph(CED_para hObject);
static Bool CellStart();
static void TrimCellEnd();
static Bool CalcCellSpan();
static Bool OptimizeTags();
static Bool Picture();
static Bool CreatePageFilesFolder();

thread_local static ulong sFontStyle = 0;		// Стиль шрифта
thread_local static long rowspan = 0, colspan = 0;
thread_local static Bool hocrmode = FALSE; // If true, print hOCR tags to output.

//********************************************************************
Bool MakeHTML()
{
/* Формат HTML.

   Включаются таблицы.
   Концы строк сохраняются, если gPreserveLineBreaks = TRUE.
*/
	sFontStyle = 0;			// Стиль шрифта
	hocrmode = FALSE;

	return BrowsePage(Static_MakeHTML,
				FALSE,		// wantSkipTableCells
				FALSE);		// wantSkipParagraphs

}
//********************************************************************
Bool MakeHOCR() {
    sFontStyle = 0;
    hocrmode = TRUE;
    return BrowsePage(Static_MakeHTML, FALSE, FALSE);
}

/*!
\brief \~english Put stream bufer into buffer for OCR results.
       \~russian Поместить содержимое строкового потока в буфер
                 результатов распознавания.
*/
static Bool
strm2buf(const ostringstream& outStrm)
{
	unsigned long sizeMem = outStrm.str().size();
	// проверим достаточность памяти
	CHECK_MEMORY(sizeMem + 10);

	::memcpy(rout_mem.MemCur, outStrm.str().c_str(), sizeMem);
	rout_mem.MemCur += sizeMem;

	return TRUE;
}



/*!
\brief \~english Put info about hOCR text line into buffer for OCR results.
       \~russian Поместить текстовую строку hOCR в буфер результатов распознавания.
*/
static Bool
writeHocrLineStartTag(Byte* pLineStart, const edRect& rcLine, const unsigned int iLine)
{
	ASSERT(pLineStart);
	ostringstream outStrm;
	outStrm << "<span class='ocr_line' id='line_" << iLine << "' "
		<< "title=\"bbox "
		<< rcLine.left << " "
		<< rcLine.top << " "
		<< rcLine.right << " "
		<< rcLine.bottom << "\">";
	outStrm.write(reinterpret_cast<const char*>(pLineStart), rout_mem.MemCur - pLineStart);

	unsigned long sizeMem = outStrm.str().size();
	// проверим достаточность памяти
	CHECK_MEMORY(sizeMem + 10);

	::memcpy(pLineStart, outStrm.str().c_str(), sizeMem);
	rout_mem.MemCur = pLineStart + sizeMem;

	return TRUE;
}



static bool
isGoodCharRect(const edRect& rc)
{
	bool goodCharRect = true;
	goodCharRect = goodCharRect && (rc.left != -1);
	goodCharRect = goodCharRect && (rc.left != 65535);
	goodCharRect = goodCharRect && (rc.right != 65535);
	goodCharRect = goodCharRect && (rc.top != 65535);
	goodCharRect = goodCharRect && (rc.bottom != 65535);
	return goodCharRect;
}

// decided to use CHECK_MEMORY macro in case it becomes a function which does more things than check if gMemCur+a>gMemEnd
// as a consequence, this function assures that allocated memory in gMemCur is enough.
static Bool
writeHocrCharBBoxesInfo(const std::vector<edRect > &charBboxes, const unsigned int iLine)
{
	ostringstream outStrm;
	outStrm << "<span class='ocr_cinfo' title=\"x_bboxes ";

	for (unsigned int i = 0; i < charBboxes.size(); i++) {
		outStrm << charBboxes[i].left << " " << charBboxes[i].top << " "
				<< charBboxes[i].right << " " << charBboxes[i].bottom << " ";
	}

	outStrm << "\"></span>";

	unsigned long sizeMem = outStrm.str().size();

	// (check memory assures gMemCur can store and has 10 bytes extra).
	// the comment below was copied from writeHocrLine
	// проверим достаточность памяти
	CHECK_MEMORY(sizeMem + 10);

	::memcpy(rout_mem.MemCur, outStrm.str().c_str(), sizeMem);
	rout_mem.MemCur += sizeMem;

	return TRUE;
}


//********************************************************************
Bool Static_MakeHTML(
			Handle hObject,
			long reason	// См. enum BROWSE_REASON
			)
{
    //! \~russian прямоугольник символа
	edRect r = {0};

	thread_local static unsigned int iPage(1);
    //! \~russian прямоугольник строки
	//! \~english rectangle state variable, for the current line, is expanded per incoming char.
	thread_local static edRect rcLine = {0};
    //! \~russian прямоугольник строки
	//! \~english true if last none-space character was in line (i.e had a valid bbox).
	thread_local static bool isInLine(false);
    //! \~russian номер текущей строки
	//! \~english state flag for current line nr.
	thread_local static unsigned int iLine(1);
    //! \~russian позиция начала строки в текстовом буфере вывода
	thread_local static Byte* pLineStart = 0;
	//! \~english is the ptr to the location that gMemCur pointed to when reason was BROWSE_LINE_START

	thread_local static std::vector<edRect >	currentLineCharBBoxes;
	currentLineCharBBoxes.reserve(200);


	// В конце вызывается WordControl

	switch(reason)
	{
		case BROWSE_CHAR: // Символ
		{
			// Установить язык
			long lang = CED_GetCharFontLang(static_cast<CED_char>(hObject));
			if (lang != rout_opt.Language)
				SetLanguage(lang);
			// Стиль шрифта
			FontStyle(CED_GetCharFontAttribs(static_cast<CED_char>(hObject)));

			r = CED_GetCharLayout(static_cast<CED_char>(hObject));
           		currentLineCharBBoxes.push_back(r);

			// Записать символ
            		if(isGoodCharRect(r) && hocrmode)
			{
                		if (0 == isInLine)
				// начнем определение границ строки
				{
					if (isGoodCharRect(r))
					{
						rcLine = r;
						isInLine = true;
					}
				}
				else
				{
					if (isGoodCharRect(r))
					{
						rcLine.left = MIN(rcLine.left, r.left);
						rcLine.top = MIN(rcLine.top, r.top);
						rcLine.right = MAX(rcLine.right, r.right);
						rcLine.bottom = MAX(rcLine.bottom, r.bottom);
					}
					else
					{
					}
				}
            }
            ONE_CHAR(static_cast<CED_char>(hObject));

			break;
		}
		case BROWSE_LINE_START:
			// Начало строки текста
			pLineStart = rout_mem.MemCur;
			::memset(&rcLine, 0, sizeof(rcLine));
			break;

		case BROWSE_LINE_END:
			// Конец строки текста
			if (hocrmode)
				writeHocrLineStartTag(pLineStart, rcLine, iLine);
			FontStyle(0);

			// write character bounding boxes info
			if (currentLineCharBBoxes.size())
				if (hocrmode)
					writeHocrCharBBoxesInfo(currentLineCharBBoxes, iLine);
			currentLineCharBBoxes.resize(0);


			isInLine = false;
			if ( rout_opt.PreserveLineBreaks || rout_br.EdLineHardBreak )
			{
				PUT_STRING("<br>");
			}

			iLine++;
			// close HocrLine tag (opened only in hOCR)
			if (hocrmode)
				PUT_STRING("</span>");

			NEW_LINE;
			break;

		case BROWSE_PARAGRAPH_START:
			// Начало абзаца
			FontStyle(0);
			if (!rout_br.CellHandle)	// a cell's lines go straight into <td>
				BeginParagraph(static_cast<CED_para>(hObject));
			break;

		case BROWSE_PARAGRAPH_END:
			// Конец абзаца
			FontStyle(0);
			if (!rout_br.CellHandle)
				{
				PUT_STRING("</p>");
				NEW_LINE;
				}
			break;

		case BROWSE_PAGE_START:
			// Start of page.
			FontStyle(0);
			{
				ostringstream outStrm;
				outStrm << "<!DOCTYPE html PUBLIC \"-//W3C//DTD HTML 4.01 "
					       "Transitional//EN\""
						   " \"http://www.w3.org/TR/html4/loose.dtd\">" << endl;
				outStrm << "<html><head><title></title>" << endl;
				if (rout_opt.ActiveCode==ROUT_CODE_UTF8)
				{
					outStrm << "<meta http-equiv=\"Content-Type\""
						       " content=\"text/html;charset=utf-8\" >" << endl;
				}
				outStrm << "<meta name='ocr-system' content='openocr'>" << endl;
				outStrm << "</head>" << endl << "<body>";
				strm2buf(outStrm);
			}
			{
				ostringstream outStrm;
				EDSIZE sizeImage(CED_GetPageImageSize(static_cast<CED_page>(hObject)));
				const char* pImageName = CED_GetPageImageName(static_cast<CED_page>(hObject));
				assert(pImageName);
				//пример <div class='ocr_page' title='image "page-000.pbm"; bbox 0 0 4306 6064'>
				outStrm << "<div class='ocr_page' id='page_" << iPage << "' ";
				outStrm << "title='image \"" << pImageName << "\"; bbox 0 0 "
					<< sizeImage.cx << " " << sizeImage.cy << "'>" << endl;
				strm2buf(outStrm);
				++iPage;
			}
			break;

		case BROWSE_PAGE_END:
			// Конец страницы
			PUT_STRING("</div>");
			// Конец документа
			PUT_STRING("</body></html>\n");
			iLine = 1;
			break;

		case BROWSE_TABLE_START:
			// Начало таблицы
			FontStyle(0);
			PUT_STRING("<table border>");
			break;

		case BROWSE_TABLE_END:
			// Конец таблицы
			FontStyle(0);
			PUT_STRING("</table>");
			break;

		case BROWSE_ROW_START:
			// Начало строки таблицы
			PUT_STRING("<tr>");
			break;

		case BROWSE_CELL_END:
			FontStyle(0);
			TrimCellEnd();
			PUT_STRING("</td>");
			break;

		case BROWSE_ROW_END:
			PUT_STRING("</tr>");
			NEW_LINE;
			break;

		case BROWSE_CELL_START:
			// Начало ячейки таблицы
			CellStart();
			break;

		case BROWSE_PICTURE:
			// Картинка
			Picture();
			break;

		}

	// Слежение за словами и строками
	WORDS_CONTROL(reason);

	// Устранение избыточных тегов
	OptimizeTags();

	return TRUE;	// Продолжить просмотр
}
//********************************************************************
static Bool FontStyle(ulong newStyle)
{

if ((newStyle & FONT_BOLD) &&
				(!(sFontStyle & FONT_BOLD) ||
				  (sFontStyle & FONT_LIGHT)))
	{PUT_STRING("<b>");}

else if ((sFontStyle & FONT_BOLD) &&
				(!(newStyle & FONT_BOLD) ||
				  (newStyle & FONT_LIGHT)))
	{PUT_STRING("</b>");}

if ((newStyle & FONT_ITALIC) &&
				(!(sFontStyle & FONT_ITALIC) ))
	{PUT_STRING("<i>");}

else if ((sFontStyle & FONT_ITALIC) &&
				(!(newStyle & FONT_ITALIC) ))
	{PUT_STRING("</i>");}

if ((newStyle & FONT_UNDERLINE) &&
	!(sFontStyle & FONT_UNDERLINE))
	{PUT_STRING("<u>");}

else if ((sFontStyle & FONT_UNDERLINE) &&
		 !(newStyle & FONT_UNDERLINE))
	{PUT_STRING("</u>");}

// Запомнить шрифт
sFontStyle = newStyle;
return TRUE;
}
//********************************************************************
static Bool BeginParagraph(CED_para hObject)
{
	const char *p = NULL;
	char buf[80] = "";
        edBox b = CED_GetLayout(hObject);
        ulong alignment = CED_GetAlignment(hObject);

        switch (alignment & ALIGN_MASK)	{
	case ALIGN_CENTER:
		p = "center";
		break;

	case (ALIGN_LEFT | ALIGN_RIGHT):
		p = "justify";
		break;

	case ALIGN_LEFT:
	default:
		// "left" by default
	    ;
    }

    PUT_STRING("<p");
    if (p) {
        sprintf(buf, " align=%s", p);
        PUT_STRING(buf);
    }

    if (b.x != -1 && hocrmode) {
        sprintf(buf, " title=\"bbox %d %d %d %d\"", b.x, b.y, b.x + b.w, b.y
                + b.h);
        PUT_STRING(buf);
    }
    PUT_STRING(">");

    return TRUE;
}
//********************************************************************
static Bool CellStart()
{
// Ячейка таблицы
	char buf[80] = "";

	// Вычислить размер ячейки
	CalcCellSpan();

	if ( rowspan == 1 && colspan == 1 )
		strcpy(buf,"<td>");

	else if ( rowspan > 1 && colspan == 1 )
		sprintf(buf,"<td rowspan=%ld>",rowspan);

	else if ( rowspan == 1 && colspan > 1 )
		sprintf(buf,"<td colspan=%ld>",colspan);

	else // ( rowspan > 1 && colspan > 1 )
		sprintf(buf,"<td rowspan=%ld colspan=%ld>",rowspan,colspan);

	PUT_STRING(buf);
	return TRUE;
}
//********************************************************************
static Bool CalcCellSpan()
{
// Вычислить размер ячейки
	long row,col;

	rowspan = 0;
	colspan = 0;

	// Просмотр вниз от текущей ячейки
	row = rout_br.IndexTableRow;
	col = rout_br.IndexTableCol;

	while ( row < rout_br.TableRows &&
			rout_br.IndexTableCell == rout_br.LogicalCells[row*rout_br.TableCols+col]
		  )
		{
		rowspan++;
		row++;
		}

	// Просмотр вправо от текущей ячейки
	row = rout_br.IndexTableRow;
	col = rout_br.IndexTableCol;

	while ( col < rout_br.TableCols &&
			rout_br.IndexTableCell == rout_br.LogicalCells[row*rout_br.TableCols+col]
		  )
		{
		colspan++;
		col++;
		}

	ASSERT(rowspan>0 && colspan>0);
	return TRUE;
}
//********************************************************************
static Bool OptimizeTags()
{
	// Устранение избыточных тегов
	long l1 = 0, l2 = 0;
	char *p;

#define SUBST(a,b) {\
		l1 = strlen(a);\
		l2 = strlen(b);\
		p = (char*)rout_mem.MemCur - l1;\
		if (!memcmp(a,p,l1))\
			{\
			strcpy(p,b);\
			rout_mem.MemCur -= l1 - l2;\
			}\
		}

	SUBST("<td><p>","<td>");
	SUBST("</p><td>","<td>");
	SUBST("</p></table>","</table>");
	SUBST("<p></p>","");
	SUBST("<br></p>","</p>");

	return TRUE;
}
//********************************************************************
// Drops the line break and white space the last line of a cell left.
static void TrimCellEnd()
{
	for (;;)
		{
		char *p = (char*)rout_mem.MemCur;
		if (p > (char*)rout_mem.MemStart && (p[-1] == '\n' || p[-1] == '\r' || p[-1] == ' '))
			rout_mem.MemCur--;
		else if (p - 4 >= (char*)rout_mem.MemStart && !memcmp(p - 4, "<br>", 4))
			rout_mem.MemCur -= 4;
		else
			break;
		}
	*(char*)rout_mem.MemCur = 0;
}
//********************************************************************
static Bool Picture()
{
/* Картинка.

	gPictureNumber - img number 1
	gPictureData   - DIB address, wiith header
	gPictureLength - DIB length, with header

	1. Создать подпапку для картинок "<page>_files"
	2. Записать картинку в BMP-файл <номер>.bmp.
	3. Вставить тег "img" со ссылкой на файл картинки.
*/
	// create folder for images gPageFilesFolder.
	if ( !CreatePageFilesFolder() )
		return FALSE;

	char dir[_MAX_PATH], name[_MAX_PATH], ext[_MAX_EXT];
	split_path(rout_opt.PageName, dir, name, ext);
	std::string rel = gPageFilesFolder + "/" + std::to_string(rout_br.PictureNumber) + ".bmp";
	std::string abs = dir[0] ? std::string(dir) + "/" + rel : rel;

	if ( !WritePictureToBMP_File(
					rout_br.PictureData,
					rout_br.PictureLength,
					(char*)abs.c_str())
		)
		return FALSE;

	// write img html tag: the file name as a URL, quoted; for the alt text
	// as text
	std::string url, alt;
	for (unsigned char c : rel) {
		if (c <= ' ' || c >= 0x7F || strchr("\"#%&'<>?", c)) {
			char hex[4];
			snprintf(hex, sizeof hex, "%%%02X", c);
			url += hex;
		} else
			url += (char)c;
		switch (c) {
		case '&': alt += "&amp;"; break;
		case '<': alt += "&lt;"; break;
		case '>': alt += "&gt;"; break;
		case '"': alt += "&quot;"; break;
		default: alt += (char)c;
		}
	}
	std::string tag = "<img src=\"" + url + "\" width=" +
		std::to_string(rout_br.PictureGoal.cx * 72L / 1440L) + " height=" +
		std::to_string(rout_br.PictureGoal.cy * 72L / 1440L) + " alt=\"" + alt + "\">";
	PUT_STRING(tag.c_str());
	return TRUE;
}
//********************************************************************

/**
 * Create a subdirectory to hold image files for html document.
 */
static Bool CreatePageFilesFolder() {
    char dir[_MAX_PATH], name[_MAX_PATH], ext[_MAX_EXT];

    if (!rout_opt.PageName[0])
        return FALSE;

    split_path(rout_opt.PageName, dir, name, ext);
    gPageFilesFolder = std::string(name) + "_files";
    std::string path = dir[0] ? std::string(dir) + "/" + gPageFilesFolder : gPageFilesFolder;
    if (CreateDirectory((char*)path.c_str(), 0) == FALSE) {
        uint32_t err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS) {
            DEBUG_PRINT("CreatePageFilesFolder error = %d",err);
            return FALSE;
        }
    }

    return TRUE;
}
//********************************************************************
