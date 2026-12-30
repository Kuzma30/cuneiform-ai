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

//Filename: ced_struct.h
//Created 7.12.98 by Bozhenov Artem, (C)CT inc.

#ifndef _CED_STRUCT_
#define _CED_STRUCT_


/*#include <windows.h>*/
//#include "edfile.h"
#include "ced.h"

#include <memory>
#include <string>
#include <type_traits>
#include <vector>

inline constexpr auto FICTIVE = 0xf000;
inline constexpr auto COLUMN_BEGIN = (1|FICTIVE);
inline constexpr auto LAST_IN_COLUMN = (2|FICTIVE);
inline constexpr auto FRAME_BEGIN = (3|FICTIVE);
inline constexpr auto FRAME_END = (4|FICTIVE);
inline constexpr auto TAB_BEGIN = (5|FICTIVE);
inline constexpr auto TAB_CELL_BEGIN = (6|FICTIVE);
inline constexpr auto TAB_END = (7|FICTIVE);
inline constexpr auto TAB_ROW_BEGIN = (8|FICTIVE);
class CEDPage;
class CEDSection;
class CEDParagraph;
class CEDLine;
class CEDChar;

// Descriptors of the special (fictive) paragraphs: column, frame, table,
// row and cell. Every kind derives from EDDescr, whose 'next' links the
// paragraphs of one structure, so code can walk them generically through
// EDCOLDESCR. A paragraph owns its descriptor (CEDParagraph::descriptor).
struct EDDescr
{
	CEDParagraph* next = nullptr;
	virtual ~EDDescr() = default;
};

typedef EDDescr EDCOLDESCR;	// a column has nothing but the link

struct edFrameDescr : EDDescr	// next: the FRAME_END paragraph (was 'last')
{
	EDBOX	rec = {0, 0, 0, 0};
	uchar position = 0;
	int borderSpace = 0;
	int dxfrtextx = 0;
	int dxfrtexty = 0;
	int flag = 0;
};
typedef edFrameDescr EDFRAMEDESCR;

struct edTabDescr : EDDescr
{
	CEDParagraph *last = nullptr, *cur = nullptr;
	int numOfRows = 0;
	int *table = nullptr, *linesX = nullptr, *linesY = nullptr;	// new[]
	edSize size = {0, 0};
	~edTabDescr() override
	{
		delete[] table;
		delete[] linesX;
		delete[] linesY;
	}
};
typedef edTabDescr EDTABDESCR;

struct edCellDescr : EDDescr
{
	int cellX = 0;
	int merging = 0;
	int vertTextAlign = 0;
	int leftBrdrType = 0, leftBrdrWidth = 0;
	int rightBrdrType = 0, rightBrdrWidth = 0;
	int topBrdrType = 0, topBrdrWidth = 0;
	int bottomBrdrType = 0, bottomBrdrWidth = 0;
	EDBOX layout = {0, 0, 0, 0};
	int shading = 0;
	int color = 0;
	int flag = 0;
};
typedef edCellDescr EDCELLDESCR;

struct edRowDescr : EDDescr	// next: first cell
{
	CEDParagraph *last = nullptr, *cur = nullptr;	// next row or table end; last input cell
	int numOfCells = 0;
	int left = 0;
	int rowHeight = 0;
	int leftBrdrType = 0, leftBrdrWidth = 0;
	int rightBrdrType = 0, rightBrdrWidth = 0;
	int topBrdrType = 0, topBrdrWidth = 0;
	int bottomBrdrType = 0, bottomBrdrWidth = 0;
	int gaph = 0;
	int position = 0;
	Bool32 header = 0;
};
typedef edRowDescr EDROWDESCR;

// Owning pointer to a paragraph descriptor. Assigning a new descriptor
// deletes the old one; (T*)para->descriptor gives the typed descriptor.
class EDDescrPtr
{
	std::unique_ptr<EDDescr> p;
public:
	EDDescrPtr() = default;
	EDDescrPtr &operator=(EDDescr *d) { p.reset(d); return *this; }
	EDDescrPtr &operator=(std::nullptr_t) { p.reset(); return *this; }
	explicit operator bool() const { return p != nullptr; }
	EDDescr *get() const { return p.get(); }
	template <class T> explicit operator T *() const
	{
		static_assert(std::is_base_of<EDDescr, T>::value, "not a paragraph descriptor");
		return static_cast<T *>(p.get());
	}
};

struct fontEntry
{
	uchar fontNumber = 0;
	uchar fontPitchAndFamily = 0;
	uchar fontCharset = 0;
	std::string fontName;
};
struct pictEntry
{
	uint16_t pictNumber = 0;
	EDSIZE pictSize = {0, 0};
	EDSIZE pictGoal = {0, 0};
	uchar pictAlign = 0;
	uchar type = 0;
	std::vector<char> data;	// picture bytes (a DIB)
	uint32_t len() const { return (uint32_t)data.size(); }
};
#define DEC_FUN(a,b,c) typedef a (*FN##b)c

DEC_FUN(Bool32,CED_FormattedWrite,(char * fileName, CEDPage *page));
DEC_FUN(CEDPage*,CED_FormattedLoad,(char * file,Bool32 readFromFile, uint32_t bufLen));
DEC_FUN(void,CED_DeleteTree,(CEDPage * pg));


#undef DEC_FUN

class CED_FUNC(CEDPage)
{
public:

	//picture data
	EDSIZE	sizeOfImage = {0, 0};	// The size of the original image in pixels
	EDSIZE	dpi = {0, 0};			//scanner resolution for this picture
	int		turn = 0;			// Tangent angle on the vertical images * 2048
	std::string imageName;		// Filename image. If the path is not specified, is searched in one
	                            // Directory with the file ed

	int		pageNumber = 0;		// Number of Pages (= 0 not in batch mode)
	EDSIZE	pageSizeInTwips = {0, 0};	// The width of the page in twip (1dyuym = 1440tvipov) for text editor
	EDRECT	pageBordersInTwips = {0, 0, 0, 0};
	char	unrecogChar = 0;
	char	recogLang = PUMA_LANG_RUSENG;
	Bool32  resizeToFit = 0;

	std::vector<fontEntry> fontTable;	// table of fonts
	std::vector<pictEntry> picsTable;	// table of pictures
	int FontCount() const { return (int)fontTable.size(); }
	int PictCount() const { return (int)picsTable.size(); }

	CEDPage() = default;
	~CEDPage();
	CEDPage(const CEDPage &) = delete;
	CEDPage &operator=(const CEDPage &) = delete;

	Bool32	FormattedWriteRtf(const char * fileName, Bool merge);

	CEDSection * GetSection(int _num);
	CEDParagraph * GetParagraph(int _num);
	CEDLine * GetLine(int _num);
	CEDChar * GetChar(int _num);

	Bool32	GoToNextSection();
	Bool32	GoToNextParagraph(Bool32 NonFictiveOnly);
	Bool32	GoToNextLine();
	Bool32	GoToNextChar();

	int	GetNumberOfSections();
	int	GetNumberOfParagraphs();
	int	GetNumberOfLines();
	int	GetNumberOfChars();

	Bool32 CreateFont(uchar fontNumber, uchar fontPitchAndFamily, uchar fontCharset,
				const char* fontName);
	Bool32 GetFont(int number, uchar* fontNumber, uchar* fontPitchAndFamily, uchar* fontCharset,
				char** fontName);

	int GetFontByNum(uchar fontNumber);

	Bool32 CreatePicture(int pictNumber, EDSIZE pictSize, EDSIZE pictGoal, int pictAlign, int type, const void * data, int len);

	CEDSection * InsertSection();	//inserts new section after current one. inserted one becomes current
								//sets pointer to the inserted one
//	CEDSection * DeleteSection(Bool32 _deleteSubItems);	//deletes current section. previous one becomes current
								//return it
				//_deleteSubItems - either delete all daughter elements or attach it to previous object
	CEDSection * SetCurSection(CEDSection* _sect);//sets new value of current section
	CEDSection * SetCurSection(int _number);//sets new value of current section

	CEDSection * GetCurSection();	//returns current section
	int		GetNumOfCurSection();	//returns current section

	CEDSection * NextSection();	//returns next section, 0 if last
	CEDSection * PrevSection();	//return previous section, 0 if first

	int NumberOfSections = 0;

	CEDSection * sections = nullptr;	//connected list of sections
	CEDSection * curSect = nullptr;		//current section
	};

class CED_FUNC(CEDSection)
{
public:
	int		numberOfColumns = 0;	//Рљ The number of columns in the section (n pieces)
//	int		numberOfFrames;		//РљNumber of frames-1 in the section (n-1 pieces)
	//SIZE *	pColSize;		// Pointer to n-1 piece structures SIZE.cx-width columns,
								// SIZE.cy - the distance to the next column in twip
	                            // width_last_column width = page - width_fields --
	                            // width_columns_before - width_between_columns_itervalov

	EDRECT	borders = {0, 0, 0, 0};	// padding from the edge of paper
	int colInterval = 0;
	char sectionBreak = 0;
	int width = 0;
	int height = 0;
	char orientation = 0;
	int headerY = 0;
	int footerY = 0;
	int numSnakeCols = 0;
	Bool lineBetCol = 0;
	std::vector<EDCOL> colInfo;	// numSnakeCols entries

	CEDParagraph * CreateColumn();
	CEDParagraph * CreateFrame(CEDParagraph* hObject, edBox rect, char position=-1, int borderSpace=-1, int dxfrtextx=-1, int dxfrtexty=-1);
	CEDParagraph * CreateParagraph(CEDParagraph * hObject,int align, EDRECT indent, int UserNum,int FlagBorder,EDSIZE interval, edBox layout, int  color, int  shading,
						   int spaceBetweenLines, char spcBtwLnsMult,
						   char  keep);

	CEDParagraph * CreateTable(CEDParagraph * hObject);
//	CEDParagraph * ReCreateTable(CEDParagraph * hTable,EDSIZE sz, int * cx,int * cy, int * table,
//				   Bool32 * bHorShow,Bool32 * bVerShow);
	CEDParagraph * CreateTableRow(CEDParagraph * hTable,
		int left, int rowHeight,
		int leftBrdrType, int leftBrdrWidth,
		int rightBrdrType, int rightBrdrWidth,
		int topBrdrType, int topBrdrWidth,
		int bottomBrdrType, int bottomBrdrWidth,
		int gaph, int position, Bool32 header);

	CEDParagraph * CreateCell(CEDParagraph* hRow, int cellX, int merging, int vertTextAlign, int leftBrdrType, int leftBrdrWidth, int rightBrdrType, int rightBrdrWidth, int topBrdrType, int topBrdrWidth, int bottomBrdrType, int bottomBrdrWidth, EDBOX layout, int shading, int color);

	CEDParagraph * GetColumn( int _num);
//	CEDParagraph * GetFrame( int _num);

	CEDSection() = default;

	CEDParagraph * InsertParagraph(Bool32 AfterCurrent=TRUE);	// Inserts new paragraph after the current. Current becomes a new paragraph
								// Returns pointer to the newly created bullet
//	CEDParagraph * DeleteParagraph(Bool32 _deleteSubItems);	//deletes current paragraph. previous one becomes current
								//return it
				//_deleteSubItems - either delete all daughter elements or attach it to previous object
	CEDParagraph *	SetCurParagraph(CEDParagraph* _para);//sets new value of current paragraph
	CEDParagraph * SetCurParagraph(int _number);//sets new value of current paragraph

	CEDParagraph * GetCurParagraph();	//returns current paragraph
	int		GetNumOfCurParagraph();	//returns current paragraph

	CEDParagraph * NextParagraph(Bool32 _goThroughSect);	//returns next paragraph, 0 if last
	CEDParagraph * PrevParagraph(Bool32 _goThroughSect);	//returns previous paragraph, 0 if first
		//If _goThroughSect = TRUE, then we consider boundary paragraphs in file, othrwise in section

	CEDParagraph * paragraphs = nullptr;	//connected list of paragraphs
	CEDParagraph * columnsBeg = nullptr, *columnsEnd = nullptr, *columnsCur = nullptr;

	CEDParagraph * curPara = nullptr;	//current paragraph
	CEDSection * prev = nullptr, *next = nullptr;	//pointer to neibor elements in connected list
	int internalNumber = 0;			//number of paragraph from start of the file

friend class CEDPage;
};

class CED_FUNC(CEDParagraph)
{
public:
	int		type = 0;					// Type paragraph
	int		alignment = 0;				// Alignment abzattsa
	EDRECT	indent = {0, 0, 0, 0};					// Indentation: left = left, right = width, top = red.line (in twip)
	int		userNumber = 0;				// ID number, the user at the stage of fragmentation
	int		border = 0;					//  frame around abzattsa
	EDSIZE	interval = {0, 0};				//  cx-upper indentation, cy-bottom

	edBox		layout = {0, 0, 0, 0};					//  Location paragraph on page
	int		color = 0;
	int		shading = 0;
	int		spaceBetweenLines = 0;
	char	spcBtwLnsMult = 0;
	char	keep = 0;

	int leftBrdrType = 0;
	int rightBrdrType = 0;
	int topBrdrType = 0;
	int bottomBrdrType = 0;
	int leftBrdrWidth = 0;
	int rightBrdrWidth = 0;
	int topBrdrWidth = 0;
	int bottomBrdrWidth = 0;
	int brdrBtw = 0;

	EDDescrPtr descriptor;	// descriptor of a special (fictive) paragraph, if any
	template <class T> T *Descr() const { return (T *)descriptor; }


	CEDParagraph() = default;

	CEDLine*	GetLine(int _num);
	int	GetCountLine();

	CEDParagraph* GetFirstObject();
	CEDParagraph*	GetNextObject();
	CEDParagraph* GetCell(int cell);
	CEDParagraph* GetRow(int row);
	CEDParagraph* GetLogicalCell(int number);
	int GetCountLogicalCell();
	void CreateTableOfCells();
	CEDLine * InsertLine();	//inserts new line after current one. new line becomes current
								//returns pointer to new line
	//CEDLine * DeleteLine(Bool32 _deleteSubItems);	//deletes current line. previous one becomes current
								//return it
				//_deleteSubItems - either delete all daughter elements or attach it to previous object

	void	SetCurLine(CEDLine* _line);//sets new value of current line
	CEDLine * SetCurLine(int _number);//sets new value of current line

	CEDLine * GetCurLine();	//returns current line
	int		GetNumOfCurLine();	//returns current line

	CEDLine * NextLine(Bool32 _goThroughPara);	//returns next line, 0 if last
	CEDLine * PrevLine(Bool32 _goThroughPara);	//returns previous line, 0 if first
		//If _goThroughSect = TRUE, then we consider boundary lines in file, otherwise in paragraph

	CEDLine * lines = nullptr;	//connected list of lines
	int		numOfLines = 0;
	CEDLine * curLine = nullptr;	//current line
	CEDParagraph * prev = nullptr, *next = nullptr;	//pointer to neibor elements in connected list
	int internalNumber = 0;			//number of paragraph from start of file
	int parentNumber = 0;			//number of parent in file
friend class CEDSection;
friend class CEDPage;
};

class CED_FUNC(CEDLine)
{
public:
	Bool32	hardBreak = FALSE;
	int defChrFontHeight = -1;

	CEDLine() = default;

	CEDChar*	GetChar(int _num);
	int	GetCountChar();

	CEDChar * InsertChar();	//inserts new symbol after current one. new symbol becomes current
								//returns pointer to new symbol
//	CEDChar * DeleteChar(Bool32 _deleteSubItems);	//deletes current symbol. previous one becomes current
								//return it
					//_deleteSubItems - either delete all daughter elements or attach it to previous object
	void	SetCurChar(CEDChar* _char);//set new value of current symbol
	CEDChar * SetCurChar(int _number);//set new value of current symbol

	CEDChar * GetCurChar();	//return current symbol
	int		GetNumOfCurChar();	//return current symbol

	CEDChar * NextChar(Bool32 _goThroughLines);	//returns next symbol, 0 if last
	CEDChar * PrevChar(Bool32 _goThroughLines);	//returns previous symbol, 0 if first
		//if _goThroughSect = TRUE, then we consider last symbol in file, otherwise in line

	CEDChar * chars = nullptr;	//connected list of symbols
	int		numOfChars = 0;

	CEDChar * curChar = nullptr;	//current symbol
	CEDLine * prev = nullptr, *next = nullptr;	//pointer to neibor elements in connected list
	int internalNumber = 0;			//number of line from start of file
	int parentNumber = 0;			//number of parent in a file
friend class CEDParagraph;
friend class CEDPage;
};

class CED_FUNC(CEDChar)
{
public:
	edRect		layout = {0, 0, 0, 0};	//layout of symbol in input image (in pixel)
	int		fontHeight = 0, fontAttribs = 0;	//font parameters
	int fontNum = 0;
	int fontLang = 0;
	int foregroundColor = 0;
	int backgroundColor = 0;
	std::vector<letterEx> alternatives;	//recognition alternatives
	int NumOfAltern() const { return (int)alternatives.size(); }

	CEDChar() = default;
	// copy layout and font attributes, not the alternatives or the links
	void CopyFormat(const CEDChar &o)
	{
		layout = o.layout;
		fontHeight = o.fontHeight;
		fontAttribs = o.fontAttribs;
		fontNum = o.fontNum;
		fontLang = o.fontLang;
		foregroundColor = o.foregroundColor;
		backgroundColor = o.backgroundColor;
	}
	CEDChar * prev = nullptr, *next = nullptr;	//pointer to neibor elements in connected list
protected:
	int parentNumber = 0;			//number of parent in a file
friend class CEDLine;
friend class CEDPage;
friend void FormattedTR(const text_ref* pt);
friend void StripLines();
};


#endif// _CED_STRUCT_
