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

#ifndef __CED_H
#define __CED_H

#include <vector>
#ifndef __GLOBUS_H
#include "globus.h"
#endif
#include "lang_def.h"

/*
#ifndef __RECDEFS_H
   #include "recdefs.h"
#endif
*/
#ifdef __CED__
  #define CED_FUNC  FUN_EXPO
#else
  #define CED_FUNC  FUN_IMPO
#endif

#define FUN_IMPO_VOID  FUN_IMPO__  __FUN_IMPO
#define FUN_EXPO_VOID  FUN_EXPO__  __FUN_EXPO



#pragma pack (push,8)

#define CED_MAXNAME 260

#ifndef Handle
	typedef void * Handle;
#endif

#include "edfile.h"

typedef struct edBox
{
	int x,w,y,h;
}EDBOX;

typedef struct edPoint
{
	int x,y;
} EDPOINT;

typedef struct edSize
{
	int32_t cx,cy;
} EDSIZE;

typedef struct edRect
{
	int32_t left,top,right,bottom;
} EDRECT;

typedef struct edCol
{
	int32_t width,space;
} EDCOL;


#ifndef _WINGDI_

#define DEFAULT_PITCH           0
#define FIXED_PITCH             1
#define VARIABLE_PITCH          2
#define MONO_FONT               8

/* Font Families */
#define FF_DONTCARE         (0<<4)  /* Don't care or don't know. */
#define FF_ROMAN            (1<<4)  /* Variable stroke width, serifed. */
                                    /* Times Roman, Century Schoolbook, etc. */
#define FF_SWISS            (2<<4)  /* Variable stroke width, sans-serifed. */
                                    /* Helvetica, Swiss, etc. */
#define FF_MODERN           (3<<4)  /* Constant stroke width, serifed or sans-serifed. */
                                    /* Pica, Elite, Courier, etc. */
#define FF_SCRIPT           (4<<4)  /* Cursive, etc. */
#define FF_DECORATIVE       (5<<4)  /* Old English, etc. */

#define ANSI_CHARSET            0
#define DEFAULT_CHARSET         1
#define SYMBOL_CHARSET          2
#define SHIFTJIS_CHARSET        128
#define HANGEUL_CHARSET         129
#define HANGUL_CHARSET          129
#define GB2312_CHARSET          134
#define CHINESEBIG5_CHARSET     136
#define OEM_CHARSET             255
#define JOHAB_CHARSET           130
#define HEBREW_CHARSET          177
#define ARABIC_CHARSET          178
#define GREEK_CHARSET           161
#define TURKISH_CHARSET         162
#define VIETNAMESE_CHARSET      163
#define THAI_CHARSET            222
#define EASTEUROPE_CHARSET      238
#define RUSSIAN_CHARSET         204

#define MAC_CHARSET             77
#define BALTIC_CHARSET          186

#endif

//Для CreateFrame
#define HPOS_PAGE		(0<<4)
#define HPOS_MRG		(1<<4)
#define HPOS_COL		(2<<4)

#define VPOS_PAGE		0
#define VPOS_MRG		1
#define VPOS_PARA		2

//База для шрифта/признака картинки
#define ED_PICT_BASE	0x10000

//Для разрыва раздела
#define ED_SECT_NEW_PAGE       1
#define ED_SECT_CONTINUE       0
/* orientation selections */
#define ED_ORIENT_PORTRAIT   0
#define ED_ORIENT_LANDSCAPE  1

//Положение фрейма
#define	ED_POSXR	(0x7fffffff-1)

//Стили символов
#define ED_ULINED		1
#define ED_HIDDEN		2
#define ED_BOLD			4
#define ED_ITALIC		16
#define ED_PROTECT		32
#define	ED_ULINE		64
#define ED_STRIKE		128
#define ED_SUPSCR		256
#define	ED_SUBSCR		512
#define ED_FNOTE		1024

//для абзацев
#define ED_PARA_KEEP	1
#define ED_PARA_KEEP_NEXT	3

//- Positions the paragraph to the right within the reference frame.
#define	ED_POSXC 	(0x7fffffff-2)
//- Centers the frame horizontally within the reference frame.
//Слияние ячеек
#define	ED_CELL_MRGF	1
// - ячейка первая в объединяемой группе
#define	ED_CELL_MRG		2
//- ячейка очередная в объедияемой группе, т.е.

#define ED_DROPCAP		1
// - Фрейм является буквицей

#define ED_TDIR_UP		2
#define ED_TDIR_DOWN	4
// - направление текста в ячейке таблицы или фрейме

//Типы границ ячейки, абзаца и др.
#define ED_BRDR_NONE	0
#define ED_BRDR_SINGLE	1
#define ED_BRDR_SHADOWED 2
#define ED_BRDR_DOTTED	3
#define ED_BRDR_DASHED	4
#define ED_BRDR_DOUBLE	5

//#include "ced_struct.h" //Структуры, обрабатываемые CED_FormattedLoad

CED_FUNC(Bool32) CED_Init(uint16_t wHeightCode,Handle hStorage);
CED_FUNC(Bool32) CED_Done();
CED_FUNC(uint32_t) CED_GetReturnCode();
CED_FUNC(char *) CED_GetReturnString(uint32_t dwError);
CED_FUNC(Bool32) CED_SetImportData(uint32_t dwType, void * pData);
char * GetModulesString(uint32_t dwError);
/////////////////////////////////////////////////////////////

//Импорт
enum CED_IMPORT_ENTRIES
{
	CED_FNCED_BitmapRef = 1,
	CED_FNCED_TextRef,
	CED_FNCED_FontKegl,
	CED_FNCED_Kegl,
	CED_FNCED_Shift,
	CED_FNCED_RetrieveLevel,
	CED_FNCED_Underline,
	CED_FNCED_DensPrint,
	CED_FNCED_Tabul,
	CED_FNCED_TablTabul,
	CED_FNCED_SheetDiskDescr,
	CED_FNCED_FragmDiskDescr,
	CED_FNCED_FragmDisk,
	CED_FNCED_StepBack,
	CED_FNCED_LineBeg,
	CED_FNCED_Position,
	CED_FNCED_EdTagLanguage,
	CED_FNCED_TableConformSizes,
	CED_FNCED_GroupWords,
	CED_FNCED_GroupSymbols,
	CED_FNCED_Border,
	CED_FNCED_TableHeader,
	CED_FNCED_ListOfFragments,
	CED_FNCED_Extention,
	CED_FNCED_Aksant,
	CED_FNCED_Letter,
	CED_FNCED_ExtentionNew
};

typedef void (*FNRDProc)(uchar* ptr, uint32_t lth);

//Для CreatePicture
#define ED_ALIGN_BOT            0        // align picture bottom to base line
#define ED_ALIGN_MIDDLE         1        // center picture vertically to baseline
#define ED_ALIGN_TOP            2        // align picture top to base line

#define DEC_FUN(a,b,c) typedef a (*FN##b)c

DEC_FUN(void, CED_BitmapRef,(const struct bit_map_ref* pt));
DEC_FUN(void, CED_TextRef,(const struct text_ref* pt));
DEC_FUN(void, CED_FontKegl,(const struct font_kegl *pt));
DEC_FUN(void, CED_Kegl,(const struct kegl* pt));
DEC_FUN(void, CED_Shift,(const struct shift* pt));
DEC_FUN(void, CED_RetrieveLevel,(const struct retrieve_level* pt));
DEC_FUN(void, CED_Underline,(const struct underline* pt));
DEC_FUN(void, CED_DensPrint,(const struct dens_print* pt));
DEC_FUN(void, CED_Tabul,(const struct tabul* pt));
DEC_FUN(void, CED_TablTabul,(const struct tabl_tabul* pt));
DEC_FUN(void, CED_SheetDiskDescr,(const struct sheet_disk_descr* pt));
DEC_FUN(void, CED_FragmDiskDescr,(const struct fragm_disk_descr* pt));
DEC_FUN(void, CED_FragmDisk,(const struct fragm_disk* pt));
DEC_FUN(void, CED_StepBack,(const struct step_back* pt));
DEC_FUN(void, CED_LineBeg,(const struct line_beg* pt));
DEC_FUN(void, CED_Position,(const struct position* pt));
DEC_FUN(void, CED_EdTagLanguage,(const struct EdTagLanguage* pt));
DEC_FUN(void, CED_TableConformSizes,(const struct table_conform_sizes* pt));
DEC_FUN(void, CED_GroupWords,(const struct group_words* pt));
DEC_FUN(void, CED_GroupSymbols,(const struct group_symbols* pt));
DEC_FUN(void, CED_Border,(const struct border* pt));
DEC_FUN(void, CED_TableHeader,(const struct table_header* pt));
DEC_FUN(void, CED_ListOfFragments,(const struct list_of_fragments* pt));
DEC_FUN(void, CED_Extention,(const struct edExtention* pt,const void* ptExt));
DEC_FUN(void, CED_ExtentionNew,(const struct edExtentionNew* pt,const void* ptExt));
DEC_FUN(void, CED_Aksant,(const struct aksant* pt));
DEC_FUN(void, CED_Letter,(const struct letter* pt,const uint32_t alternatives));

#undef DEC_FUN

//Экспорт

typedef enum
{
		CED_FNCED_ReadED = 1,
		CED_FNCED_SetRawDataProc,
		CED_FNCED_FormattedLoad,
		CED_FNCED_FormattedWrite,
		CED_FNCED_DeleteTree,
		CED_FNCED_CreatePage,
		CED_FNCED_CreateSection,
		CED_FNCED_CreateFont,
		CED_FNCED_CreateColumn,
		CED_FNCED_CreateParagraph,
		CED_FNCED_CreateLine,
		CED_FNCED_CreateChar,
		CED_FNCED_CreateFrame,
		CED_FNCED_CreateTable,
		CED_FNCED_CreateCell,
		CED_FNCED_DeletePage,
		CED_FNCED_ReadFormattedEd,
		CED_FNCED_WriteFormattedEd,
		CED_FNCED_GetPageImageName,
		CED_FNCED_GetPageImageSize,
		CED_FNCED_GetPageDpi,
		CED_FNCED_GetPageTurn,
		CED_FNCED_GetPageSize,
		CED_FNCED_GetPageUnrecogChar,
		CED_FNCED_GetCountSection,
		CED_FNCED_GetNumberOfParagraphs,
		CED_FNCED_GetFont,
		CED_FNCED_GetNumOfFonts,
		CED_FNCED_GetParagraph,
		CED_FNCED_GetSection,
		CED_FNCED_GetSectionBorder,
		CED_FNCED_GetCountColumn,
		CED_FNCED_GetColumn,
		CED_FNCED_GetSnakeColumnWidth,
		CED_FNCED_GetSnakeColumnSpacing,
//		CED_FNCED_GetCountFrame,
//		CED_FNCED_GetFrame,
//		CED_FNCED_GetFramePoint,
		CED_FNCED_GetFrameRect,
		CED_FNCED_GetFirstObject,
		CED_FNCED_GetNextObject,
		CED_FNCED_IsTable,
		CED_FNCED_IsFrame,
		CED_FNCED_IsPicture,
		CED_FNCED_IsParagraph,
		CED_FNCED_IsFictive,
		CED_FNCED_GetCountCell,
		CED_FNCED_GetCell,
		CED_FNCED_GetLinesX,
		CED_FNCED_GetRowsHeights,
		CED_FNCED_GetTableOfCells,
		CED_FNCED_GetSize,
		CED_FNCED_GetIndent,
		CED_FNCED_GetAlignment,
		CED_FNCED_GetLayout,
		CED_FNCED_GetUserNumber,
		CED_FNCED_GetInterval,
		CED_FNCED_GetCountLine,
		CED_FNCED_GetLine,
		CED_FNCED_GetCountChar,
		CED_FNCED_GetChar,
		CED_FNCED_GetAlternatives,
		CED_FNCED_GetCharFontHeight,
		CED_FNCED_GetCharFontAttribs,
		CED_FNCED_GetCharFontLang,
		CED_FNCED_IsEdFile,
		CED_FNCED_GetCharLayout,
		CED_FNCED_CreatePicture,
		CED_FNCED_CreateTableRow,
		CED_FNCED_GetPageNumber,
		CED_FNCED_GetPageBorders,
		CED_FNCED_GetPageResize,
		CED_FNCED_GetPicture,
		CED_FNCED_GetNumOfPics,
		CED_FNCED_GetNumSnakeCols,
		CED_FNCED_GetCountRow,
		CED_FNCED_GetTableRow,
		CED_FNCED_GetTableRowParams,
		CED_FNCED_GetCellParams,
		CED_FNCED_GetFramePosition,
		CED_FNCED_GetFrameBorderSpace,
		CED_FNCED_GetFrameDxfrtextx,
		CED_FNCED_GetFrameDxfrtexty,
		CED_FNCED_GetLineHardBreak,
		CED_FNCED_GetCharBackgroundColor,
		CED_FNCED_GetCharForegroundColor,
		CED_FNCED_GetCharFontNum,
		CED_FNCED_GetLogicalCell,
		CED_FNCED_GetCountLogicalCell,
		CED_FNCED_GetLineDefChrFontHeight,
		CED_FNCED_WriteFormattedRtf,
		CED_FNCED_SetLogFileName,
		CED_FNCED_MergeFormattedRtf,
		CED_FNCED_SetLineParams,
		CED_FNCED_SetSectLineBetCol,
		CED_FNCED_GetSectLineBetCol,
		CED_FNCED_SetParaBorders,
		CED_FNCED_GetParaBorders,
		CED_FNCED_SetFrameFlag,
		CED_FNCED_GetFrameFlag,
		CED_FNCED_GetParaParams,
		CED_FNCED_SetCellFlag,
		CED_FNCED_GetCellFlag,
		CED_FNCED_SetPageRecogLang,
		CED_FNCED_GetPageRecogLang
} CED_EXPORT_ENTRIES;
#ifdef _DEBUG
#define		CED_FNCED_ShowTree 0xffff
#endif


#define DEC_FUN(a,b,c) typedef a (*FN##b)c; CED_FUNC(a) b c
//#define DEC_FUN(a,b,c) typedef a (*FN##b)c;a b c

DEC_FUN(uint32_t, CED_IsEdFile, (char * file,Bool32 readFromFile, uint32_t bufLen));

DEC_FUN(uint32_t, CED_ReadED,(char * file,Bool32 readFromFile, uint32_t bufLen));

DEC_FUN(CED_page, CED_CreatePage,(char * _imageName,EDSIZE _sizeOfImage,EDSIZE _dpi,int _turn,int _pageNumber,EDSIZE _sizeInTwips, EDRECT _pageBordersInTwips, char _unrecogChar, Bool32 _resizeToFit));
DEC_FUN(Bool32, CED_SetPageRecogLang,(CED_page hEdPage, char _recogLang));
DEC_FUN(char, CED_GetPageRecogLang,(CED_page hEdPage));
DEC_FUN(Bool32, CED_CreateFont,(CED_page hEdPage, uchar fontNumber, uchar fontPitchAndFamily, uchar fontCharset,const char* fontName));
DEC_FUN(Bool32, CED_CreatePicture,(CED_page hEdPage, int pictNumber, EDSIZE pictSize, EDSIZE pictGoal, int pictAlign, int type, void * data, int len));
DEC_FUN(CED_section, CED_CreateSection,(CED_page hEdPage,EDRECT border, int colInterval, int numOfCols, EDCOL* colInfo, char sectionBreak, int width, int height, char orientation, int headerY, int footerY));
DEC_FUN(Bool32, CED_SetSectLineBetCol,( CED_section hEdSection, Bool32 lineBetCol));
DEC_FUN(CED_para, CED_CreateColumn,( CED_section hEdSection));
DEC_FUN(CED_para, CED_CreateParagraph,(CED_section hEdSection, CED_para hObject, int align, EDRECT indent, int UserNum, int FlagBorder, EDSIZE interval, EDBOX layout, int  color, int  shading, int spaceBetweenLines, char spcBtwLnsMult, char  keep));
DEC_FUN(Bool32, CED_SetParaBorders,(CED_para hEdParagraph, int leftBrdrType, int leftBrdrWidth, int rightBrdrType, int rightBrdrWidth, int topBrdrType, int topBrdrWidth, int bottomBrdrType, int bottomBrdrWidth,int brdrBtw));
DEC_FUN(CED_line, CED_CreateLine,(CED_para hEdParagraph,Bool32 hardBreak,int defChrFontHeight));
DEC_FUN(Bool32, CED_SetLineParams,(CED_line hEdLine, Bool32 hardBreak, int defChrFontHeight));
DEC_FUN(CED_char, CED_CreateChar,(CED_line hEdLine, EDRECT layout, LETTER* alternatives, int fontHeight, int fontNum, int fontAttribs, int fontLang, int foregroundColor, int backgroundColor));
DEC_FUN(CED_para, CED_CreateFrame,(CED_section hEdSection, CED_para hEdColumn, EDBOX rect, char position, int borderSpace, int dxfrtextx, int dxfrtexty));
DEC_FUN(Bool32, CED_SetFrameFlag,(CED_para hEdFrame, int flag));
DEC_FUN(CED_para, CED_CreateTable,(CED_section hEdSection, CED_para hObject));
DEC_FUN(CED_para, CED_CreateTableRow,(CED_section hEdSection, CED_para hEdTable, int left, int rowHeight, int leftBrdrType, int leftBrdrWidth, int rightBrdrType, int rightBrdrWidth, int topBrdrType, int topBrdrWidth, int bottomBrdrType, int bottomBrdrWidth, int gaph, int position, Bool32 header));
DEC_FUN(CED_para, CED_CreateCell,(CED_section hEdSection,CED_para hEdRow, int cellX, int merging, int vertTextAlign, int leftBrdrType, int leftBrdrWidth, int rightBrdrType, int rightBrdrWidth, int topBrdrType, int topBrdrWidth, int bottomBrdrType, int bottomBrdrWidth, EDBOX layout, int shading, int color));
DEC_FUN(Bool32, CED_SetCellFlag,(CED_para hEdCell, int flag));
DEC_FUN(void, CED_DeletePage,(CED_page hEdPage));
DEC_FUN(CED_page, CED_ReadFormattedEd,(char * lpEdFile,Bool32 readFromFile, uint32_t bufLen));
DEC_FUN(Bool32, CED_WriteFormattedEd,(char * lpEdFileName, CED_page hEdPage));
DEC_FUN(char*, CED_GetPageImageName,(CED_page hEdPage));
DEC_FUN(EDSIZE, CED_GetPageImageSize,(CED_page hEdPage));
DEC_FUN(EDSIZE,CED_GetPageDpi,(CED_page hEdPage));
DEC_FUN(uint32_t, CED_GetPageTurn,(CED_page hEdPage));
DEC_FUN(EDSIZE,CED_GetPageSize,(CED_page hEdPage));
DEC_FUN(EDRECT, CED_GetPageBorders,(CED_page hEdPage));
DEC_FUN(uint32_t, CED_GetPageNumber,(CED_page hEdPage));
DEC_FUN(char,CED_GetPageUnrecogChar,(CED_page hEdPage));
DEC_FUN(Bool32, CED_GetPageResize,(CED_page hEdPage));
DEC_FUN(uint32_t,CED_GetNumberOfParagraphs,(CED_page hEdPage));
DEC_FUN(uint32_t, CED_GetNumOfFonts,(CED_page hEdPage));
DEC_FUN(Bool32, CED_GetPicture,(CED_page hEdPage,int number, int* pictNumber, EDSIZE* pictSize, EDSIZE* pictGoal, int* pictAlign , int* type, void ** data, int* len));
DEC_FUN(uint32_t, CED_GetNumOfPics,(CED_page hEdPage));
DEC_FUN(CED_para, CED_GetParagraph,(CED_page hEdPage,int _num));
DEC_FUN(Bool32, CED_GetFont,(CED_page hEdPage,int number, uchar* fontNumber, uchar* fontPitchAndFamily, uchar* fontCharset,char** fontName));
DEC_FUN(uint32_t,CED_GetCountSection,(CED_page hEdPage));
DEC_FUN(CED_section, CED_GetSection,(CED_page hEdPage, uint32_t number));
DEC_FUN(Bool32, CED_GetSectLineBetCol,(CED_section hEdSection));
DEC_FUN(EDRECT, CED_GetSectionBorder,(CED_section hEdSection));
DEC_FUN(uint32_t, CED_GetCountColumn,(CED_section hEdSection));
DEC_FUN(uint32_t, CED_GetNumSnakeCols,(CED_section hEdSection));
DEC_FUN(CED_para, CED_GetColumn,(CED_section hEdSection,int number));
DEC_FUN(int32_t, CED_GetSnakeColumnWidth,(CED_section hEdSection,int number));
DEC_FUN(int32_t, CED_GetSnakeColumnSpacing,(CED_section hEdSection,int number));
DEC_FUN(Bool32, CED_GetSectionParams,(CED_section hEdSection,EDRECT* border, int* colInterval, char* sectionBreak, int* width, int* height, char* orientation, int* headerY, int* footerY));
//DEC_FUN(uint32_t, CED_GetCountFrame,(CED_section hEdSection));
//DEC_FUN(CED_para, CED_GetFrame,(CED_section hEdSection,int number));
DEC_FUN(EDBOX, CED_GetFrameRect,(CED_para hEdFrame));
DEC_FUN(int32_t, CED_GetFramePosition,(CED_para hEdFrame));
DEC_FUN(int32_t, CED_GetFrameBorderSpace,(CED_para hEdFrame));
DEC_FUN(int32_t, CED_GetFrameDxfrtextx, (CED_para hEdFrame));
DEC_FUN(int32_t, CED_GetFrameDxfrtexty, (CED_para hEdFrame));
DEC_FUN(int32_t, CED_GetFrameFlag, (CED_para hEdFrame));
DEC_FUN(CED_para, CED_GetFirstObject,(CED_para hObject));
DEC_FUN(CED_para, CED_GetNextObject,(CED_para hObject));
DEC_FUN(Bool32, CED_IsTable,(CED_para hObject));
DEC_FUN(Bool32, CED_IsFrame,(CED_para hObject));
DEC_FUN(Bool32, CED_IsParagraph,(CED_para hObject));
DEC_FUN(Bool32, CED_IsFictive,(CED_para hEdParagraph));
DEC_FUN(uint32_t, CED_GetCountRow,(CED_para hEdTable));
DEC_FUN(CED_para, CED_GetTableRow,(CED_para hEdTable, int num));
DEC_FUN(Bool32, CED_GetTableRowParams,(CED_para hEdRow, int* left, int* rowHeight, int* leftBrdrType, int* leftBrdrWidth, int* rightBrdrType, int* rightBrdrWidth, int* topBrdrType, int* topBrdrWidth, int* bottomBrdrType, int* bottomBrdrWidth, int* gaph, int* position, Bool32* header));
DEC_FUN(uint32_t, CED_GetCountCell,(CED_para hEdRow));
DEC_FUN(CED_para, CED_GetCell,(CED_para hEdRow, int number));
DEC_FUN(Bool32, CED_GetCellParams,(CED_para hEdCell, int* cellX, int* merging, int* vertTextAlign, int* leftBrdrType, int* leftBrdrWidth, int* rightBrdrType, int* rightBrdrWidth, int* topBrdrType, int* topBrdrWidth, int* bottomBrdrType, int* bottomBrdrWidth, EDBOX* layout, int* shading, int* color));
DEC_FUN(int32_t, CED_GetCellFlag, (CED_para hEdCell));
DEC_FUN(int32_t*,CED_GetLinesX,(CED_para hEdTable));
DEC_FUN(int32_t *,CED_GetRowsHeights,(CED_para hEdTable));
DEC_FUN(uint32_t*,CED_GetTableOfCells,(CED_para hEdTable));
DEC_FUN(EDSIZE, CED_GetSize,(CED_para hEdTable));
DEC_FUN(CED_para, CED_GetLogicalCell,(CED_para hEdTable, int number));
DEC_FUN(int, CED_GetCountLogicalCell,(CED_para hEdTable));
DEC_FUN(EDRECT, CED_GetIndent,(CED_para hEdParagraph));
DEC_FUN(uint32_t,CED_GetAlignment,(CED_para hEdParagraph));
DEC_FUN(EDBOX, CED_GetLayout,(CED_para hEdParagraph));
DEC_FUN(uint32_t, CED_GetUserNumber,(CED_para hEdParagraph));
DEC_FUN(EDSIZE, CED_GetInterval,(CED_para hEdParagraph));
DEC_FUN(Bool32, CED_GetParaParams,(CED_para hEdParagraph,int*  color, int*  shading, int* spaceBetweenLines, char* spcBtwLnsMult, char*  keep));
DEC_FUN(Bool32, CED_GetParaBorders,(CED_para hEdParagraph, int* leftBrdrType, int* leftBrdrWidth, int* rightBrdrType, int* rightBrdrWidth, int* topBrdrType, int* topBrdrWidth, int* bottomBrdrType, int* bottomBrdrWidth,int* brdrBtw));
DEC_FUN(uint32_t, CED_GetCountLine,(CED_para hEdParagraph));
DEC_FUN(CED_line, CED_GetLine,(CED_para hEdParagraph,int number));
DEC_FUN(Bool32, CED_GetLineHardBreak,(CED_line hEdLine));
DEC_FUN(int32_t, CED_GetLineDefChrFontHeight,(CED_line hEdLine));
DEC_FUN(uint32_t, CED_GetCountChar,(CED_line hEdLine));
DEC_FUN(CED_char, CED_GetChar,(CED_line hEdLine,int number));
DEC_FUN(Bool32, CED_IsPicture,(CED_char hEdChar));
DEC_FUN(LETTER*, CED_GetAlternatives,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharFontHeight,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharFontAttribs,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharFontNum,(CED_char hEdChar));
DEC_FUN(EDRECT, CED_GetCharLayout,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharFontLang,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharBackgroundColor,(CED_char hEdChar));
DEC_FUN(int32_t, CED_GetCharForegroundColor,(CED_char hEdChar));

// The words of a page: the runs of characters between spaces in a line
// (punctuation included), to be read and changed as a whole.
struct CED_WordLetter
{
	EDRECT layout;		// in the image, pixels
	uchar code;			// in the code page of the language
	uchar probability;
	int lang;			// PUMA_LANG_...
};
struct CED_Word
{
	CED_line line;
	int first;			// the number of its first character in the line
	std::vector<CED_WordLetter> letters;
	bool hyphen = false;	// a hyphen (hidden: the word goes on in the next line) follows it
};
DEC_FUN(void, CED_GetWords,(CED_page hEdPage, std::vector<CED_Word> &words));
// Puts the letters in place of the word's, as many or not; they keep the
// format of its first one. FALSE if the word is not there as it was read.
DEC_FUN(Bool32, CED_ReplaceWord,(const CED_Word &word, const std::vector<CED_WordLetter> &letters));


DEC_FUN(Bool32, CED_WriteFormattedRtf,(const char * fileName, CED_page hEdPage));
DEC_FUN(Bool32, CED_MergeFormattedRtf,(const char * fileName, CED_page hEdPage));
#ifdef _DEBUG
DEC_FUN(void, CED_ShowTree,(char * name, CED_page hEdPage));
#endif

DEC_FUN(void, CED_SetLogFileName,(const char * name));

#undef DEC_FUN



#pragma pack (pop)


#endif
