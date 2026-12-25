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

//Filename wrapper.cpp
//Created 13.01.99 by Bozhenov Artem,(c) CT inc.
//#include "stdafx.h"
#include <string.h>
#include "stdafx.h"
#include "ced_struct.h"
#include "cedint.h"

char logName[_MAX_PATH];
FILE *logStream;

/* Chops off 32 bits on 64 bit machines, but it is ok, since
 * the result is only used informally.
 */
#define pointer_to_num(x) ((unsigned int)reinterpret_cast<unsigned long>(x))

//create page
CED_FUNC(CED_page) CED_CreatePage(char * _imageName,EDSIZE _sizeOfImage,EDSIZE _dpi,int _turn,
					  int _pageNumber,EDSIZE _sizeInTwips, EDRECT _pageBordersInTwips, char _unrecogChar, Bool32 _resizeToFit)
{
	if (logName[0]&&(!logStream))
		logStream=fopen(logName,"at");
	else if (logStream)
		fprintf(logStream,"ERROR: Page Was Not Deleted Properly\n");
	if (logStream)
	{
		fprintf(logStream,"\n\nCreatePage params: %s,(%d,%d),(%d,%d),%d,%d,(%d,%d),(%d,%d,%d,%d),%c,%d\n",_imageName,_sizeOfImage.cx,_sizeOfImage.cy,_dpi.cx,_dpi.cy,_turn,
					  _pageNumber,_sizeInTwips.cx,_sizeInTwips.cy, _pageBordersInTwips.left, _pageBordersInTwips.top, _pageBordersInTwips.right, _pageBordersInTwips.bottom,
					  _unrecogChar, _resizeToFit);
		fflush(logStream);
	}
	CEDPage * ret=new CEDPage;
	ret->imageName=_imageName ? _imageName : "";
	ret->sizeOfImage.cx=_sizeOfImage.cx;
	ret->sizeOfImage.cy=_sizeOfImage.cy;
	ret->dpi.cx=_dpi.cx;
	ret->dpi.cy=_dpi.cy;
	ret->turn=_turn;
	ret->pageNumber=_pageNumber;
	ret->pageSizeInTwips.cx=_sizeInTwips.cx;
	ret->pageSizeInTwips.cy=_sizeInTwips.cy;
	ret->pageBordersInTwips.bottom=_pageBordersInTwips.bottom;
	ret->pageBordersInTwips.top=_pageBordersInTwips.top;
	ret->pageBordersInTwips.left=_pageBordersInTwips.left;
	ret->pageBordersInTwips.right=_pageBordersInTwips.right;
	ret->unrecogChar=_unrecogChar;
	ret->resizeToFit=_resizeToFit;
	ret->recogLang=PUMA_LANG_RUSENG;
	if (logStream)
	{
		fprintf(logStream,"CreatePage returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

//create foont
CED_FUNC(Bool32) CED_CreateFont(CED_page hEdPage, uchar fontNumber, uchar fontPitchAndFamily, uchar fontCharset,
				char* fontName)
{
	if (logStream)
	{
		fprintf(logStream,"CreateFont params: %x,%hd,%hd,%hd,%s\n", pointer_to_num(hEdPage), fontNumber, fontPitchAndFamily, fontCharset,
				fontName);
		fflush(logStream);
	}
	Bool ret=(hEdPage)->CreateFont(fontNumber,fontPitchAndFamily,fontCharset,fontName);
	if (logStream)
	{
		fprintf(logStream,"CreateFont returned %i\n",ret);
		fflush(logStream);
	}
	return ret;
}

CED_FUNC(Bool32) CED_CreatePicture(CED_page hEdPage, int pictNumber, EDSIZE pictSize, EDSIZE pictGoal, int pictAlign, int type, void * data, int len)
{
	if (logStream)
	{
		fprintf(logStream,"CreatePicture params: %x,%i,(%i,%i),(%i,%i),%i,%i,%x,%i\n", pointer_to_num(hEdPage), pictNumber, pictSize.cx, pictSize.cy, pictGoal.cx, pictGoal.cy, pictAlign, type, pointer_to_num(data), len);
		fflush(logStream);
	}
	Bool ret=(hEdPage)->CreatePicture(pictNumber,pictSize,pictGoal,pictAlign,type,data,len);
	if (logStream)
	{
		fprintf(logStream,"CreatePicture returned %i\n",ret);
		fflush(logStream);
	}
	return ret;
}
//create section

CED_FUNC(CED_section) CED_CreateSection(CED_page hEdPage,EDRECT border, int colInterval, int numOfCols,
								   EDCOL* colInfo, char sectionBreak, int width, int height,
								   char orientation, int headerY, int footerY)
{
	if (logStream)
	{
		fprintf(logStream,"CreateSection params: %x,(%i,%i,%i,%i),%i,%i,%x,%hd,%i,%i,%hd,%i,%i\n", pointer_to_num(hEdPage), border.left, border.top, border.right, border.bottom,
			colInterval, numOfCols, pointer_to_num(colInfo), sectionBreak, width, height, orientation, headerY, footerY);
		fflush(logStream);
	}
	CEDSection *sect =(hEdPage)->InsertSection();
	memcpy(&(sect->borders),&border,sizeof(border));
	sect->colInterval=colInterval;
	sect->sectionBreak=sectionBreak;
	sect->width=width;
	sect->height=height;
	sect->orientation=orientation;
	sect->headerY=headerY;
	sect->footerY=footerY;
	sect->numSnakeCols=numOfCols;
	if (colInfo)
		sect->colInfo.assign(colInfo, colInfo + numOfCols);
	else
	{
		EDCOL unset;
		unset.width = unset.space = -1;	// was memset(-1): all bits set
		sect->colInfo.assign(numOfCols, unset);
	}
	if (logStream)
	{
		fprintf(logStream,"CreateSection returned %x\n", pointer_to_num(sect));
		fflush(logStream);
	}
	return sect;
}

CED_FUNC(Bool32) CED_SetSectLineBetCol( CED_section hEdSection, Bool32 lineBetCol)
{
	if (logStream)
	{
		fprintf(logStream,"SetSectLineBetCol params: %x,%i\n", pointer_to_num(hEdSection), lineBetCol);
		fflush(logStream);
	}
	(hEdSection)->lineBetCol=lineBetCol;
	if (logStream)
	{
		fprintf(logStream,"SetSectLineBetCol returned %i\n",TRUE);
		fflush(logStream);
	}
	return TRUE;
}

//create column
CED_FUNC(CED_para) CED_CreateColumn( CED_section hEdSection)
{
	if (logStream)
	{
		fprintf(logStream,"CreateColumn params: %x\n", pointer_to_num(hEdSection));
		fflush(logStream);
	}
	auto ret=((hEdSection)->CreateColumn());
	if (logStream)
	{
		fprintf(logStream,"CreateColumn returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

//create frame
CED_FUNC(CED_para) CED_CreateFrame(CED_section hEdSection, CED_para hEdColumn, edBox rect,
								 char position, int borderSpace, int dxfrtextx, int dxfrtexty)
{
	if (logStream)
	{
		fprintf(logStream,"CreateFrame params: %x,%x,(%i,%i,%i,%i),%hd,%i,%i,%i\n", pointer_to_num(hEdSection), pointer_to_num(hEdColumn), rect.x, rect.y, rect.w, rect.h,
								 position, borderSpace, dxfrtextx, dxfrtexty);
		fflush(logStream);
	}
	auto ret=((hEdSection)->CreateFrame(hEdColumn,rect,position,borderSpace,dxfrtextx,dxfrtexty));
	if (logStream)
	{
		fprintf(logStream,"CreateFrame returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

CED_FUNC(Bool32) CED_SetFrameFlag(CED_para hEdFrame, int flag)
{
	if (logStream)
	{
		fprintf(logStream,"SetFrameFlag params: %x,%x\n", pointer_to_num(hEdFrame), flag);
		fflush(logStream);
	}
	((hEdFrame)->Descr<EDFRAMEDESCR>())->flag=flag;
	if (logStream)
	{
		fprintf(logStream,"SetFrameFlag returned %i\n",TRUE);
		fflush(logStream);
	}
	return TRUE;
}

//create table
CED_FUNC(CED_para) CED_CreateTable(  CED_section hEdSection, CED_para hObject)
{
	if (logStream)
	{
		fprintf(logStream,"CreateTable params: %x,%x\n", pointer_to_num(hEdSection), pointer_to_num(hObject));
		fflush(logStream);
	}
	auto ret=((hEdSection)->CreateTable(hObject));
	if (logStream)
	{
		fprintf(logStream,"CreateTable returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

CED_FUNC(CED_para) CED_CreateTableRow(CED_section hEdSection, CED_para hEdTable,
	int left, int rowHeight,
	int leftBrdrType, int leftBrdrWidth,
	int rightBrdrType, int rightBrdrWidth,
	int topBrdrType, int topBrdrWidth,
	int bottomBrdrType, int bottomBrdrWidth,
	int gaph, int position, Bool32 header)
{
	if (logStream)
	{
		fprintf(logStream,"CreateTableRow params: %x,%x,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i\n", pointer_to_num(hEdSection), pointer_to_num(hEdTable),
		left, rowHeight, leftBrdrType, leftBrdrWidth, rightBrdrType,
		rightBrdrWidth, topBrdrType, topBrdrWidth, bottomBrdrType,
		bottomBrdrWidth, gaph, position, header);
		fflush(logStream);
	}
	auto ret=((hEdSection)->CreateTableRow(hEdTable,
	left, rowHeight, leftBrdrType, leftBrdrWidth, rightBrdrType,
	rightBrdrWidth, topBrdrType, topBrdrWidth, bottomBrdrType,
	bottomBrdrWidth, gaph, position, header));

	if (logStream)
	{
		fprintf(logStream,"CreateTableRow returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

// create table's cell
CED_FUNC(CED_para) CED_CreateCell(CED_section hEdSection,CED_para hEdRow, int cellX, int merging, int vertTextAlign,
					  int leftBrdrType, int leftBrdrWidth,
					  int rightBrdrType, int rightBrdrWidth,
					  int topBrdrType, int topBrdrWidth,
					  int bottomBrdrType, int bottomBrdrWidth,
					  EDBOX layout, int shading, int color)
{
	if (logStream)
	{
		fprintf(logStream,"CreateCell params: %x,%x,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,%i,(%i,%i,%i,%i),%i,%i\n", pointer_to_num(hEdSection), pointer_to_num(hEdRow),
			cellX, merging, vertTextAlign, leftBrdrType, leftBrdrWidth,
			rightBrdrType, rightBrdrWidth, topBrdrType, topBrdrWidth, bottomBrdrType,
			bottomBrdrWidth, layout.x, layout.y, layout.w, layout.h, shading, color);
		fflush(logStream);
	}
	auto ret=( (hEdSection) -> CreateCell(hEdRow, cellX, merging, vertTextAlign, leftBrdrType, leftBrdrWidth, rightBrdrType, rightBrdrWidth, topBrdrType, topBrdrWidth, bottomBrdrType, bottomBrdrWidth, layout, shading, color));
	if (logStream)
	{
		fprintf(logStream,"CreateCell returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

CED_FUNC(Bool32) CED_SetCellFlag(CED_para hEdCell, int flag)
{
	if (logStream)
	{
		fprintf(logStream,"SetCellFlag params: %x,%x\n", pointer_to_num(hEdCell), flag);
		fflush(logStream);
	}
	((hEdCell)->Descr<EDCELLDESCR>())->flag=flag;
	if (logStream)
	{
		fprintf(logStream,"SetCellFlag returned %i\n",TRUE);
		fflush(logStream);
	}
	return TRUE;
}
//create paragraph

CED_FUNC(CED_para) CED_CreateParagraph(CED_section hEdSection, CED_para hObject,
						   int align, EDRECT indent, int UserNum,
						   int FlagBorder, EDSIZE interval,
						   EDBOX layout, int  color, int  shading,
						   int spaceBetweenLines, char spcBtwLnsMult,
						   char  keep)
{
	if (logStream)
	{
		fprintf(logStream,"CreateParagraph params: %x,%x,%i,(%i,%i,%i,%i),%i,%i,(%i,%i),(%i,%i,%i,%i),%i,%i,%i,%hd,%hd\n",
		        pointer_to_num(hEdSection), pointer_to_num(hObject),align,indent.left,indent.top,indent.right,indent.bottom,UserNum,FlagBorder,interval.cx,interval.cy,layout.x,layout.y,layout.w,layout.h, color, shading, spaceBetweenLines, spcBtwLnsMult, keep);
		fflush(logStream);
	}
	auto ret=((hEdSection)->CreateParagraph(hObject,align,indent,UserNum,FlagBorder,interval,layout, color, shading, spaceBetweenLines, spcBtwLnsMult, keep));
	if (logStream)
	{
		fprintf(logStream,"CreateParagraph returned %x\n", pointer_to_num(ret));
		fflush(logStream);
	}
	return ret;
}

//set boundary of paragraph
CED_FUNC(Bool32) CED_SetParaBorders(CED_para hEdParagraph,
					  int leftBrdrType, int leftBrdrWidth,
					  int rightBrdrType, int rightBrdrWidth,
					  int topBrdrType, int topBrdrWidth,
					  int bottomBrdrType, int bottomBrdrWidth,int brdrBtw)
{
	if (logStream)
	{
		fprintf(logStream,"SetParaBorders params: %x,%i,%i,%i,%i,%i,%i,%i,%i,%i\n", pointer_to_num(hEdParagraph),
			leftBrdrType, leftBrdrWidth,
			rightBrdrType, rightBrdrWidth, topBrdrType, topBrdrWidth, bottomBrdrType,
			bottomBrdrWidth,brdrBtw);
		fflush(logStream);
	}
	(hEdParagraph)->leftBrdrType=leftBrdrType;
	(hEdParagraph)->leftBrdrWidth=leftBrdrWidth;
	(hEdParagraph)->rightBrdrType=rightBrdrType;
	(hEdParagraph)->rightBrdrWidth=rightBrdrWidth;
	(hEdParagraph)->topBrdrType=topBrdrType;
	(hEdParagraph)->topBrdrWidth=topBrdrWidth;
	(hEdParagraph)->bottomBrdrType=bottomBrdrType;
	(hEdParagraph)->bottomBrdrWidth=bottomBrdrWidth;
	(hEdParagraph)->brdrBtw=brdrBtw;
	if (logStream)
	{
		fprintf(logStream,"SetParaBorders returned %i\n",TRUE);
		fflush(logStream);
	}
	return TRUE;
}


//create line
CED_FUNC(CED_line) CED_CreateLine(CED_para hEdParagraph, Bool32 hardBreak, int defChrFontHeight)
{
	if (logStream)
	{
		fprintf(logStream,"CreateLine params: %x,%i,%i\n",
		        pointer_to_num(hEdParagraph), hardBreak, defChrFontHeight);
		fflush(logStream);
	}
	CEDLine * lin=(hEdParagraph)->InsertLine();
	lin->hardBreak=hardBreak;
	lin->defChrFontHeight=defChrFontHeight;
	if (logStream)
	{
		fprintf(logStream,"CreateLine returned %x\n", pointer_to_num(lin));
		fflush(logStream);
	}
	return lin;
}

CED_FUNC(Bool32) CED_SetLineParams(CED_line hEdLine, Bool32 hardBreak, int defChrFontHeight)
{
	if (logStream)
	{
		fprintf(logStream,"SetLineParams params: %x,%i,%i\n",
		        pointer_to_num(hEdLine), hardBreak, defChrFontHeight);
		fflush(logStream);
	}
	CEDLine * lin=(hEdLine);
	if (!lin) return FALSE;
	lin->hardBreak=hardBreak;
	lin->defChrFontHeight=defChrFontHeight;
	if (logStream)
	{
		fprintf(logStream,"SetLineParams returned %i\n",TRUE);
		fflush(logStream);
	}
	return TRUE;
}

//create symbol
CED_FUNC(CED_char) CED_CreateChar(CED_line hEdLine, EDRECT layout,
								letterEx* alternatives, int fontHeight,
								int fontNum, int fontAttribs, int fontLang,
								int foregroundColor,
								int backgroundColor)
{
	CEDChar *chr=(hEdLine)->InsertChar();
	chr->fontHeight=fontHeight;
	chr->fontNum=fontNum;
	chr->fontAttribs=fontAttribs;
	chr->foregroundColor=foregroundColor;
	chr->backgroundColor=backgroundColor;
	chr->fontLang=fontLang;
	memcpy(&(chr->layout),&layout,sizeof(layout));
	int i=0;
	if (alternatives!=0)
	{
		while ((alternatives[i].probability & 1) == 1)	// more alternatives follow
		{
			if(alternatives[i].alternative<' ')
				alternatives[i].alternative=' ';
			i++;
		}
		chr->alternatives.assign(alternatives, alternatives + i + 1);
	}
	else
	{
		letterEx blank;
		memset(&blank, 0, sizeof(blank));
		blank.alternative=' ';
		blank.probability=254;
		chr->alternatives.assign(1, blank);
	}
	memcpy(&(chr->layout),&layout,sizeof(layout));
	return chr;

}

//delete all
CED_FUNC(void) CED_DeletePage(CED_page hEdPage)
{
	delete hEdPage;
	if (logStream)
	{
		fprintf(logStream,"DeletePage params %x\n", pointer_to_num(hEdPage));
		fclose(logStream);
		logStream=0;
	}
}

//get description of page

CED_FUNC(CED_page) CED_ReadFormattedEd(char * lpEdFile,Bool32 readFromFile, uint32_t bufLen)
{
	return CED_FormattedLoad(lpEdFile, readFromFile,bufLen);
}

CED_FUNC(Bool32) CED_WriteFormattedEd(char * lpEdFileName, CED_page hEdPage)
{
	if (logStream)
	{
		fprintf(logStream,"WriteFormattedEd params: %s,%x\n", lpEdFileName, pointer_to_num(hEdPage));
		fflush(logStream);
	}
	Bool32 ret=CED_FormattedWrite(lpEdFileName,hEdPage);
	if (logStream)
	{
		fprintf(logStream,"WriteFormattedEd returned %i\n",ret);
		fflush(logStream);
	}
	return ret;
}
////////////////////////////////////////////////////////////////////////////////
CED_FUNC(char*) CED_GetPageImageName(CED_page hEdPage)
{
return (hEdPage)->imageName.data();
}

CED_FUNC(EDSIZE) CED_GetPageImageSize(CED_page hEdPage)
{
return (hEdPage)->sizeOfImage;
}

CED_FUNC(EDSIZE) CED_GetPageDpi(CED_page hEdPage)
{
return (hEdPage)->dpi;
}

CED_FUNC(uint32_t) CED_GetPageTurn(CED_page hEdPage)
{
return (hEdPage)->turn;
}

CED_FUNC(EDSIZE) CED_GetPageSize(CED_page hEdPage)
{
return (hEdPage)->pageSizeInTwips;
}

CED_FUNC(uint32_t) CED_GetPageNumber(CED_page hEdPage)
{
return (hEdPage)->pageNumber;
}

CED_FUNC(EDRECT) CED_GetPageBorders(CED_page hEdPage)
{
return (hEdPage)->pageBordersInTwips;
}
CED_FUNC(char) CED_GetPageUnrecogChar(CED_page hEdPage)
{
return (hEdPage)->unrecogChar;
}
CED_FUNC(char) CED_GetPageRecogLang(CED_page hEdPage)
{
return (hEdPage)->recogLang;
}
CED_FUNC(Bool32) CED_SetPageRecogLang(CED_page hEdPage, char _recogLang)
{
	(hEdPage)->recogLang=_recogLang;
	return TRUE;
}

CED_FUNC(Bool32) CED_GetPageResize(CED_page hEdPage)
{
return (hEdPage)->resizeToFit;
}

CED_FUNC(uint32_t) CED_GetNumberOfParagraphs(CED_page hEdPage)
{
return (hEdPage)->GetNumberOfParagraphs();
}

CED_FUNC(CED_para) CED_GetParagraph(CED_page hEdPage,int _num)
{
return (hEdPage)->GetParagraph(_num);
}

//get font
CED_FUNC(Bool32) CED_GetFont(CED_page hEdPage,int number, uchar* fontNumber, uchar* fontPitchAndFamily, uchar* fontCharset,
				char** fontName)
{
	return (hEdPage)->GetFont(number,fontNumber,fontPitchAndFamily,fontCharset,fontName);
}
CED_FUNC(uint32_t) CED_GetNumOfFonts(CED_page hEdPage)
{
	return (hEdPage)->FontCount();
}

CED_FUNC(Bool32) CED_GetPicture(CED_page hEdPage,int number, int* pictNumber, EDSIZE* pictSize, EDSIZE* pictGoal, int* pictAlign , int* type, void ** data, int* len)
{
	CEDPage * pg=hEdPage;
	if(number<0 || number>=pg->PictCount())	// was checked against the capacity
		return FALSE;
	pictEntry* tmp=&(pg->picsTable[number]);
	if (pictNumber)
		*pictNumber=tmp->pictNumber;
	if (pictSize)
		*pictSize=tmp->pictSize;
	if(pictGoal)
		*pictGoal=tmp->pictGoal;
	if(pictAlign)
		*pictAlign=tmp->pictAlign;
	if(type)
		*type=tmp->type;
	if(data)
		*data=tmp->data.data();
	if(len)
		*len=tmp->len();
	return TRUE;
}
CED_FUNC(uint32_t) CED_GetNumOfPics(CED_page hEdPage)
{
	return (hEdPage)->PictCount();
}
////////////////////////////////////////////////////////////////////////////////////////
CED_FUNC(uint32_t) CED_GetCountSection(CED_page hEdPage)
{
	return (hEdPage)->GetNumberOfSections();
}

CED_FUNC(CED_section) CED_GetSection(CED_page hEdPage, uint32_t number)
{
	return (hEdPage)->GetSection(number);
}

CED_FUNC(EDRECT) CED_GetSectionBorder(CED_section hEdSection)
{
	return (hEdSection)->borders;
}

CED_FUNC(Bool32) CED_GetSectionParams(CED_section hEdSection,EDRECT* border,
									  int* colInterval, char* sectionBreak,
									  int* width, int* height,
									  char* orientation, int* headerY,
									  int* footerY)
{
	if (!hEdSection)
		return FALSE;
	CEDSection *sect=hEdSection;
	if (border)
		memcpy(border,&(sect->borders),sizeof(EDRECT));
	if(colInterval)
		(*colInterval)=sect->colInterval;
	if(sectionBreak)
		(*sectionBreak)=sect->sectionBreak;
	if(width)
		(*width)=sect->width;
	if(height)
		(*height)=sect->height;
	if(orientation)
		(*orientation)=sect->orientation;
	if(headerY)
		(*headerY)=sect->headerY;
	if(footerY)
		(*footerY)=sect->footerY;
	return TRUE;
}

CED_FUNC(Bool32) CED_GetSectLineBetCol( CED_section hEdSection)
{
	return (hEdSection)->lineBetCol;
}

///////////////////////////////////////////////////////////////////////////////////////
CED_FUNC(uint32_t) CED_GetCountColumn(CED_section hEdSection)
{
	return (hEdSection)->numberOfColumns;
}

CED_FUNC(uint32_t) CED_GetNumSnakeCols(CED_section hEdSection)
{
	return (hEdSection)->numSnakeCols;
}

CED_FUNC(CED_para) CED_GetColumn(CED_section hEdSection,int number)
{
	return ((hEdSection)->GetColumn(number));
}

CED_FUNC(int32_t) CED_GetSnakeColumnWidth(CED_section hEdSection,int number)
{
	return (hEdSection)->colInfo[number].width;
}

CED_FUNC(int32_t) CED_GetSnakeColumnSpacing(CED_section hEdSection,int number)
{
	return (hEdSection)->colInfo[number].space;
}
///////////////////////////////////////////////////////////

/*uint32_t CED_GetCountFrame(Handle hEdSection)
{
	return (hEdSection)->numberOfFrames;
}

Handle CED_GetFrame(Handle hEdSection,int number)
{
	return ((hEdSection)->GetFrame(number));
}
*/
CED_FUNC(edBox) CED_GetFrameRect(CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->rec;
}

CED_FUNC(int32_t) CED_GetFramePosition(CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->position;
}

CED_FUNC(int32_t) CED_GetFrameBorderSpace(CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->borderSpace;
}

CED_FUNC(int32_t) CED_GetFrameDxfrtextx (CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->dxfrtextx;
}

CED_FUNC(int32_t) CED_GetFrameDxfrtexty (CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->dxfrtexty;
}

CED_FUNC(int32_t) CED_GetFrameFlag (CED_para hEdFrame)
{
	return ((hEdFrame)->Descr<EDFRAMEDESCR>())->flag;
}

///////////////////////////////////////////////////////////////
CED_FUNC(CED_para) CED_GetFirstObject(CED_para hObject)
{
	return (hObject)->GetFirstObject();
}

CED_FUNC(CED_para) CED_GetNextObject(CED_para hObject)
{
	return (hObject)->GetNextObject();
}

CED_FUNC(Bool32) CED_IsTable(CED_para hObject)
{
	return (hObject)->type==TAB_BEGIN?TRUE:FALSE;
}

/*CED_FUNC(Bool32) CED_IsPicture(CED_para hObject)
{
	return FALSE;
}*/
CED_FUNC(Bool32) CED_IsFrame(CED_para hObject)
{
	return (hObject)->type==FRAME_BEGIN?TRUE:FALSE;
}

CED_FUNC(Bool32) CED_IsParagraph(CED_para hObject)
{
	return (hObject)->type&FICTIVE?FALSE:TRUE;
}

CED_FUNC(Bool32) CED_IsFictive(CED_para hEdParagraph)
{
	return (hEdParagraph)->type&FICTIVE?TRUE:FALSE;
}

CED_FUNC(uint32_t) CED_GetCountRow(CED_para hEdTable)
{
	return ((hEdTable)->Descr<EDTABDESCR>())->numOfRows;
}

CED_FUNC(CED_para) CED_GetTableRow(CED_para hEdTable, int num)
{
	return (hEdTable)->GetRow(num);
}
CED_FUNC(Bool32) CED_GetTableRowParams(CED_para hEdRow,
	int* left, int* rowHeight,
	int* leftBrdrType, int* leftBrdrWidth,
	int* rightBrdrType, int* rightBrdrWidth,
	int* topBrdrType, int* topBrdrWidth,
	int* bottomBrdrType, int* bottomBrdrWidth,
	int* gaph, int* position, Bool32* header)
{
	EDROWDESCR* td=((hEdRow)->Descr<EDROWDESCR>());
	if (!td)
		return FALSE;
	if (left)
		*left=            td->left			;
	if(rowHeight)
		*rowHeight=       td->rowHeight		;
	if(leftBrdrType)
		*leftBrdrType=    td->leftBrdrType	;
	if(leftBrdrWidth)
		*leftBrdrWidth=   td->leftBrdrWidth	;
	if(rightBrdrType)
		*rightBrdrType=   td->rightBrdrType	;
	if(rightBrdrWidth)
		*rightBrdrWidth=  td->rightBrdrWidth	;
	if(topBrdrType)
		*topBrdrType=     td->topBrdrType		;
	if(topBrdrWidth)
		*topBrdrWidth=    td->topBrdrWidth	;
	if(bottomBrdrType)
		*bottomBrdrType=  td->bottomBrdrType	;
	if(bottomBrdrWidth)
		*bottomBrdrWidth= td->bottomBrdrWidth	;
	if(gaph)
		*gaph=            td->gaph			;
	if(position)
		*position=        td->position		;
	if(header)
		*header=          td->header			;
	return TRUE;
}

CED_FUNC(uint32_t) CED_GetCountCell(CED_para hEdRow)
{
	return ((hEdRow)->Descr<EDROWDESCR>())->numOfCells;
}
CED_FUNC(CED_para) CED_GetCell(CED_para hEdRow, int number)
{
	return (hEdRow)->GetCell(number);
}

CED_FUNC(Bool32) CED_GetCellParams(CED_para hEdCell, int* cellX, int* merging, int* vertTextAlign, int* leftBrdrType, int* leftBrdrWidth, int* rightBrdrType, int* rightBrdrWidth, int* topBrdrType, int* topBrdrWidth, int* bottomBrdrType, int* bottomBrdrWidth, EDBOX* layout, int* shading, int* color)
{
	EDCELLDESCR* cd=((hEdCell)->Descr<EDCELLDESCR>());
	if (!cd)
		return FALSE;

	if(cellX)
		(*cellX)=cd->cellX;
	if(merging)
		(*merging)=cd->merging;
	if(vertTextAlign)
		(*vertTextAlign)=cd->vertTextAlign;
	if(leftBrdrType)
		(*leftBrdrType)=cd->leftBrdrType;
	if(leftBrdrWidth)
		(*leftBrdrWidth)=cd->leftBrdrWidth;
	if(rightBrdrType)
		(*rightBrdrType)=cd->rightBrdrType;
	if(rightBrdrWidth)
		(*rightBrdrWidth)=cd->rightBrdrWidth;
	if(topBrdrType)
		(*topBrdrType)=cd->topBrdrType;
	if(topBrdrWidth)
		(*topBrdrWidth)=cd->topBrdrWidth;
	if(bottomBrdrType)
		(*bottomBrdrType)=cd->bottomBrdrType;
	if(bottomBrdrWidth)
		(*bottomBrdrWidth)=cd->bottomBrdrWidth;
	if(layout)
		memcpy(layout,&(cd->layout),sizeof(EDBOX));
	if(shading)
		(*shading)=cd->shading;
	if(color)
		(*color)=cd->color;
	return TRUE;
}

CED_FUNC(int32_t) CED_GetCellFlag (CED_para hEdCell)
{
	return ((hEdCell)->Descr<EDCELLDESCR>())->flag;
}

CED_FUNC(uint32_t *) CED_GetTableOfCells(CED_para hEdTable)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table;
}


CED_FUNC(int32_t *)CED_GetLinesX(CED_para hEdTable)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (int32_t*)((hEdTable)->Descr<EDTABDESCR>())->linesX;
}

CED_FUNC(int32_t *)CED_GetRowsHeights(CED_para hEdTable)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (int32_t*)((hEdTable)->Descr<EDTABDESCR>())->linesY;
}

CED_FUNC(edSize) CED_GetSize(CED_para hEdTable)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (edSize)((hEdTable)->Descr<EDTABDESCR>())->size;
}
CED_FUNC(CED_para) CED_GetLogicalCell(CED_para hEdTable, int number)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (hEdTable)->GetLogicalCell(number);
}
CED_FUNC(int) CED_GetCountLogicalCell(CED_para hEdTable)
{
	if ((uint32_t*)((hEdTable)->Descr<EDTABDESCR>())->table==0)
		(hEdTable)->CreateTableOfCells();
	return (hEdTable)->GetCountLogicalCell();
}
/////////////////////////////////////////////////////////////////
CED_FUNC(uint32_t) CED_GetCountLine(CED_para hEdParagraph)
{
	return (hEdParagraph)->GetCountLine();
}

CED_FUNC(CED_line) CED_GetLine(CED_para hEdParagraph,int number)
{
	return (hEdParagraph)->GetLine(number);
}

CED_FUNC(EDRECT) CED_GetIndent(CED_para hEdParagraph)
{
	return (hEdParagraph)->indent;
}

CED_FUNC(uint32_t) CED_GetAlignment(CED_para hEdParagraph)
{
	return (hEdParagraph)->alignment;
}

CED_FUNC(edBox) CED_GetLayout(CED_para hEdParagraph)
{
	return (hEdParagraph)->layout;
}

CED_FUNC(uint32_t) CED_GetUserNumber(CED_para hEdParagraph)
{
	return (hEdParagraph)->userNumber;
}

CED_FUNC(EDSIZE) CED_GetInterval(CED_para hEdParagraph)
{
	return (hEdParagraph)->interval;
}

CED_FUNC(Bool32) CED_GetParaParams(CED_para hEdParagraph,int*  color, int*  shading,
						   int* spaceBetweenLines, char* spcBtwLnsMult,
						   char*  keep)
{
	if (color)
		*color=(hEdParagraph)->color;
	if (shading)
		*shading=(hEdParagraph)->shading;
	if (spaceBetweenLines)
		*spaceBetweenLines=(hEdParagraph)->spaceBetweenLines;
	if (spcBtwLnsMult)
		*spcBtwLnsMult=(hEdParagraph)->spcBtwLnsMult;
	if (keep)
		*keep=(hEdParagraph)->keep;
	return TRUE;
}
//obtain boundary of paragraph
CED_FUNC(Bool32) CED_GetParaBorders(CED_para hEdParagraph,
					  int* leftBrdrType, int* leftBrdrWidth,
					  int* rightBrdrType, int* rightBrdrWidth,
					  int* topBrdrType, int* topBrdrWidth,
					  int* bottomBrdrType, int* bottomBrdrWidth,int* brdrBtw)
{
	if (leftBrdrType)
		*leftBrdrType=(hEdParagraph)->leftBrdrType;
	if (leftBrdrWidth)
		*leftBrdrWidth=(hEdParagraph)->leftBrdrWidth;
	if (rightBrdrType)
		*rightBrdrType=(hEdParagraph)->rightBrdrType;
	if (rightBrdrWidth)
		*rightBrdrWidth=(hEdParagraph)->rightBrdrWidth;
	if (topBrdrType)
		*topBrdrType=(hEdParagraph)->topBrdrType;
	if (topBrdrWidth)
		*topBrdrWidth=(hEdParagraph)->topBrdrWidth;
	if (bottomBrdrType)
		*bottomBrdrType=(hEdParagraph)->bottomBrdrType;
	if (bottomBrdrWidth)
		*bottomBrdrWidth=(hEdParagraph)->bottomBrdrWidth;
	if (brdrBtw)
		*brdrBtw=(hEdParagraph)->brdrBtw;
	return TRUE;
}
////////////////////////////////////////////////////////////////////////////////////
CED_FUNC(Bool32) CED_GetLineHardBreak (CED_line hEdLine)
{
	return (hEdLine)->hardBreak;
}

CED_FUNC(int32_t) CED_GetLineDefChrFontHeight(CED_line hEdLine)
{
	return (hEdLine)->defChrFontHeight;
}
CED_FUNC(uint32_t) CED_GetCountChar(CED_line hEdLine)
{
	return (hEdLine)->GetCountChar();
}

CED_FUNC(CED_char) CED_GetChar(CED_line hEdLine,int number)
{
	return (hEdLine)->GetChar(number);
}

CED_FUNC(Bool32) CED_IsPicture(CED_char hEdChar)
{
	int n=(hEdChar)->fontNum;
	return (n>=ED_PICT_BASE)&&(n!=0xffffffff)&&(n!=0xfffffffe);
}


CED_FUNC(LETTER*) CED_GetAlternatives(CED_char hEdChar)
{
	return (hEdChar)->alternatives.data();
}

CED_FUNC(int32_t) CED_GetCharFontHeight(CED_char hEdChar)
{
	return (hEdChar)->fontHeight;
}

CED_FUNC(int32_t) CED_GetCharFontAttribs(CED_char hEdChar)
{
	return (hEdChar)->fontAttribs;
}

CED_FUNC(int32_t) CED_GetCharFontNum(CED_char hEdChar)
{
	return (hEdChar)->fontNum;
}

CED_FUNC(EDRECT) CED_GetCharLayout(CED_char hEdChar)
{
	return (hEdChar)->layout;
}
CED_FUNC(int32_t) CED_GetCharForegroundColor(CED_char hEdChar)
{
	return (hEdChar)->foregroundColor;
}

CED_FUNC(int32_t) CED_GetCharBackgroundColor(CED_char hEdChar)
{
	return (hEdChar)->backgroundColor;
}
CED_FUNC(int32_t) CED_GetCharFontLang(CED_char hEdChar)
{
	return (hEdChar)->fontLang;
}
CED_FUNC(Bool32) CED_WriteFormattedRtf(const char * fileName, CED_page hEdPage)
{
	if (logStream)
	{
		fprintf(logStream,"WriteFormattedRtf params: %s,%x\n", fileName, pointer_to_num(hEdPage));
		fflush(logStream);
	}
	Bool32 ret=(hEdPage)->FormattedWriteRtf(fileName,FALSE);
	if (logStream)
	{
		fprintf(logStream,"WriteFormattedRtf returned %i\n",ret);
		fflush(logStream);
	}
	return ret;
}

CED_FUNC(Bool32) CED_MergeFormattedRtf(const char * fileName, CED_page hEdPage)
{
	return (hEdPage)->FormattedWriteRtf(fileName,TRUE);
}

CED_FUNC(void) CED_SetLogFileName(const char * name)
{
	strcpy(logName,name);
}
