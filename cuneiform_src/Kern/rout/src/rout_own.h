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


// ROUT_OWN.H

#pragma once

#include "stdafx.h"
#include "rout.h"
#include "cfio.h"

#include "ced.h"
//#include "ced_struct.h"
#include "resource.h"

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <limits.h>

#include "compat_defs.h"

//*****************************************************************

// Отладочные макры
// Осторожно, макра DEBUG_PRINT состоит из нескольких предложений
// и не должна использоваться после if без фигурных скобок...
// Правильно: if (...) { DEBUG_PRINT(...,...,...); }
#ifdef _DEBUG
	#define DEBUG_PRINT \
			gFile = __FILE__;gLine = __LINE__;\
			MyDebugPrint
#else
	#define DEBUG_PRINT if(0) MyDebugPrint
#endif

#define NOT_IMPLEMENTED NotImplemented(__FILE__,__LINE__)
#define WRONG_ARGUMENT  WrongArgument(__FILE__,__LINE__)
#define NO_MEMORY NoMemory(__FILE__,__LINE__)
#define ERR_WRITING_TO_FILE ErrWritingToFile(__FILE__,__LINE__)
#define ERR_OPEN_FILE ErrOpenFile(__FILE__,__LINE__)
#define ERR_CLOSE_FILE ErrCloseFile(__FILE__,__LINE__)
#define ERR_CREATE_DIRECTORY ErrCreateDirectory(__FILE__,__LINE__)
#define ERR_PICTURE_DATA ErrPictureData(__FILE__,__LINE__)
#define ERR_LOAD_ALPHABET ErrLoadAlphabet(__FILE__,__LINE__)
#define ERR_LOAD_REC6LIST ErrLoadRec6List(__FILE__,__LINE__)
#define ERR_UPDATE_ACTIVE_ALPHABET ErrUpdateActiveAlphabet(__FILE__,__LINE__)

#define PAGE_NOT_LOADED ErrPageNotLoaded(__FILE__,__LINE__)
#define OBJECT_NOT_FOUND ErrObjectNotFound(__FILE__,__LINE__)
#define POSSIBLE_LOSS_OF_DATA ErrPossibleLossOfData(__FILE__,__LINE__)
#define ASSERT assert

#define NEW_LINE {if(!NewLine()) return FALSE;}
#define ONE_CHAR(a) {if(!OneChar(a)) return FALSE;}
#define PUT_STRING(a) {if(!PutString((char*)a)) return FALSE;}
#define PUT_SPACES(a) {if(!PutSpaces((long)a)) return FALSE;}

#define WORDS_CONTROL(a) {if(!WordsControl(a)) return FALSE;}
#define IS_LETTER(c) IsLetter((Byte)c)
#define INIT_MEMORY(a,b) {if(!InitMemory(a,b)) return FALSE;}
#define CHECK_MEMORY(a) {if(rout_mem.MemCur+(a)>rout_mem.MemEnd)\
						{NO_MEMORY; return FALSE;}}

//*****************************************************************
// Глобальные данные.

//*****************************************************************
// Функции из CFIO

//*****************************************************************
// Для отладочной печати

// Отладочная опция для проверки межмодульных связей

// Параметры инициализации и мой код ошибки
extern uint16_t gwLowRC_rout;

// Язык распознавания, см. lang_def.h

// Для Французского Windows

// Формат, см. enum ROUT_FMT

// Текущая кодировка, см. enum ROUT_CODE

// Активная таблица перекодировки

// Сохранять ли концы строк в текстовых форматах

// Нераспознанный символ

// Собственный кусок памяти, выделяется при инициации

// Рабочая память: внешняя или своя.
// В начале памяти и в конце отводятся бамперы для страховки.

// Настройка перекодировки, загружаемая из REC6.DAT
// для Узбекского и Казахского.

// Для удобства

// Конец строки
#if defined(_WIN32) || defined(__CYGWIN__)
inline constexpr char gEOL[4] = {0x0d, 0x0a};
#else
inline constexpr char gEOL[4] = {0x0a, 0x00};
#endif

// Имя страницы без расширения .tif или .fed;
// может включать или не включать путь

// Загруженная страница

// Страница была загружена мной

// Состояние обхода страницы.
// Модуль Browse.cpp.

// Раздел

// Колонка

// Фрейм

// Таблица

// Формат таблицы

// Строка таблицы

// Клетка

// Абзац

// Строка

// Конец строки "жесткий" (TRUE) или "скрытый" (FALSE)

// Символ

// Скрытый символ

// Куда был записан символ

// Исходный код символа

// Набор альтернатив

// Символы и картинки

// Поиск объекта на странице

// Размер алфавита

// Прописные (строка "АБВ...")

// Строчные  (строка "абв...")

// Гласные (строка "^...")

// Склейка переносов и строк (Words.cpp):
// Все буквы (позиционная таблица)
#define CASE_UPPER	1	// Прописная буква
#define CASE_LOWER	2	// Строчная буква
#define CASE_VOWEL	4	// Гласная буква
#define CASE_DIGIT	8	// Цифра

// Последний конец строки в текущем абзаце

// Начало слова

// Последний дефис в слове

// Структуры для создания построчного представления
// табличного текста. Модуль TableText.cpp.

// Представление одной строки текста
typedef struct {
	long ltext;			// Длина строки текста
	Byte *text;			// Адрес строки текста
} LINE_TEXT;

// Для упрощения распределения памяти для массива
// дескрипторов строк текста устанавливается
// максимальное количество строк текста в одной таблице:

// Массив дескрипторов строк текста:

// Построчное представление текста в одной ячейке таблицы:
typedef struct {
	long lines;			// Количество строк текста в ячейке
	long width;			// Ширина ячейки ( = максимальная длина
						// строк текста в ячейке )
	LINE_TEXT *line;	// Информация о строках текста в ячейке
	long row;			// В какой строке таблицы начинается ячейка
	long col;			// В какой колонке таблицы начинается ячейка
} CELL_TEXT;

// Табличный текст, разложенный построчно по ячейкам:

// Дескриптор текущей ячейки

// Массив верхних координат строк таблицы
// (измеряется в текстовых строках от верха таблицы)

// Массив нижних координат строк таблицы
// (измеряется в текстовых строках от верха таблицы)

// Общая высота таблицы (низ нижней строки)

// Общая ширина таблицы (по правой колонке)

// Массив ширин колонок таблицы. Определяется для каждой
// колонки как максимум ширины ячеек, НАЧИНАЮЩИХСЯ
// в данной колонке таблицы.

// Массив левых координат колонок таблицы
// (измеряется в текстовых символах от левого края таблицы)

// Массив правых координат колонок таблицы
// (измеряется в текстовых символах от левого края таблицы)

// Интервалы между ячейками таблицы
// по вертикали и по горизонтали

// Смещение таблицы от начала строки

// Текушие текстовые координаты

// Список разделителей:
// 0 - перед первой колонкой таблицы
// 1 - между колонками таблицы
// 2 - после последней колонки таблицы

// Опции табличного текста

// Картинка

// Размер картинки в TIFF-файле в пикселах

// Размер картинки на экране в twips

// Имя подпапки для картинок "<page>_files". Путь не включается.

// Таблица алфавитов
#define kMaxSizeAlphabet 63

// Output options, set through ROUT_SetImportData; defined in rout_dll.cpp.
struct RoutOptions
{
    long Language = -1;
    long Format = 0;
    long ActiveCode = ROUT_CODE_ANSI;
    Bool PreserveLineBreaks = FALSE;
    Bool SecondDictionary = FALSE;	// the page was read in two languages
    char BadChar = '~';
    Bool langUzbek = FALSE;
    Bool langKaz = FALSE;
    char PageName[_MAX_PATH] = "PageName";
    long MaxTextLinesInOneTable = 5000;
    long TableTextIntervalBetweenCellsYY = 0;
    long TableTextIntervalBetweenCellsXX = 4;
    long TableTextLeftIndent = 0;
    char TableTextSeparators[8] = "";
    long TableTextOptions = ROUT_TABLE_TEXT_INCLUDED | ROUT_TABLE_TEXT_ALIGN_COLUMNS | 0;
};
extern RoutOptions rout_opt;

// The output buffer; defined in rout_dll.cpp.
struct RoutMemory
{
    Handle OwnMemory = NULL;
    long OwnMemorySize = 16384;
    long BumperSize = 16;
    Byte *MemStart = 0;
    Byte *MemEnd = 0;
    Byte *MemCur = 0;
};
extern RoutMemory rout_mem;

// Code conversion tables; defined in rout_dll.cpp.
struct RoutCodes
{
    Byte *ActiveCodeTable = NULL;
    long CountTigerToUserCharSet = 0;
    uchar **TigerToUserCharSet = NULL;
    Byte AlphabetTable[256] = {};
};
extern RoutCodes rout_codes;

// Walk over the CED page being written out; defined in rout_dll.cpp.
struct RoutBrowse
{
    CED_page PageHandle = 0;
    long HitTables = 0;
    long TableRows = 0;
    long TableCols = 0;
    long TableCells = 0;
    int32_t *LogicalCells = 0;	// CED's table of cells: 32-bit, -1 where none
    long IndexTableRow = 0;
    CED_para CellHandle = 0;
    long HitCells = 0;
    long IndexTableCol = 0;
    long IndexTableCell = 0;
    CED_para ParagraphHandle = 0;
    long HitParagraphs = 0;
    CED_line LineHandle = 0;
    long HitLines = 0;
    Bool EdLineHardBreak = FALSE;
    Bool EdCharHidden = FALSE;
    Byte *CharBack = NULL;
    ulong CharCode = 0;
    long HitChars = 0;
    long HitPictures = 0;
    LINE_TEXT *BegLineText = NULL;
    LINE_TEXT *CurLineText = NULL;
    long *TableColWidths = NULL;
    long PictureNumber = 0;
    Byte *PictureData = 0;
    long PictureLength = 0;
    EDSIZE PictureGoal = {};
};
extern RoutBrowse rout_br;

//*****************************************************************
// Конец глобальных данных
//*****************************************************************
// Rout_DLL.cpp

Handle MyAlloc(uint32_t dwSize, uint32_t dwFlag);
Bool32 MyFree(Handle hMem);

void MyDebugPrint(const char *format,...);
void ClearError();
void NotImplemented(const char *file, long line);
void WrongArgument(const char *file, long line);
void NoMemory(const char *file, long line);

void ErrOpenFile(const char *file, long line);
void ErrWritingToFile(const char *file, long line);
void ErrCloseFile(const char *file, long line);
void ErrPageNotLoaded(const char *file, long line);
void ErrObjectNotFound(const char *file, long line);
void ErrPossibleLossOfData(const char *file, long line);
void ErrPictureData(const char *file, long line);
void ErrLoadAlphabet(const char *file, long line);
void ErrLoadRec6List(const char *file, long line);
void ErrUpdateActiveAlphabet(const char *file, long line);

Bool InitMemory(Byte *memStart, long sizeMem);
Bool SetTableTextSeparators(char* s);

//*****************************************************************
// CodeTables.cpp
void ResetCodeTables();
Bool UpdateActiveCodeTable();
long GetCodePage();
uint32_t RoutUnicode(unsigned char c);

//*****************************************************************
// Rout.cpp
Bool SetLanguage(long language);
Bool SetFormat(long format);
Bool SetActiveCode(long code);
long BrowseObjects(ulong targetIndex);
long BrowseTables(ulong targetIndex);

//*****************************************************************
// Browse.cpp

// Функция, вызываемая при обходе страницы для каждого объекта
typedef Bool (*FNROUT_BrowseFunction)(
			Handle hObject,
			long reason	// См. enum BROWSE_REASON
			);

// Обход страницы
Bool BrowsePage(FNROUT_BrowseFunction BrowseFunction,
				Bool wantSkipTableCells,
				Bool wantSkipParagraphs
				);

// Обход ячеек таблицы
Bool BrowseCells(FNROUT_BrowseFunction BrowseFunction);

// Обход таблицы, включает обход ячеек, а также
// начальное и конечное сообщение
Bool BrowseTable(FNROUT_BrowseFunction BrowseFunction);

// Обход абзацев, таблиц и фреймов
// в родительском объекте (колонке, фрейме, ячейке)
Bool BrowseParagraphs(CED_para hParentObject,
			FNROUT_BrowseFunction BrowseFunction,
			Bool wantSkipTableCells,
			Bool wantSkipParagraphs
			);

typedef enum {
	BROWSE_PAGE_START = 1,
	BROWSE_PAGE_END,		// 2

	BROWSE_SECTION_START,	// 3
	BROWSE_SECTION_END,		// 4

	BROWSE_COLUMN_START,	// 5
	BROWSE_COLUMN_END,		// 6

	BROWSE_FRAME_START,		// 7
	BROWSE_FRAME_END,		// 8

	BROWSE_TABLE_START,		// 9
	BROWSE_TABLE_END,		// 10

	BROWSE_ROW_START,		// 11
	BROWSE_ROW_END,			// 12

	BROWSE_CELL_START,		// 13
	BROWSE_CELL_END,		// 14

	BROWSE_PARAGRAPH_START,	// 15
	BROWSE_PARAGRAPH_END,	// 16

	BROWSE_LINE_START,		// 17
	BROWSE_LINE_END,		// 18

	BROWSE_CHAR,			// 19

	BROWSE_PICTURE			// 20

} BROWSE_REASON;

//*****************************************************************
// Text.cpp
Bool MakeText();
Bool NewLine();
Bool OneChar(CED_char charHandle);
Bool PutString(char *s);
Bool PutSpaces(long lth);

//*****************************************************************
// Words.cpp
Bool IsLetter(Byte c);
Bool IsEOL(Byte c);
Bool WordsControl(long reason);
Bool WordEnd();

//*****************************************************************
// HTML.cpp
Bool MakeHTML();
Bool MakeHOCR();
//*****************************************************************
// То чего не хватает в CED.H (из EDP.H и EDFILE.H)
#define FONT_DBLUNDERLINED 1 // подчеркнутый двойной линией
#define FONT_HIDDEN		   2 // скрытый
#define FONT_BOLD          4 // жирный
#define FONT_LIGHT         8
#define FONT_ITALIC       16 // курсивный
#define FONT_PROTECT      32 // защищенный
#define FONT_UNDERLINE    64 // подчеркнутый
#define FONT_STRIKE		 128 // перечеркнутый
#define FONT_SUPER		 256 // верхний индекс
#define FONT_SUB		 512 // нижний индекс
#define FONT_FOOTNOTE	1024 // сноска

#define ALIGN_LEFT		2
#define ALIGN_RIGHT		4
#define ALIGN_CENTER	8
#define ALIGN_MASK		(ALIGN_LEFT | ALIGN_RIGHT | ALIGN_CENTER)

//*****************************************************************
// TableText.cpp
Bool MakeTableText();
Bool TableText_Prepare();
Bool TableText_Delete();

// Обход построчного представления таблицы:
typedef enum {
	BROWSE_TABLE_TEXT_TABLE_START = 1,
	BROWSE_TABLE_TEXT_TABLE_END,

	BROWSE_TABLE_TEXT_RECORD_START,
	BROWSE_TABLE_TEXT_RECORD_END,

	BROWSE_TABLE_TEXT_STRING

} BROWSE_TABLE_TEXT_REASON;

// Функция, вызываемая при обходе построчного
// представления таблицы
typedef Bool (*FNROUT_BrowseTableTextFunction)(
				long reason // См. enum BROWSE_TABLE_TEXT_REASON
				);

Bool BrowseTableText(FNROUT_BrowseTableTextFunction
						BrowseTableTextFunction);

//*****************************************************************
// TableDBF.cpp
Bool MakeTableDBF();

//*****************************************************************
// Pictures.cpp

// Получить кортинку из спецсимвола
Bool PictureFromChar(CED_char charHandle);

// Извлечь номер картинки из спецсимвола
long GetPictureNumber(CED_char charHandle);

// Записать картинку в BMP-файл
Bool WritePictureToBMP_File(
				Byte *pDIB,	   // Адрес DIB включая заголовок
				long lenDIB,   // Длина DIB включая заголовок
				char *filename // Имя файла
				);

//*****************************************************************
