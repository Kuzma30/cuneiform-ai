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


// TableText.cpp

//********************************************************************
//********************************************************************

#include <string.h>
#include "stdafx.h"
#include "rout_own.h"

thread_local static LINE_TEXT *gEndLineText = NULL;
thread_local static CELL_TEXT *gTableText = NULL;
thread_local static CELL_TEXT *gCellText = NULL;
thread_local static long *gTableRowTops = NULL;
thread_local static long *gTableRowBottoms = NULL;
thread_local static long gTableTextHeight = 0;
thread_local static long gTableTextWidth = 0;
thread_local static long *gTableColLefts = NULL;
thread_local static long *gTableColRights = NULL;
thread_local static long gXpos = 0;
thread_local static long gYpos = 0;

static Bool Static_TableText_Prepare(Handle hObject, long reason);
static Bool LineEnd();
static Bool TableText_Columns();
static Bool TableText_CellWidths();
static long BottomRow();
static long RightmostCol();
static Bool SearchTable(long fromCol);
static Bool CellRight();
static Bool FirstCell();
static Bool NextLevel();
static Bool TableText_Finish(long reason);
static Bool EmptyColumns(long fromCol,long toCol);
static Bool AfterColumn(long col);

//********************************************************************
Bool MakeTableText()
{
/*
	Формат TableText.

	Обрабатывается одна таблица.
	Концы строк сохраняются, если gPreserveLineBreaks = TRUE.

    Сначала формируется построчное представление таблицы на правой
	половине памяти при помощи функции TableText_Prepare().

	Затем дополнительно рассчитываются координаты колонок текста
	при помощи функции TableText_Columns().

	Для финальной сборки табличного текста используется
	левая половина памяти.

*/

	// Выложить таблицу построчно
	if ( !TableText_Prepare() )
		return FALSE;

	// Рассчитать координаты колонок таблицы
	// с учетом интервалов и разделителей
	if ( !TableText_Columns() )
		return FALSE;

	// Рассчитать ширины ячеек с учетом охваченных колонок
	if ( !TableText_CellWidths() )
		return FALSE;

	// Сохранить конец памяти
	Byte *saveMemEnd = rout_mem.MemEnd;

	// Конец оставшейся свободной памяти,
	// предусмотреть бампер на конце
	rout_mem.MemEnd = (Byte*)rout_br.BegLineText - rout_mem.BumperSize;

	// Текущий указатель в памяти
	rout_mem.MemCur = rout_mem.MemStart;

	// Финальная сборка табличного текста
	Bool good = BrowseTableText(TableText_Finish);

	// Восстановить конец памяти
	rout_mem.MemEnd = saveMemEnd;

	// Удалить построчное представление
	TableText_Delete();

	return good;
}
//********************************************************************
Bool TableText_Prepare()
{
/*
	Выложить таблицу построчно.
	Применяется для всех табличных форматов.

	Обрабатывается одна таблица.
	Концы строк сохраняются, если gPreserveLineBreaks = TRUE.

	Массивы размещаются на правой половине памяти.
	Первым размещается массив дескрипторов строк текста
	gBegLineText, он и служит концом доступной памяти
	для последуюших действий.

	В процессе выкладывания текстового представления таблицы
	рассчитываются некоторые характеристики строк и колонок
	таблицы.

	Для строк таблицы вычисляются:
		gTableRowTops - массив верхних координат строк таблицы
		gTableRowBottoms - массив нижних координат строк таблицы

	Оба массива измеряются количеством текстовых строк от верха
	таблицы.

		Замечание 1: предполагается, что "лишних" строк и колонок
		в таблице нет, то есть:

			1) каждая строка таблицы является верхней строкой
			   для некоторой логической ячейки и нижней строкой для
			   некоторой (быть может отличной) логической ячейки.

			2) каждая колонка таблицы является левой колонкой
			   для некоторой логической ячейки и правой колонкой для
			   некоторой (быть может отличной) логической ячейки.

		Замечание 2: в процессе обхода таблицы нижняя координата
		строки может определиться прежде, чем верхняя координата.
		Это объясняется тем, что:

			1)обход совершается в порядке перечисления
			  логических ячеек таблицы и

			2)одна ячейка может простираться сверху вниз
			  на несколько строк таблицы.

		Замечание 3: массивы
			gTableColLefts - массив левых координат колонок таблицы
		  и gTableColRights - массив правых координат колонок таблицы

		 - только аллоцируются, но не заполняются.
		 Это вызвано тем, что:

			1) Для расчета колонок порядок обхода таблицы должен
			   отличаться (не по строкам таблицы, а по колонкам);

			2) Координаты колонок нужны только для формата TableText;

			3) Для расчета координат колонок имеется специальная
			   функция TableText_Columns().

	Для колонок таблицы вычисляется:
		gTableColWidths - массив "ширин колонок" таблицы.

	Ширина колонки таблицы вычисляется как максимум ширины ячеек,
	начинающихся в данной колонке таблицы.

*/

#define USE_MEMORY(a)\
			{lth = (a);\
			CHECK_MEMORY(lth);\
			memset(rout_mem.MemCur,0,lth);\
			rout_mem.MemCur+=lth;}

	long lth = 0;

	// Середина свободной памяти, округленная до 8
        rout_mem.MemCur = (Byte*)((((uintptr_t)rout_mem.MemStart + (uintptr_t)rout_mem.MemEnd) >>4) <<3);

	// Массив дескрипторов строк текста
	rout_br.BegLineText = (LINE_TEXT*)rout_mem.MemCur;
	USE_MEMORY(rout_opt.MaxTextLinesInOneTable*sizeof(rout_br.BegLineText[0]));
	gEndLineText = (LINE_TEXT*)rout_mem.MemCur;
	rout_br.CurLineText = rout_br.BegLineText;

	// Массив верхних координат строк таблицы
	gTableRowTops = (long*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableRows * sizeof(gTableRowTops[0]));

	// Массив нижних координат строк таблицы
	gTableRowBottoms = (long*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableRows * sizeof(gTableRowBottoms[0]));

	// Массив "ширин" колонок таблицы
	rout_br.TableColWidths = (long*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableCols * sizeof(rout_br.TableColWidths[0]));

	// Массив левых координат колонок таблицы
	gTableColLefts = (long*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableCols * sizeof(gTableColLefts[0]));

	// Массив правых координат колонок таблицы
	gTableColRights = (long*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableCols * sizeof(gTableColRights[0]));

	// Массив дескрипторов ячеек
	gTableText = (CELL_TEXT*)rout_mem.MemCur;
	USE_MEMORY(rout_br.TableCells * sizeof(gTableText[0]));

	// Текущие объекты на всех уровнях
	rout_br.CellHandle = NULL;
	rout_br.ParagraphHandle = NULL;
	rout_br.LineHandle = NULL;

	// Счетчики найденных объектов
	rout_br.HitCells = 0;
	rout_br.HitParagraphs = 0;
	rout_br.HitLines = 0;

	rout_br.HitChars = 0;
	rout_br.HitPictures = 0;

	// Дескриптор ячейки
	gCellText = NULL;

	// Высота таблицы
	gTableTextHeight = 0;

	// Ширина таблицы
	gTableTextWidth = 0;

	// Просмотр ячеек таблицы
	if ( !BrowseTable(Static_TableText_Prepare) )
		return FALSE;

	return TRUE;

}
//********************************************************************
Bool TableText_Delete()
{
// Удалить построчное представление

// Удалить временные массивы, созданные
// в функции TableText_Prepare().
	rout_br.BegLineText = NULL;
	gEndLineText = NULL;
	rout_br.CurLineText = NULL;

	gTableRowTops = NULL;
	gTableRowBottoms = NULL;
	rout_br.TableColWidths = NULL;
	gTableColLefts = NULL;
	gTableColRights = NULL;
	gTableText = NULL;

	gCellText = NULL;

	return TRUE;
}
//********************************************************************
Bool Static_TableText_Prepare(
			Handle hObject,
			long reason	// См. enum BROWSE_REASON
			)
{
// В конце вызывается WordControl

	long *pl = 0;

	switch(reason)
		{
		case BROWSE_CHAR:
			// Символ
			// Установить язык
			{
			long lang = CED_GetCharFontLang(static_cast<CED_char>(hObject));
			if (lang != rout_opt.Language)
				SetLanguage(lang);
			}

			// Записать символ
			ONE_CHAR(static_cast<CED_char>(hObject));
			break;

		case BROWSE_PARAGRAPH_START:
			// Начало абзаца

			if (!rout_opt.PreserveLineBreaks
				&& gCellText->lines	// 21.03.2000
			   )
				{
				// Занести адрес строки в дескриптор строки
				rout_br.CurLineText->text = rout_mem.MemCur;

				// Количество строк в ячейке
				gCellText->lines++;
				}

			break;

		case BROWSE_LINE_START:
			// Начало строки текста

			if ( (rout_opt.PreserveLineBreaks || rout_br.EdLineHardBreak ||
				 !gCellText->lines			// 21.03.2000
				 )
				 && !rout_br.CurLineText->text		// 21.03.2000
			   )
				{
				// Занести адрес строки в дескриптор строки
				rout_br.CurLineText->text = rout_mem.MemCur;

				// Количество строк в ячейке
				gCellText->lines++;
				}

			break;

		case BROWSE_PARAGRAPH_END:
			// Конец абзаца
			if (rout_br.CurLineText->text)	// 21.02.2000
				LineEnd();
			break;

		case BROWSE_LINE_END:
			// Конец строки текста
			if (rout_opt.PreserveLineBreaks || rout_br.EdLineHardBreak)
				LineEnd();
			break;

		case BROWSE_CELL_START:
			// Начало ячейки таблицы

			// Дескриптор ячейки
			gCellText = &gTableText[rout_br.IndexTableCell];

			// Занести адрес свободного дескриптора строки
			gCellText->line = rout_br.CurLineText;

			// Занести строку и колонку таблицы
			gCellText->row = rout_br.IndexTableRow;
			gCellText->col = rout_br.IndexTableCol;
			break;

		case BROWSE_CELL_END:
			// Конец ячейки таблицы

			// Ширина колонки таблицы
			pl = &rout_br.TableColWidths[rout_br.IndexTableCol];
			*pl = MAX(*pl,gCellText->width);

			// Координата низа строки таблицы для строки таблицы,
			// в которой заканчивается текущая ячейка
			pl = &gTableRowBottoms[BottomRow()];
			*pl = MAX(*pl,
					gTableRowTops[rout_br.IndexTableRow] +
						gCellText->lines);

			gCellText = NULL;
			break;

		case BROWSE_ROW_START:
			// Начало строки таблицы

			if ( rout_br.IndexTableRow > 0 )
				{
				// Координата верха строки таблицы
				// по предыдущей строке таблицы
				gTableRowTops[rout_br.IndexTableRow] =
					gTableRowBottoms[rout_br.IndexTableRow - 1] +
						rout_opt.TableTextIntervalBetweenCellsYY;
				}
			break;

		case BROWSE_TABLE_END:
			// Конец таблицы

			// Высота таблицы по последней строке
			gTableTextHeight = gTableRowBottoms[rout_br.TableRows - 1];

			break;
		}

	// Слежение за словами и строками
	WORDS_CONTROL(reason);

	return TRUE;	// Продолжить просмотр
}
//********************************************************************
static Bool LineEnd()
{
// Конец строки текста

	ASSERT(rout_br.CurLineText->text);

	// Длина строки текста
	long lth = rout_mem.MemCur - rout_br.CurLineText->text;

	rout_br.CurLineText->ltext = lth;

	// Ширина ячейки
	long *pl = &gCellText->width;
	*pl = MAX(*pl,lth);

	// Дописать ноль на конце строки текста
	*rout_mem.MemCur++ = 0;

	// Свободный элемент в массиве дескрипторов строк
	rout_br.CurLineText++;

	if (rout_br.CurLineText >= gEndLineText)
		{
		NO_MEMORY;
		return FALSE;
		}

	return TRUE;
}
//********************************************************************
static Bool TableText_Columns()
{
/*
	Рассчитать координаты колонок таблицы:
		gTableColLefts - массив левых координат колонок таблицы
		gTableColRights - массив правых координат колонок таблицы

	Для расчета колонок совершается обход дескрипторов ячеек
	таблицы по колонкам и по строкам таблицы.

	Дескрипторы ячеек должны быть созданы предварительно
	с помощью функции TableText_Prepare().
*/

	// Справочная обхода ячеек
	Byte sprav[10000];
	ASSERT(rout_br.TableCells < sizeof(sprav));
	memset(&sprav,0,sizeof(sprav));

	// Цикл по колонкам таблицы
	for (rout_br.IndexTableCol = 0;
		rout_br.IndexTableCol < rout_br.TableCols;
		rout_br.IndexTableCol++
		)
		{
		// Начало колонки таблицы
		if ( rout_br.IndexTableCol > 0 )
			{
			// Интервал между колонками
			gTableColLefts[rout_br.IndexTableCol] =
				gTableColRights[rout_br.IndexTableCol-1] +
					rout_opt.TableTextIntervalBetweenCellsXX;

			// Разделитель между колонками
			if (rout_opt.TableTextSeparators[1])
				gTableColLefts[rout_br.IndexTableCol]++;
			}
		else
			{
			// Смещение первой колонки от начала строки
			gTableColLefts[0] = rout_opt.TableTextLeftIndent;

			// Разделитель перед первой колонкой
			if (rout_opt.TableTextSeparators[0])
				gTableColLefts[0]++;
			}

		// Цикл по строкам таблицы
		for (rout_br.IndexTableRow = 0;
			rout_br.IndexTableRow < rout_br.TableRows;
			rout_br.IndexTableRow++
			)
			{
			// Логический номер ячейки
			rout_br.IndexTableCell = rout_br.LogicalCells[
								rout_br.IndexTableRow * rout_br.TableCols +
								rout_br.IndexTableCol];

			// Проверить по справочной
			if(sprav[rout_br.IndexTableCell])
				continue;	// В этой логической ячейке уже были

			sprav[rout_br.IndexTableCell] = 1;

			// Дескриптор ячейки
			gCellText = &gTableText[rout_br.IndexTableCell];

			// Координата правой границы колонки таблицы
			// для самой правой колонки таблицы,
			// в которой заканчивается текущая ячейка
			long *pl = &gTableColRights[RightmostCol()];
			*pl = MAX(*pl,
					gTableColLefts[rout_br.IndexTableCol] +
						gCellText->width);

			} // Конец строки таблицы
		} // Конец колонки таблицы

	// Ширина таблицы по последней колонке
	gTableTextWidth = gTableColRights[rout_br.TableCols - 1];

	gCellText = NULL;
	rout_br.IndexTableCell = 0;
	rout_br.IndexTableRow = 0;
	rout_br.IndexTableCol = 0;

	return TRUE;
}
//********************************************************************
static Bool TableText_CellWidths()
{
// Рассчитать ширины ячеек с учетом охваченных колонок

	// Цикл по ячейкам таблицы
	for (rout_br.IndexTableCell = 0;
		rout_br.IndexTableCell < rout_br.TableCells;
		rout_br.IndexTableCell++
		)
		{
		gCellText = &gTableText[rout_br.IndexTableCell];
		rout_br.IndexTableRow = gCellText->row;
		rout_br.IndexTableCol = gCellText->col;

		// Правая охваченная колонка
		long col2 = RightmostCol();

		// Ширина ячейки с учетом охваченных колонок
		long w = gTableColRights[col2] -
				 gTableColLefts[rout_br.IndexTableCol];


		ASSERT(gCellText->width <=w);
		gCellText->width = w;
		}


	return TRUE;
}
//********************************************************************
Bool BrowseTableText(
			FNROUT_BrowseTableTextFunction
				BrowseTableTextFunction
			)
{
/*
	Обход построчного представления таблицы,
	сформированного функцией TableText_Prepare.

	Для каждой строки текста вызывается заданная функция
	BrowseTableTextFunction(), при этом

		gCurLineText - дескриптор строки текста,
		gCellText - дескриптор ячейки,
		gIndexTableCell - номер ячейки,
		gIndexTableRow - номер строки таблицы,
		gIndexTableCol - номер столбца таблицы,
		gYpos - текущая Y-координата (расчетное количество
			    строк текста от верха таблицы)
		gXpos - левая координата текста колонки (расчетное
			    смещение от левого края таблицы)

	Порядок обхода - по уровням текста сверху вниз. На каждом
	уровне делается срез таблицы слева направо.

*/
#define BROWSE_TABLE_TEXT_FUNCTION(a)\
	{if (!BrowseTableTextFunction(a)) return FALSE;}

	Bool empty_line = FALSE;

	rout_br.CurLineText = NULL;
	gCellText = NULL;
	rout_br.IndexTableCell = 0;
	rout_br.IndexTableRow = 0;
	rout_br.IndexTableCol = 0;
	gYpos = 0;
	gXpos = 0;

	// Начало таблицы
	BROWSE_TABLE_TEXT_FUNCTION(BROWSE_TABLE_TEXT_TABLE_START);

	// Первая ячейка, в которой есть текст
	if ( FirstCell() )
		{
	// Цикл по уровням текста сверху вниз.
		do
			{
			// Начало уровня
			BROWSE_TABLE_TEXT_FUNCTION(BROWSE_TABLE_TEXT_RECORD_START);

			// Просмотр уровня слева направо
			if (!empty_line) do
				{
				// Выбрать в ячейке строку текста нужного уровня
				long line = gYpos - gTableRowTops[rout_br.IndexTableRow];

				if ( line >= 0 && line < gCellText->lines)
					{
					// Дескриптор строки текста
					rout_br.CurLineText = &gCellText->line[line];

					// Обработка строки текста
					BROWSE_TABLE_TEXT_FUNCTION(BROWSE_TABLE_TEXT_STRING);
					}
				else
					{
//					ASSERT ( line >= 0 && line < gCellText->lines);
					}

				rout_br.CurLineText = NULL;

				// Переход к самой левой ячейке справа от
				// текущей ячейки на том же уровне текста
				} while ( CellRight() );

			// Конец уровня
			BROWSE_TABLE_TEXT_FUNCTION(BROWSE_TABLE_TEXT_RECORD_END);

			// Переход к самой левой ячейке
			// на следующем уровне текста
			empty_line = !NextLevel();

			} while ( gYpos < gTableTextHeight );

		}

	// Конец таблицы
	BROWSE_TABLE_TEXT_FUNCTION(BROWSE_TABLE_TEXT_TABLE_END);

	return TRUE;
}
//********************************************************************
static long BottomRow()
{
// Определить номер самой нижней строки таблицы,
// которую занимает текущая ячейка

	long row = rout_br.IndexTableRow,
		 col = rout_br.IndexTableCol;

	while( row < rout_br.TableRows &&
			rout_br.IndexTableCell == rout_br.LogicalCells[
							rout_br.TableCols * row + col]
		 )
		row++;

	return row-1;
}
//********************************************************************
static long RightmostCol()
{
// Определить номер самой правой колонки таблицы,
// которую занимает текущая ячейка

	long row = rout_br.IndexTableRow,
		 col = rout_br.IndexTableCol;

	while( col < rout_br.TableCols &&
			rout_br.IndexTableCell == rout_br.LogicalCells[
							rout_br.TableCols * row + col]
		 )
		col++;

	return col-1;
}
//********************************************************************
static Bool SearchTable(
			long fromCol	// Левая колонка области поиска
			)
{
/*
	Поиск самой левой ячейки начиная от заданной колонки,
	содержащей текст на текущем уровне текста gYpos.

	Применяется для обхода построчного представления таблицы
	при помощи функции BrowseTableText().

	На входе и на выходе:
		gYpos - текущий уровень текста (не меняется),
		gXpos - устанавливается,
		gIndexTableCell - номер ячейки,
		gIndexTableRow - номер строки таблицы,
		gIndexTableCol - номер столбца таблицы,
		gCellText - дескриптор ячейки.

   		Замечание: между ячейками могут быть рассчитаны интервалы,
		а некоторые ячейки могут не содержать текста.

  	Использую монотонность возрастания левых координат
	колонок таблицы и верхних координат строк таблицы.

	Возвращает FALSE, если ячейка не найдена, при этом
	текущая ячейка не меняется.

*/

	long bestCol = LONG_MAX, bestCell = -1;

	// Просмотреть все строки таблицы от верха таблицы
	// до строки, начинающейся ниже заданного уровня
	for (long row = 0; row < rout_br.TableRows; row++ )
		{
		// Стоит ли искать в этой строке
		if (gYpos > gTableRowBottoms[row])
			 continue;

		// Стоит ли искать дальше вниз
		if (gYpos < gTableRowTops[row])
			 break;

		// Искать справа от начальной колонки
		// до первого кандидата
		for (long col = fromCol; col < rout_br.TableCols; col++)
			{
			// Ячейка-кандидат
			long cell = rout_br.LogicalCells[rout_br.TableCols * row + col];

			// Диапазон уровней текста в ячейке
			if (gYpos >= gTableRowTops[row] &&
				gYpos < gTableRowTops[row] + gTableText[cell].lines
				)
				{
				// Сравнить с лучшим кандидатом
				if ( bestCol > col )
					{
					bestCol = col;
					bestCell = cell;
					}

				break;	// Перейти к следующей строке таблицы
				}
			}
		}

	// Ни одного кандидата нет
	if ( bestCell == -1)
		return FALSE;

	// Выдать ответ
	rout_br.IndexTableCell = bestCell;
	gCellText = &gTableText[bestCell];
	rout_br.IndexTableRow = gCellText->row;
	rout_br.IndexTableCol =  gCellText->col;
	gXpos = gTableColLefts[rout_br.IndexTableCol];
	return TRUE;

}
//********************************************************************
static Bool CellRight()
{
/*
	Переход к ячейке справа от текущей ячейки
	на том же уровне текста.

	Применяется для обхода построчного представления таблицы
	при помощи функции BrowseTableText().

	Возвращает FALSE, если ячейка не найдена, при этом
	текущая ячейка не меняется.

*/

	// Колонка справа от исходной ячейки
	long fromCol = RightmostCol() + 1;
	if ( fromCol >= rout_br.TableCols )
		return FALSE;

	// Искать справа на том же уровне текста
	return SearchTable(fromCol);

}
//********************************************************************
static Bool FirstCell()
{
/*
	Найти первую ячейку таблицы, в которой есть текст
	на текущем уровне.

	Применяется для обхода построчного представления таблицы
	при помощи функции BrowseTableText().

	Возвращает FALSE, если ячейка не найдена.

*/

	// Искать от левого края таблицы на новом уровне текста
	return SearchTable(0);

}
//********************************************************************
static Bool NextLevel()
{
/*
	Переход к самой левой ячейке на следующем уровне текста.

	Применяется для обхода построчного представления таблицы
	при помощи функции BrowseTableText().

	Возвращает FALSE, если ячейка не найдена, при этом
	текущая ячейка не меняется.

*/

	// Нарастить уровень текста
	gYpos++;
	if ( gYpos >= gTableTextHeight )
		return FALSE;

	// Искать от левого края таблицы на новом уровне текста
	return SearchTable(0);

}
//********************************************************************
static Bool TableText_Finish(
			long reason // См. enum BROWSE_TABLE_TEXT_REASON
			)
{
/*
	Выкладывание строк текста в процессе обхода построчного
	представления таблицы с помощью функции BrowseTableText().

	На входе:

		gCurLineText - дескриптор строки текста,
		gCellText - дескриптор ячейки,
		gIndexTableCell - номер ячейки,
		gIndexTableRow - номер строки таблицы,
		gIndexTableCol - номер столбца таблицы,
		gYpos - текущая Y-координата (расчетное количество
			    строк текста от верха таблицы)
		gXpos - левая координата текста колонки (расчетное
			    смещение от левого края таблицы)


*/

	// Номер строки текста и колонки таблицы (static)
	thread_local static long line, col;

	switch(reason)
		{
		case BROWSE_TABLE_TEXT_TABLE_START:
			// Начало таблицы
			line = 0;
			break;

		case BROWSE_TABLE_TEXT_TABLE_END:
			// Конец таблицы
			break;

		case BROWSE_TABLE_TEXT_RECORD_START:
			// Начало уровня текста
			col = -1;

			// Вставить пустые строки до заданного уровня
			while ( line < gYpos )
				{
				NEW_LINE;
				line++;
				}

			// Вставить пробелы и разделитель
			// перед первой колонкой
			PUT_SPACES(rout_opt.TableTextLeftIndent);

			if (rout_opt.TableTextSeparators[0])
				*rout_mem.MemCur++ = rout_opt.TableTextSeparators[0];

			break;


		case BROWSE_TABLE_TEXT_RECORD_END:
			// Конец уровня текста

			// Вставить пустые колонки
			if (!EmptyColumns(col+1,rout_br.TableCols-1))
				return FALSE;

			NEW_LINE;
			line++;
			break;

		case BROWSE_TABLE_TEXT_STRING:
			// Строка текста

			// Вставить пустые колонки
			if (!EmptyColumns(col+1,rout_br.IndexTableCol-1))
				return FALSE;

			// Правая охваченная колонка
			col = RightmostCol();

			// Выложить строку текста
			PUT_STRING(rout_br.CurLineText->text);

			// Добавить пробелов до ширины ячейки,
			// с учетом всех охваченных ячейкой колонок
			// и интервалов между ними
			if ( rout_opt.TableTextOptions & ROUT_TABLE_TEXT_ALIGN_COLUMNS )
				PUT_SPACES( gCellText->width -
							rout_br.CurLineText->ltext +
							rout_opt.TableTextIntervalBetweenCellsXX
							);

			// Разделитель после колонки
			if(!AfterColumn(col))
				return FALSE;

			break;
		}

	return TRUE;
}
//********************************************************************
static Bool EmptyColumns(
		long fromCol,	// Первая пустая колонка
		long toCol		// Последняя пустая колонка
		)
{
// Вставить пустые колонки
for(long col = fromCol; col <= toCol; col++)
	{
	// Заполнение пустой колонки пробелами
	// и интервал после колонки
	if ( rout_opt.TableTextOptions & ROUT_TABLE_TEXT_ALIGN_COLUMNS )
		PUT_SPACES(gTableColRights[col] - gTableColLefts[col] +
				   rout_opt.TableTextIntervalBetweenCellsXX);

	// Разделитель после колонки
	if(!AfterColumn(col))
		return FALSE;

	}

	return TRUE;
}
//********************************************************************
static Bool AfterColumn(long col)
{
// Разделитель после колонки
	char sep = 0;

	if(col < rout_br.TableCols-1)
		// Разделитель между колонками
		sep = rout_opt.TableTextSeparators[1];
	else
		// Разделитель после последней колонки
		sep = rout_opt.TableTextSeparators[2];

	if (sep)
		*rout_mem.MemCur++ = sep;

	return TRUE;
}
//********************************************************************
