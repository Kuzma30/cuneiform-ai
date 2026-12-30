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


// Browse.cpp

//********************************************************************
//********************************************************************

#include <string.h>
#include "stdafx.h"
#include "rout_own.h"

thread_local static CED_section gSectionHandle = 0;
thread_local static long gHitSections = 0;
thread_local static CED_para gColumnHandle = 0;
thread_local static long gHitColumns = 0;
thread_local static CED_para gFrameHandle = 0;
thread_local static long gHitFrames = 0;
thread_local static CED_para gTableHandle = 0;
thread_local static Handle gRowHandle = 0;

// Вызов функции обхода
// Если функция=NULL, тогда обход все равно совершается,
// при этом подсчитывается количество объектов gHitxxx
// FALSE означает прекратить обход и вернуть FALSE.
#define BROWSE_FUNCTION(a,b) \
		{if (BrowseFunction && \
			!BrowseFunction(a,b)\
		)\
			return FALSE;}

//********************************************************************
Bool BrowsePage(
	FNROUT_BrowseFunction BrowseFunction, // Вызывать при обходе
	Bool wantSkipTableCells,	// Пропускать клетки таблиц
	Bool wantSkipParagraphs		// Пропускать абзацы
	)
{
/* Обход страницы.

   Для каждого объекта вызывается функция "BrowseFunction"
   Если функция "BrowseFunction" возвращает FALSE, то
   обход страницы прекращается и BrowsePage также возвращает FALSE.

   На обход страницы влияют флаги обхода:
		wantSkipTableCells и
		wantSkipParagraphs
*/
	long sections=0, columns=0;
	long indexSection=0, indexColumn=0;

	// Текущие объекты на всех уровнях
	gSectionHandle = NULL;
	gColumnHandle = NULL;
	gFrameHandle = NULL;
	gTableHandle = NULL;
	rout_br.CellHandle = NULL;
	rout_br.ParagraphHandle = NULL;
	rout_br.LineHandle = NULL;

	// Счетчики найденных объектов
	gHitSections = 0;
	gHitColumns = 0;
	gHitFrames = 0;
	rout_br.HitTables = 0;
	rout_br.HitCells = 0;
	rout_br.HitParagraphs = 0;
	rout_br.HitLines = 0;

	rout_br.HitChars = 0;
	rout_br.HitPictures = 0;

	// Загружена ли страница
	if ( !rout_br.PageHandle )
		{
		PAGE_NOT_LOADED;
		return FALSE;
		}

	// Начало страницы
	BROWSE_FUNCTION(rout_br.PageHandle,BROWSE_PAGE_START);

	// Разделы
	sections = CED_GetCountSection(rout_br.PageHandle);
	for (indexSection = 0; indexSection < sections; indexSection++)
		{
		gSectionHandle = CED_GetSection(rout_br.PageHandle,indexSection);

		// Начало раздела
		ASSERT(gSectionHandle);
		gHitSections++;
		BROWSE_FUNCTION(gSectionHandle,BROWSE_SECTION_START);

		// Колонки
		columns = CED_GetCountColumn(gSectionHandle);
		for (indexColumn = 0; indexColumn < columns; indexColumn++)
			{
			gColumnHandle = CED_GetColumn(gSectionHandle,indexColumn);

			// Начало колонки
			ASSERT(gColumnHandle);
			gHitColumns++;
			BROWSE_FUNCTION(gColumnHandle,BROWSE_COLUMN_START);

			// Обход абзацев, таблиц и фреймов внутри колонки
			if (!BrowseParagraphs(gColumnHandle,
							BrowseFunction,
							wantSkipTableCells,
							wantSkipParagraphs
				))
				return FALSE;

			// Конец колонки
			BROWSE_FUNCTION(gColumnHandle,BROWSE_COLUMN_END);
			gColumnHandle = NULL;
			}

		// Фреймы на странице отменены, теперь они принадлежат
		// колонке и обрабатываются в функции BrowseParagraphs()
		// -- 18.10.99 E.P.
/*
		// Фреймы
		frames = CED_GetCountFrame(gSectionHandle);
		for (indexFrame = 0; indexFrame < frames; indexFrame++)
			{
			gFrameHandle = CED_GetFrame(gSectionHandle,indexFrame);

			// Начало фрейма
			ASSERT(gFrameHandle);
			gHitFrames++;
			BROWSE_FUNCTION(gFrameHandle,BROWSE_FRAME_START);

			// Обход абзацев, таблиц и фреймов
			if (!BrowseParagraphs(gFrameHandle,
							BrowseFunction,
							wantSkipTableCells,
							wantSkipParagraphs
				))
				return FALSE;

			// Конец фрейма
			BROWSE_FUNCTION(gFrameHandle,BROWSE_FRAME_END);
			gFrameHandle = NULL;
			}
*/
		// Конец раздела
		BROWSE_FUNCTION(gSectionHandle,BROWSE_SECTION_END);
		gSectionHandle = NULL;
		}

	// Конец страницы
	BROWSE_FUNCTION(rout_br.PageHandle,BROWSE_PAGE_END);

	return TRUE;

}
//********************************************************************
Bool BrowseParagraphs(CED_para hParentObject,
	FNROUT_BrowseFunction BrowseFunction, // Вызывать при обходе
	Bool wantSkipTableCells,	// Пропускать клетки таблиц
	Bool wantSkipParagraphs		// Пропускать абзацы
	)
{
/*
   Обход абзацев, таблиц и фреймов в заданном
   объекте hParentObject (колонке, фрейме, ячейке)

   Для каждого абзаца, картинки, таблицы вызывается
   функция "BrowseFunction", а если она возвращает FALSE, то
   обход прекращается, при этом BrowseParagraphs также
   возвращает FALSE.

   На обход влияют флаги обхода:
		wantSkipTableCells и
		wantSkipParagraphs
*/
	long lines=0, chars=0;
	long indexLine=0, indexChar=0;
	CED_para hObject = NULL;

	rout_br.ParagraphHandle = NULL;
	rout_br.LineHandle = NULL;

	ASSERT (hParentObject);

	// Цикл по всем объектам
	for (hObject = CED_GetFirstObject(hParentObject);
		 hObject;
		 hObject = CED_GetNextObject(hObject)
		 )
		{
		// Определить тип объекта
		if (CED_IsFrame(hObject))
			{
			// Фрейм
			gFrameHandle = hObject;

			// Начало фрейма
			gHitFrames++;
			BROWSE_FUNCTION(gFrameHandle,BROWSE_FRAME_START);

			// Обход абзацев и таблиц внутри фрейма
			if (!BrowseParagraphs(gFrameHandle,
							BrowseFunction,
							wantSkipTableCells,
							wantSkipParagraphs
				))
				return FALSE;

			// Конец фрейма
			BROWSE_FUNCTION(gFrameHandle,BROWSE_FRAME_END);
			gFrameHandle = NULL;

			}

		else if (CED_IsTable(hObject))
			{
			// Таблица
			if(gTableHandle)
				{
				DEBUG_PRINT("Skipping table inside table");
				continue;
				}

			gTableHandle = hObject;

			// Количество строк и столбцов таблицы
			EDSIZE dim = CED_GetSize(gTableHandle);
			rout_br.TableRows = dim.cy;
			rout_br.TableCols = dim.cx;

			// Количество логических ячеек
			rout_br.TableCells = CED_GetCountLogicalCell(gTableHandle);

			// Массив логических номеров ячеек
			rout_br.LogicalCells = (int32_t*)CED_GetTableOfCells(gTableHandle);

			// Начало таблицы
			rout_br.HitTables++;
			BROWSE_FUNCTION(gTableHandle,BROWSE_TABLE_START);

			// Обход ячеек таблицы
			if (!wantSkipTableCells &&
				!BrowseCells(BrowseFunction)
				)
				return FALSE;

			// Конец таблицы
			BROWSE_FUNCTION(gTableHandle,BROWSE_TABLE_END);
			gTableHandle = NULL;
			rout_br.TableRows = 0;
			rout_br.TableCols = 0;
			rout_br.TableCells = 0;
			rout_br.LogicalCells = NULL;
			}

		else if (CED_IsParagraph(hObject))
			{
			// Пропускать абзацы?
			if (wantSkipParagraphs)
				continue;

			// Абзац
			rout_br.ParagraphHandle = hObject;

			// Начало абзаца
			rout_br.HitParagraphs++;
			BROWSE_FUNCTION(rout_br.ParagraphHandle, BROWSE_PARAGRAPH_START);

			// Обход строк в абзаце
			lines = CED_GetCountLine(rout_br.ParagraphHandle);
			for (indexLine = 0; indexLine < lines; indexLine++)
				{
				rout_br.LineHandle = CED_GetLine(rout_br.ParagraphHandle,indexLine);

				// Начало строки
				ASSERT(rout_br.LineHandle);
				rout_br.HitLines++;
			    rout_br.EdLineHardBreak = CED_GetLineHardBreak(rout_br.LineHandle);
				BROWSE_FUNCTION(rout_br.LineHandle,BROWSE_LINE_START);

				// Обход символов в строке
				chars = CED_GetCountChar(rout_br.LineHandle);
				for (indexChar = 0; indexChar < chars; indexChar++)
					{
					CED_char charHandle = CED_GetChar(rout_br.LineHandle,
													indexChar);
					ASSERT(charHandle);

					if (CED_IsPicture(charHandle))
						{
						// Картинка
						// Прочесть описание картинки
						if (!PictureFromChar(charHandle))
							return FALSE;

						rout_br.HitPictures++;
						BROWSE_FUNCTION(charHandle, BROWSE_PICTURE);

						rout_br.PictureNumber = 0;
						rout_br.PictureData = 0;
						rout_br.PictureLength = 0;
						}
					else
						{
						// Обычный символ
						rout_br.HitChars++;

						// Скрытый ли символ
						rout_br.EdCharHidden =
								CED_GetCharFontAttribs(charHandle) &
								ED_HIDDEN;

						BROWSE_FUNCTION(charHandle,BROWSE_CHAR);
						}
					}

				// Конец строки
				BROWSE_FUNCTION(rout_br.LineHandle,BROWSE_LINE_END);
				rout_br.LineHandle = NULL;
				}

			// Конец абзаца
			BROWSE_FUNCTION(rout_br.ParagraphHandle, BROWSE_PARAGRAPH_END);
			rout_br.ParagraphHandle = NULL;
			}
		else
			{
			DEBUG_PRINT("Skipping fictive paragraph in ED");
			}
		}

	return TRUE;

}
//********************************************************************
Bool BrowseCells(FNROUT_BrowseFunction BrowseFunction)
{
/* Обход ячеек таблицы gTableHandle

   Для каждой ячейки вызывается функция "BrowseFunction"
   и кроме того, для обхода абзацев в ячейке
   вызывается функция BrowseParagraphs().

   Если одна из этих функций возвращает FALSE, то
   обход прекращается и BrowseCells также возвращает FALSE.
*/

	// Справочная обхода ячеек
	Byte sprav[10000];
	ASSERT(rout_br.TableCells < sizeof(sprav));
	memset(&sprav,0,sizeof(sprav));

	// Цикл по строкам таблицы
	for (rout_br.IndexTableRow = 0;
		rout_br.IndexTableRow < rout_br.TableRows;
		rout_br.IndexTableRow++
		)
		{
		// Начало строки таблицы
		gRowHandle = CED_GetTableRow(gTableHandle,rout_br.IndexTableRow);
		BROWSE_FUNCTION((Handle)rout_br.IndexTableRow, BROWSE_ROW_START);

		// Цикл по столбцам таблицы
		for (rout_br.IndexTableCol = 0;
			rout_br.IndexTableCol < rout_br.TableCols;
			rout_br.IndexTableCol++
			)
			{
			// Логический номер ячейки
			rout_br.IndexTableCell = rout_br.LogicalCells[
								rout_br.IndexTableRow * rout_br.TableCols +
								rout_br.IndexTableCol];

			// Проверить по справочной
			if( rout_br.IndexTableCell < 0 ||
				sprav[rout_br.IndexTableCell]
			  )
				{
				// В этой логической ячейке уже были
				rout_br.CellHandle = NULL;
				continue;
				}

			sprav[rout_br.IndexTableCell] = 1;

			// Начало ячейки
			rout_br.CellHandle = CED_GetLogicalCell(
							gTableHandle,
							rout_br.IndexTableCell);
			// (a row can have fewer cells than the table says: a cell
			// joined with the one above it may not be there)
			if (!rout_br.CellHandle)
				continue;

			rout_br.HitCells++;
			BROWSE_FUNCTION(rout_br.CellHandle, BROWSE_CELL_START);

			// Обход абзацев в ячейке
			if ( !BrowseParagraphs(rout_br.CellHandle,
							BrowseFunction,
							FALSE,	// wantSkipTableCells
							FALSE	// wantSkipParagraphs
				))
				return FALSE;

			// Конец ячейки
			BROWSE_FUNCTION(rout_br.CellHandle, BROWSE_CELL_END);
			rout_br.CellHandle = NULL;
			}

		// Конец строки таблицы
		BROWSE_FUNCTION((Handle)rout_br.IndexTableRow, BROWSE_ROW_END);
		gRowHandle = 0;
		}

	rout_br.IndexTableCell = 0;
	rout_br.IndexTableRow = 0;
	rout_br.IndexTableCol = 0;

	return TRUE;

}
//********************************************************************
Bool BrowseTable(FNROUT_BrowseFunction BrowseFunction)
{
// Обход таблицы.

	// Начало таблицы
	BROWSE_FUNCTION(gTableHandle,BROWSE_TABLE_START);

	// Обход ячеек таблицы
	if ( !BrowseCells(BrowseFunction) )
		return FALSE;

	// Конец таблицы
	BROWSE_FUNCTION(gTableHandle,BROWSE_TABLE_END);

	return TRUE;
}
//********************************************************************
