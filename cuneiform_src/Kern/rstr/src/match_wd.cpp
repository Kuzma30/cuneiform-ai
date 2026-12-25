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

extern uchar * letters_pidx_table;
int16_t get_cuts (cell *C, struct cut_elm *list, int16_t nmax );
int16_t recogij(cell *C, cell **org_cells, int16_t N, uchar cut_fl,
                   uchar cut_fine,int16_t inc, int16_t *roi, uchar *gvar,
                   SVERS *vers, int16_t *width );

extern uchar mwInput[];
extern B_LINES my_bases;

#define LINE_WIDTH 8000            //line length in pixels
#define LINE_HEIGHT RASTER_HEIGHT
#define MAXINT16 0x7FFF
#define MAXWORD32 0xFFFFFFFF
#define RELY 220

#define middle(C)  ( (C)->r_col -1 + (((C)->w+1)>>1) )
#define lefter(C,x)  ( middle(C) < (x) )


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
// SVERS  vers;  //versions for segment from prev to current
} GraphNode;

typedef struct tagStrRaster   //а бва бва®ЄЁ
{
  int32_t w;       //иЁаЁ­ 
  int32_t h;       //ўлб®в 
  int32_t top;     //бва®Є  «Ґў®Ј® ўҐае­ҐЈ® гЈ« 
  int32_t left;    //бв®«ЎҐж  -""-
  uchar pict[LINE_WIDTH*LINE_HEIGHT/8];  //а бва
} StrRaster;

typedef struct tagCutAdd
{
  int16_t top;
  int16_t left;
  int16_t right;
  int16_t bottom;
  int32_t nbig;
  SVERS vers; //ҐЈ® ўҐабЁЁ
} CutAdd;

static Bool make_cell_string(CSTR_rast wb, CSTR_rast we);
static void calc_bl();
static void comptorast(c_comp *cp1, StrRaster *raster);
static void inttorast( StrRaster *r, int32_t h, int32_t end, int32_t lth);
static void fict_sect(CutPoint *sec, CutAdd *sec_add, GraphNode *node, int16_t x, int16_t px);
static void close_ds(CutPoint *sec, CutAdd *sec_add, GraphNode *node, int16_t x, int16_t px);
static void cor_sect(cell *C, CutPoint *cut, int16_t left, int16_t down);
static Weight match(uchar *word);
static int32_t inc(CutPoint **cutp, int32_t i, int32_t ie, int32_t set);
static int32_t dec(CutPoint **cutp, int32_t i, int32_t ie, int32_t set);
static int32_t select_cells(int32_t il, int32_t ir, uchar cut_fl, cell **cells);
static void set_bad_vers(SVERS *c);



#define MAX_CUT_POINT LINE_WIDTH/8
static GraphNode   layer1[MAX_CUT_POINT],layer2[MAX_CUT_POINT],*cur_layer=layer1,*prev_layer=layer2;
#define vers_list (vers_pool.node)
static MatchWordPar *param;



/*
//stubs

static void  CBS_Init() {}
static void  CBS_Calc() {}
static void  letToDust(Bool exact) {}
static Bool LINDefineLines(cell *f, cell *l)  { return FALSE; }
static Bool SetBases ()   { return FALSE; }
static void StrRec(uchar *alphabet, int32_t mode) {}

int32_t match_word(CSTR_rast wb, CSTR_rast we, uchar *word, MatchWordPar *param)
//match word to line fragment from wb to we (not include)
//returns weight ( < 0, if error occur
{
  set_param(param);
  alphabet=make_alphabet(word);
  if (*alphabet==0)
    return -1;

  if (!make_cell_string(wb,we))
    return -1;

  if (!param->bases)
  {
    CBS_Init(); // init base lines
    CBS_Calc(); // calc base lines by big components
    letToDust(FALSE);
  }

  StrRec(alphabet,0);

  if (!param->bases)
  {
    Bool linOK=FALSE;
    if (LINDefineLines(cell_f(),cell_l()))
      linOK=SetBases();
    if (linOK)
    {
      letToDust(TRUE);
      StrRec(alphabet,1);
    }
  }

  if (!make_str_raster(wb,we,str_raster))
    return -1;

  if (!calc_cut_points(wb,we))
    return -1;
  return match(word);
}

static Bool make_cell_string(CSTR_rast wb, CSTR_rast we)
{
  return FALSE;
}

static void calc_bl()
{
  CBS.Init(); // init base lines
  CBS.Calc(); // calc base lines by big components
  letToDust(FALSE);
  linOK=FALSE;
  if (LINDefineLines(Cell_f(),Cell_l()))
    linOK=SetBases();
  if (linOK)
    letToDust(TRUE);
}
*/

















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
