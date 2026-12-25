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


////////////////////////////////////////////////////
// EMBRION of SNAP-container
////////////////////////////////////////////////////
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "func.h"
#include "struct.h"
#include "status.h"
#include "cstr.h"
#include "ctb.h"
#include "std.h"
#include "resource.h"
#include "cuthdr.h"
#include "p2libr.h"
#include "tuner.h"
#include "fon.h"
#include "minmax.h"

/* Chops off 32 bits on 64 bit machines, but it is ok, since
 * the result is only used informally.
 */
#define pointer_to_num(x) ((unsigned int)((unsigned long)(x)))


// from module PASSE
Bool _spell(pchar s,uchar lang);
Bool short_spell(uchar *wrd,uchar language, uchar nextlet );
Bool short_spell_re(uchar *wrd,uchar language );

extern int16_t      line_number;
extern int16_t      show_cut_points;
extern uchar     db_pass      ;
extern uchar     db_trace_flag, language;
extern  struct  cut_elm *my_cut_points;
extern  int16_t             show_cut_points;
extern  void    Cells2CSTR(CSTR_line lin,CSTR_line lino,cell *cur,Bool32 enable_scaled);
extern  void    CopyAttr2CSTR(CSTR_rast_attr *attr, cell *c);
extern  int     cell2UniVers(UniVersions *ver, cell *c);
// from EVN32.DLL
extern int32_t EVNGetRepresent( RecRaster   *rRaster,
    uchar *evn, uchar *evn_rot, int32_t font);
extern int32_t  EVNRecogCharPRN(   RecRaster  * rRaster,
      RecVersions* EVNres       );
// from RCM.C
extern  void    ErrorExit(int Code);
extern  uchar    decode_ASCII_to_[256][4];
extern  char    StopPoint;
extern  uchar    CodePages[];
//extern  int16_t     gbCol1,gbCol2;

static  Bool    cut_enable          = FALSE;
static  Bool    snap_disable        = FALSE;
static  Bool    snap_continue       = FALSE;
Bool    snap_page_disable   = FALSE;
static  uchar    db_skip_client;
static  cell        currcell;//,*db_stopcell;
static  Point32 cutpoints_show[128];
static  uint32_t  numpoints_show;
static  cell *  cutpoints_cell=NULL;
static  int32_t num_select_lines=0;
cell   *stopcell=NULL;
static  int stop_number=0, curr_pass=-1;

static  uchar *snap_pass[]={
(uchar*)("Cut"),(uchar*)("Glue"),(uchar*)("Context"),(uchar*)("Line"),(uchar*)("Punct"),(uchar*)("Space"),(uchar*)("Lineout"),(uchar*)("(TM)(R)"),(uchar*)("Italic"),(uchar*)("Bold"),(uchar*)("Serif"),(uchar*)("Solid"),(uchar*)("Pass2"),(uchar*)("Digital"),(uchar*)("BLCut"),(uchar*)("\0")
// a   b      c         d      e       f       g          h        i        j      k       l       m       n         o
};
static  uchar *snap_fict[]={
(uchar*)("Fict0"),(uchar*)("Fict1"),(uchar*)("Fict2"),(uchar*)("Fict3"),(uchar*)("Fict4"),(uchar*)("Fict5"),(uchar*)("Fict6"),(uchar*)("Fict7"),(uchar*)("Fict8"),(uchar*)("Fict9"),(uchar*)("Fict10"),(uchar*)("Fict11"),(uchar*)("Fict12"),(uchar*)("Fict13"),(uchar*)("Fict14"),(uchar*)("\0")
// a    b       c       d       e       f       g       h       i       j       k        l        m         n        o
};
static const char *snap_pass_help[]={
/* a */"разрезание (и склеивание для русского)",
/* b */"склеивание ( для нерусского)",
/* c */"контекст (+выпрямление)",
/* d */"определение базовых линий и диффы",
/* e */"пунктуация",
/* f */"пробелы",
/* g */"показ финальной строки",
/* h */"распознавание ®©",
/* i */"распознавание курсивности",
/* j */"распознавание жирности",
/* k */"распознавание серифности",
/* l */"словарная валидация",
/* m */"второй проход",
/* n */"цифровые строки",
/* o */"запретить обрезание грязи по БЛ",
""
};
static  int     snap_clients=sizeof(snap_pass)/sizeof(snap_pass[0])-1;
/* Made static: both snap.c and rcm.c defined hSnapMain as a global,
 * causing 'multiple definition'. Each file uses its own independent
 * snap handle, so static (file-local) scope is correct. */
Handle hSnapPass[sizeof(snap_pass)/sizeof(snap_pass[0])];
//IGOR
static  uchar *snap_bl[]={
(uchar*)("STAT Base Lines"),(uchar*)("PUMA & STAT Base Lines"), (uchar*)("PUMA & STAT Base Lines & Differences"),(uchar*)("\0")
// a   b
};
static const char *snap_bl_help[]={
/* a */"Статистический метод определения базовых линий\x0D\x0AОстанов и прорисовка базовых линий осуществляется в режиме установки точки",
/* b */"PUMA + cтатистический метод.\x0D\x0AСтатистический метод работает фиктивно.\x0D\x0AОстанов и прорисовка базовых линий осуществляется в режиме установки точки",
/* c */"PUMA + cтатистический метод.\x0D\x0AСтатистический метод работает фиктивно.\x0D\x0AПоказать различия на всей странице.",
""
};
Handle hSnapLineBL[sizeof(snap_bl)/sizeof(snap_bl[0])];
//IGOR
//Handle hUseCLine;
extern Handle hSnapBLcut;
static  Bool    internal_skip[sizeof(snap_pass)/sizeof(snap_pass[0])];

static int Lang_Console(const char *text, uchar lang)
{
char    buf[1024];
//LDPUMA_SetConsoleProperty(Bool32 bold,Bool32 italic,
//      Bool32 strikeout,Bool32 underline,int32_t height, int32_t offset,   uint32_t textcolor,
//      int charset,    char * name )
strcpy(buf,text);
strcat(buf,"\n");
return 0;
}

static int Snap_Console(const char *text)
{
return Lang_Console(text,language);
}

static int RUS_Console(const char *text)
{
return Lang_Console(text,3);
}

// перекодировка

// из контейнера в cell

// из cell-a в контейнер

// позиция cell-a

// общая инициализаци
Bool snap_init(void)
{
int i;
static int init=FALSE;
if( init )
    return TRUE;
init=TRUE;
//LDPUMA_Registry (&hUseCLine,"Работа с контейнером линий", NULL);

for(i=0;snap_pass[i][0];i++)
    {
    }
for(i=0;i<5;i++)
    {
    }
//IGOR
for(i=0;snap_bl[i][0];i++)
    {
    }
//IGOR
#ifdef MATCH_WORD
#endif
snap_page_disable = snap_disable = db_skip_client = FALSE;
memset(internal_skip,TRUE,snap_clients*sizeof(Bool));
db_trace_flag=0;
db_skip_client=0;
cutpoints_cell=NULL;
return TRUE;
}

Bool snap_init_variables(void)
{
snap_page_disable = snap_disable = db_skip_client = FALSE;
db_trace_flag=0;
db_skip_client=0;
cutpoints_cell=NULL;
return TRUE;
}


// показ распознавания эвент

// показ дискриминатора пропорций


// показ разных кластеров 3х5

// показ батонов Фараджева




// действия по изменению растра
#define END_RUN_CELL(s)                                     \
    {                                                       \
    CSTR_DelRaster(r);                                      \
    if( (r=CSTR_NewRaster (snap_line ,c->r_col, c->r_row,c->w))!=0 ) \
        {                                                   \
        CopyAttr2CSTR(&attr, c);                            \
        CSTR_SetAttr (r, &attr);                            \
        CSTR_SetAttr (r, &attr);                            \
        cell2UniVers(&uvs, c);                              \
        CSTR_StoreCollectionUni (r, &uvs);                  \
        if( c->env )                                        \
          CSTR_StoreComp (r, (uchar*)((uchar*)c->env+c->env->lines),1,c->env->scale); \
        RUS_Console(s);                                    \
        }                                                   \
    LDPUMA_CSTR_Update();                                   \
    }

#ifdef _USE_DFON_
  int (*DFon_SendRaster)(RecRaster* rr, Handle pPaintWnd, uchar let);
  void (*DFon_Terminated)(uint32_t wParam);
#endif

// обработчик  сообщений

// режим мониторинга строки и ожидания клавиши
Bool snap_monitor(void)
{
if( snap_disable || snap_page_disable || db_skip_client )
    return FALSE;
#ifdef _USE_PASS2
if(p2_stopPlace())      // Nick
    return FALSE;
#endif
if( stopcell && stopcell->col>currcell.col )
    return FALSE;
else
    stopcell = NULL;
if( !db_pass )
    return FALSE;
num_select_lines = 0;
return FALSE;
}

Bool snap_monitor_ori(CSTR_line *snap_line, int32_t num_lines)
{
Handle hnd;
        int i,scale;
    CSTR_rast rst, snap_rst=(CSTR_rast)NULL;
    CSTR_rast_attr attr;
if( snap_disable || snap_page_disable || db_skip_client )
    return FALSE;
#ifdef _USE_PASS2
if(p2_stopPlace())      // Nick
    return FALSE;
#endif
if( stopcell && stopcell->col>currcell.col )
    return FALSE;
else
    stopcell = NULL;
if( !db_pass )
    return FALSE;
hnd = (curr_pass==-1||curr_pass>=snap_clients) ? 0 : hSnapPass[curr_pass];
num_select_lines = num_lines;
rst=CSTR_GetFirstRaster(snap_line[0]);
scale = currcell.env ? currcell.env->scale : 0;
for(i=0,rst=CSTR_GetNext(rst);rst;rst=CSTR_GetNext(rst),i++)
    {
    CSTR_GetAttr(rst,&attr);
    if( attr.col==(currcell.col<<scale) &&
        attr.row==(currcell.row<<scale) &&
        attr.w  ==(currcell.w  <<scale) &&
        attr.h  ==(currcell.h  <<scale))
        {
        snap_rst = rst;
                stop_number=i;
                break;
        }
    }
if( stop_number>=i )
    stop_number=0;
//

new_snap:snap_continue=FALSE;
stop_number = 0;
if( snap_continue )
    {
    stop_number=0;
    goto new_snap;
    }
//
num_select_lines = 0;
return TRUE;
}


// вывести текст
Bool snap_show_text(const char *txt)
{
char text[256],texto[80*40];
if( snap_disable
#ifdef _USE_PASS2
&& !p2_GetShowWords()
#endif
    || snap_page_disable || db_skip_client )
    return FALSE;
#ifdef _USE_PASS2
if(p2_stopPlace())      // Nick
    return FALSE;
#endif
if( stopcell && stopcell->col>currcell.col )
    return FALSE;

if( !(*txt) )
    {
    RUS_Console("Empty message");
    return TRUE;
    }
sprintf(texto,"line %d,%s, pass %d, language %d, lines %d\n",
    line_number,
    (curr_pass>=snap_clients||curr_pass<0)?"":(const char*)(snap_pass[curr_pass]),
    p2_active+1, language,
    num_select_lines?num_select_lines:1);
while(1)
{

text[0]='\0';
for(;*txt && *txt!='\n';txt++)
    {
    if( strlen(text)+strlen((const char*)(decode_ASCII_to_[(uchar)*txt]))>256 )
           break;
    strcat(text, (const char*)(decode_ASCII_to_[(uchar)*txt]) );
    strcat(texto, (const char*)(decode_ASCII_to_[(uchar)*txt]) );
    }
if( !text[0] )
    break;
Snap_Console(text);
if( *txt=='\n' )
    {
    strcat(texto,"\n");
    *txt++;
    }
}
return TRUE;
}

Bool    snap_is_marked(CSTR_line ln)
{
Point16     p;
CSTR_attr   r;
Handle wnd = NULL;

if( !wnd )
    return FALSE;
CSTR_GetLineAttr(ln,&r);
return FALSE;
}

// активен ли клиент
Bool snap_activity(uchar a)
{
Bool32 ret;
if( snap_disable || snap_page_disable || db_skip_client || (a-'a')>=snap_clients)
    return FALSE;
curr_pass=a-'a';
if( !internal_skip[curr_pass] )
    return TRUE;
return FALSE;

}

// активен ли хотя бы один клиент
Bool snap_is_active(void)
{
int i;
snap_disable = FALSE;
return FALSE;
}
// встать на клетке
Bool snap_newcell (cell *c)
{
if( snap_disable || snap_page_disable || db_skip_client )
    return FALSE;
currcell = *c;
currcell.complist = (c_comp *)c;
return TRUE;
}


// вывести растр
Bool snap_show_raster(puchar raster, int16_t height, int16_t width)
{

if( snap_disable || snap_page_disable || db_skip_client )
    return FALSE;
#ifdef _USE_PASS2
if(p2_stopPlace())      // Nick
    return FALSE;
#endif
if( stopcell && stopcell->col>currcell.col )
    return FALSE;

    cut_enable=FALSE;


return TRUE;
}

// + остановиться, если между B,E
// can be call after setup stopcell (F3)
Bool snap_stopcell(cell *B,cell *E)
{
if( snap_disable || snap_page_disable || db_skip_client || !stopcell)
    return FALSE;
return(stopcell->col>=B->col && stopcell->col<=E->col);
}

cell*snap_get_stopcell(void)
{
return stopcell;
}

// снэп из разрезания.
void snap_show_cuts(cell *C, struct cut_elm *cut_points)
{
struct cut_elm  *cpnt;

my_cut_points=cut_points;

  if( snap_disable || snap_page_disable || db_skip_client )
    return ;
  if (db_status && snap_activity('a'))
   {
    snap_newcell(C);
    cpnt = my_cut_points;
    cut_enable=TRUE;
    for(numpoints_show=0,cpnt++;cpnt->x != 127;cpnt++, numpoints_show+=2)
        {
        if( cpnt->dh==0 )
            {
            cutpoints_show[numpoints_show].y  =0;
            cutpoints_show[numpoints_show+1].y=C->h+1;
            }
        else
            {
            cutpoints_show[numpoints_show].y=C->h-cpnt->h+1;
            cutpoints_show[numpoints_show+1].y=cutpoints_show[numpoints_show].y+(cpnt->dh?cpnt->dh:C->h);
            cutpoints_show[numpoints_show+1].y=MIN(C->h,cutpoints_show[numpoints_show+1].y);
            }
        cutpoints_show[numpoints_show+1].y--;
        if( !cuts_point_methode )
            {
            cutpoints_show[numpoints_show].y  --;
            cutpoints_show[numpoints_show+1].y++;
            }
        cutpoints_show[numpoints_show].x=cutpoints_show[numpoints_show+1].x=cpnt->x;
        }
    numpoints_show-=2;
    show_cut_points=1;
    cutpoints_cell=C;
    snap_monitor();
    cutpoints_cell=NULL;
    show_cut_points=0;
   }
return ;
}

// начало нового шага
Bool snap_newpass(uchar pass)
{
if( snap_disable || snap_page_disable  )
    return FALSE;
cutpoints_cell=NULL;
curr_pass=pass-'a';
stop_number=0;
db_pass=pass;
db_skip_client=0;
return TRUE;
}

// задание остановки в точках разрезани
void snap_stop_cuts(void)
{
if( snap_disable || snap_page_disable || db_skip_client )
    return ;
return;
}

// флагов снэпа для перехода к следующей склейке
void snap_newcut(void)
{
if( snap_disable || snap_page_disable || db_skip_client )
    return ;
return;
}

// точка остановки в разрезании
void snap_newpoint(int16_t i)
{
if( snap_disable || snap_page_disable || db_skip_client )
    return ;
return;
}


// knot for Alik debug. Absent pass 'j'

// knot for EVENT snap
void snap_keep(uchar user, puchar addr, uint16_t lth)
{
if( snap_disable || snap_page_disable || db_skip_client)
    return ;
return;
}

// knot for DOS-init
Bool snap_newline(void)
{
if( snap_disable && db_skip_client )
    return FALSE;
return TRUE;
}

//IGOR
Bool snap_baselines(uchar a)
{
	if(!hSnapLineBL[a - 'a'])
		return FALSE;

	return FALSE;
}

void snap_draw_line(Handle wnd, Point16 *start, Point16 *end, int32_t skew, uint32_t rgb, int16_t pen, uint32_t key)//IGOR
{
	return;
}

void snap_del_line(Handle wnd, uint32_t key)
{
	return;
}
//IGOR
