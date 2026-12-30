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


// Text.cpp

//********************************************************************
//********************************************************************

#include <string.h>
#include "stdafx.h"
#include "rout_own.h"
#include "cpunicode.h"
#include "ligas.h"	// Теперь в HHH 01.09.2000 E.P.

thread_local static HANDLE ghInst_rout = NULL;
thread_local static CED_char gCharHandle = 0;
thread_local static struct letterEx *gAlt = NULL;

static Bool Static_MakeText(Handle hObject, long reason);
static Bool TableStub();
static Bool IncludeTable();

//********************************************************************
Bool MakeText()
{
/* Текстовые форматы.

   Таблицы выдаются в виде:
	 "<< Таблица 1: строк 1, столбцов 2, ячеек 2 >>"

   Концы строк сохраняются, если gPreserveLineBreaks = TRUE.
*/

	return BrowsePage(Static_MakeText,
				TRUE,		// wantSkipTableCells
				FALSE);		// wantSkipParagraphs

}
//********************************************************************
Bool Static_MakeText(
			Handle hObject,
			long reason	// См. enum BROWSE_REASON
			)
{
// В конце вызывается WordControl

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

		case BROWSE_LINE_END:
			// Конец строки
			if ( 0 ||
				rout_opt.Format==ROUT_FMT_SmartText ||
				( rout_opt.PreserveLineBreaks || rout_br.EdLineHardBreak)
				)
				NEW_LINE;
			break;

		case BROWSE_PARAGRAPH_END:
			// Конец абзаца
			NEW_LINE;
			break;

		case BROWSE_TABLE_START:
			// Начало таблицы

			// Включить таблицу в текст страницы
			if (rout_opt.TableTextOptions & ROUT_TABLE_TEXT_INCLUDED)
				{if (!IncludeTable()) return FALSE;}
			else
				// Обозначить место таблицы в тексте страницы
				{if (!TableStub()) return FALSE;}

			break;

		case BROWSE_TABLE_END:
			// Конец таблицы
			NEW_LINE;
			break;

		}

	// Слежение за словами и строками
	WORDS_CONTROL(reason);

	return TRUE;	// Продолжить просмотр
}
//********************************************************************
Bool NewLine()
{
// Записать конец строки

	CHECK_MEMORY(10);

	// Для модуля Words.cpp
	rout_br.CharBack = rout_mem.MemCur;

	const Byte *p = (const Byte*)gEOL;
	while(*p)
		*rout_mem.MemCur++ = *p++;

	return TRUE;
}
//********************************************************************
Bool OneChar(CED_char charHandle)
{
	// write one symbol
	CHECK_MEMORY(10);

	struct letterEx *alt = CED_GetAlternatives(charHandle);
	ASSERT(alt);

	// source symbol
	Byte c1 = alt->alternative;

	Byte c2 = rout_codes.ActiveCodeTable[c1];

	// remember for the  Words.cpp module
	gCharHandle = charHandle;
	gAlt = alt;
	rout_br.CharCode = c1;
	rout_br.CharBack = rout_mem.MemCur;

	// Пробелы, вставленные для выравнивания SmartText,
	// имеют оценку 253; их следует пропускать
	// для всех остальных форматов
	if (c1 == ' ' && alt->probability == 253 &&
		rout_opt.Format != ROUT_FMT_SmartText
	    )
		return TRUE;

	// Специальные случаи перекодировки
	switch(c1)
		{
		// unknows symbol
		case bad_char:
			c2 = rout_opt.BadChar;
			break;

		case 0x97:
			//  long dash -> double hyphen
			// except SmartText и HTML
			// 29.02.2000
			if (rout_opt.Format == ROUT_FMT_HTML || rout_opt.Format == ROUT_FMT_HOCR || rout_opt.ActiveCode==ROUT_CODE_UTF8)
				{
				// there is long dash in html and unicode
				c2 = c1;
				}
			else
				{
				c2 = '-';
				if (rout_opt.Format != ROUT_FMT_SmartText)
					*rout_mem.MemCur++ = '-';
				}
			break;

		// Угловые скобки в HTML заменяются на круглые
		case '<':
		case '>':
			if (rout_opt.Format == ROUT_FMT_HTML || rout_opt.Format == ROUT_FMT_HOCR) {
				*rout_mem.MemCur++ = '&';
				*rout_mem.MemCur++ = (c1 == '<' ? 'l' : 'g');
				*rout_mem.MemCur++ = 't';
				*rout_mem.MemCur++ = ';';
				return TRUE;
			}
			break;

		case '&':
                        if(rout_opt.Format == ROUT_FMT_HTML || rout_opt.Format == ROUT_FMT_HOCR) {
                            *rout_mem.MemCur++ = '&';
                            *rout_mem.MemCur++ = 'a';
                            *rout_mem.MemCur++ = 'm';
                            *rout_mem.MemCur++ = 'p';
                            *rout_mem.MemCur++ = ';';
                            return TRUE;
                        }
                        break;

		// Дифтонг oe / OE
		case oe_deaf_sound:
			// only the western languages' code is oe (0xAA and 0xAC are S
			// cedilla and the not sign in cp1250, R cedilla in cp1257, ...);
			// UTF-8 has the ligature, ANSI only for French
			if( GetCodePage() == 1252 &&
				rout_opt.ActiveCode != ROUT_CODE_UTF8 &&
				!(rout_opt.Language==PUMA_LANG_FRENCH &&
				  rout_opt.ActiveCode==ROUT_CODE_ANSI &&
				  rout_opt.Format != ROUT_FMT_HTML && rout_opt.Format != ROUT_FMT_HOCR)
				)
				{
				*rout_mem.MemCur++ = 'o';
				c2='e';
				}
			break;

		case OE_cap_deaf_sound:
			// only the western languages' code is oe (0xAA and 0xAC are S
			// cedilla and the not sign in cp1250, R cedilla in cp1257, ...);
			// UTF-8 has the ligature, ANSI only for French
			if( GetCodePage() == 1252 &&
				rout_opt.ActiveCode != ROUT_CODE_UTF8 &&
				!(rout_opt.Language==PUMA_LANG_FRENCH &&
				  rout_opt.ActiveCode==ROUT_CODE_ANSI &&
				  rout_opt.Format != ROUT_FMT_HTML && rout_opt.Format != ROUT_FMT_HOCR)
				)
				{
				*rout_mem.MemCur++ = 'O';
				c2='E';
				}
			break;

		//	0xA9 © -> (C),
		//	0xAE ® -> (R)
		case  0xA9:  case  0xAE:
		    if(rout_opt.ActiveCode == ROUT_CODE_UTF8)
		        break;

			if( rout_opt.ActiveCode==ROUT_CODE_ASCII ||
				rout_opt.ActiveCode==ROUT_CODE_ISO
			  )
				*rout_mem.MemCur++ = '(';

			*rout_mem.MemCur++ = c2;

			if( rout_opt.ActiveCode==ROUT_CODE_ASCII ||
				rout_opt.ActiveCode==ROUT_CODE_ISO
			  )
				*rout_mem.MemCur++ = ')';

			return TRUE;

		// 0x99 ™ -> (TM) except ANSI and UTF8
		case  0x99:
            if( rout_opt.ActiveCode!=ROUT_CODE_ANSI && rout_opt.ActiveCode!=ROUT_CODE_UTF8)
				{
				*rout_mem.MemCur++ = '(';
				*rout_mem.MemCur++ = c2;	// 'T'
				*rout_mem.MemCur++ = 'M';
				*rout_mem.MemCur++ = ')';
				return TRUE;
				}

			break;

		}	// switch(c1)
		if(rout_opt.ActiveCode!=ROUT_CODE_UTF8){
				*rout_mem.MemCur++ = c2;
		}
		else {
			std::string utf;
			AppendUtf8(utf, RoutUnicode((unsigned char)c2));
			for (char b : utf)
				*rout_mem.MemCur++ = b;
		}
	return TRUE;
}
//********************************************************************
Bool PutString(char *s)
{
// Запись строки в ответ.
// Желательно избегать концов строк, для этого
// рекомендуется использовать NEW_LINE

        ulong lth = strlen(s);

	if ( !lth )
		return TRUE;

	CHECK_MEMORY(lth+10);	// С запасом

	strcpy((char*)rout_mem.MemCur,s);
	rout_mem.MemCur += lth;
	return TRUE;
}
//********************************************************************
Bool PutSpaces(long lth)
{
// Запись пробелов в ответ.

	if ( lth <= 0 )
		return TRUE;

	CHECK_MEMORY(lth+10);	// С запасом

	memset (rout_mem.MemCur,' ', lth);
	rout_mem.MemCur += lth;
	return TRUE;
}
//********************************************************************
static Bool TableStub()
{
// Обозначение таблицы в тексте страницы

// Слова "Таблица", "Строк:", "Столбцов:", "Ячеек:"
char word1[40]="", word2[40]="", word3[40]="", word4[40]="";

	LoadString((HINSTANCE)ghInst_rout,
		IDS_MODULE_TEXT_Table,word1,sizeof(word1));
	LoadString((HINSTANCE)ghInst_rout,
		IDS_MODULE_TEXT_Rows,word2,sizeof(word2));
	LoadString((HINSTANCE)ghInst_rout,
		IDS_MODULE_TEXT_Cols,word3,sizeof(word3));
	LoadString((HINSTANCE)ghInst_rout,
		IDS_MODULE_TEXT_Cells,word4,sizeof(word4));

	char buf[1000] = "";
	sprintf(buf,
			"<< %s %ld: %s %ld, %s %ld, %s %ld >>",
			word1, rout_br.HitTables,
			word2, rout_br.TableRows,
			word3, rout_br.TableCols,
			word4, rout_br.TableCells);

	PUT_STRING(buf);
	NEW_LINE;
	return TRUE;
}
//********************************************************************
static Bool IncludeTable()
{
/*
	Включить таблицу в текст страницы

*/

	// Сохранить начало памяти
	Byte *saveMemStart = rout_mem.MemStart;

	// Начало оставшейся свободной памяти
	rout_mem.MemStart = rout_mem.MemCur;

	// Обнулить свободную память
	memset(rout_mem.MemStart,0,rout_mem.MemEnd - rout_mem.MemStart);

	// Вызвать табличный текст
	Bool good = MakeTableText();

	// Восстановить начало памяти
	rout_mem.MemStart = saveMemStart;

	return good;
}
//********************************************************************
