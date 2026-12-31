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

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "struct.h"
#include "ligas.h"
#include "func.h"
#include "cut_glue.h"
#include "match_wd.h"
#include "rstr.h"
#include "wrgb.h"
#include "minmax.h"

thread_local extern uchar * letters_pidx_table;
int16_t get_cuts (cell *C, struct cut_elm *list, int16_t nmax );
int16_t recogij(cell *C, cell **org_cells, int16_t N, uchar cut_fl,
                   uchar cut_fine,int16_t inc, int16_t *roi, uchar *gvar,
                   SVERS *vers, int16_t *width );

extern uchar mwInput[];

constexpr auto LINE_WIDTH = 8000; //line length in pixels
constexpr auto LINE_HEIGHT = RASTER_HEIGHT;
#define MAXINT16 0x7FFF

#define lefter(C,x)  ( cell_middle(C) < (x) )


//cut point - graph node in dynamic matching
typedef struct tagCutPoint
{
  uint16_t    x;  //position
  uchar    dh;  //cut lehgth
  uchar     h;  //cut begin from raster bottom
  uchar   var;  //cut point type
  uchar     n;  //number of components
  uchar   flg;  //for any purpose
} CutPoint;

typedef struct tagGraphNode
{
  uint16_t   prev;  //previous node in this path
  Weight weight;   //accrued weight to current node
  uint32_t  monitors; //rates of monitoring letters
} GraphNode;

typedef struct tagStrRaster   //растр строки
{
  int32_t w;       //ширина
  int32_t h;       //высота
  int32_t top;     //строка левого верхнего угла
  int32_t left;    //столбец  -""-
  uchar pict[LINE_WIDTH*LINE_HEIGHT/8];  //а бва
} StrRaster;

typedef struct tagCutAdd
{
  int16_t top;
  int16_t left;
  int16_t right;
  int16_t bottom;
  int32_t nbig;
  SVERS vers; //его версии
} CutAdd;




#define vers_list (vers_pool.node)



















#undef CutAdd



















#ifdef MATCH_WORD

void myCharToOem(uchar ansi[], uchar ascii[]);

void test_match_cell_word(B_LINES *my_bases, int16_t cut_width)
{
  uchar *e,*b,msg[36];
  int16_t col1=-10000,col2=-10000;
  Weight match;
  int32_t m,n;
  cell *wb=cell_f()->next,*we;
  MatchWordPar  param;
  char wascii[80];
  uint32_t mon;

  strcpy(mwInput,"");
  if (strlen(mwInput)==0)
    return;

  b=mwInput;
  e=strchr(mwInput,' ');
  if (!e)
    return;
  *e=0;
  col1=atoi(b);

  b=e+1;
  e=strchr(b,' ');
  if (!e)
    return;
  *e=0;
  col2=atoi(b);

  b=e+1;
  e=strchr(b,' ');
  if (!e)
    return;
  *e=0;
  mon=atoi(b);

  b=e+1;
  b += strspn(b," ");
  if (*b==0)
    return;

  e=strchr(b,' ');
  if (e)  *e=0;

  for ( ; wb->next; wb=wb->next)
    if (col1==wb->col)  break;

  we=wb;
  for ( ; we && we->next; we=we->next)
    if (col2==we->col)  break;

  if (!we->next)
    return;

  param.bases=my_bases;
  param.cut_width=cut_width;
  param.monitors=mon;

  myCharToOem(b,wascii);
  match=match_cell_word(wb,we->next,wascii,&param);
  m=match.meas; n=match.nlet;
  sprintf(msg,"end match %s %d: %d %d: %d %d: %d\n",wascii,
          n>>16,m>>16,(n>>8)&0xFF,(m>>8)&0xFF,n&0xFF,m&0xFF);
  glsnap('a',cell_f()->next,msg);
}

#endif
