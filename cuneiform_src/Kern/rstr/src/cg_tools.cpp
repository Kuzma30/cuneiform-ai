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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>


#include "struct.h"
#include "func.h"
#include "lang.h"
#include "ligas.h"
#include "dmconst.h"
#include "cut_glue.h"
#include "linutil.h"

#include "compat_defs.h"
#include "pagestate.h"
#include "rcmstate.h"



/*-----------------03-14-95 02:23pm----------------------------------
  comp_to_cell  собирает cell из N envelope списка list;
                возвращает указатель на него
  NB! шч сюы№°шї ъюьяюэхэЄ ьюцхЄ яюыєўшЄ№ё  фєёЄ!
-------------------------------------------------------------------*/
cell *comp_to_cell(cell *C, c_comp **list, int16_t N, char bdiff, uchar dflag)
{
  int16_t i,top,bot,left,right;
  cell *B;                       //текущий cell

  if ( N==0 ) return NULL;

  B=new_cell();

  for (top=left=10000,bot=right=-10000,i=0; i<N && i<MAX_SECT; i++)
  {
    if (list[i]->upper<top)
     top=list[i]->upper;
    if (list[i]->upper+list[i]->h>bot)
     bot=list[i]->upper+list[i]->h;
    if (list[i]->left<left)
     left=list[i]->left;
    if (list[i]->left+list[i]->w>right)
     right=list[i]->left+list[i]->w;
  }
  B->r_row=top;
  B->h=bot-top;
  B->r_col=left;
  B->w=right-left;
  B->row=B->r_row-(int16_t)((int32_t)page_st.nIncline*B->r_col/2048);
  B->col=B->r_col+(int16_t)((int32_t)page_st.nIncline*B->r_row/2048);
  B->env=compose_comp(i,list);
  if ( N>1 ) B->cg_flag=c_cg_comp;
  if ( if_dust(B) & 0x0c )  set_dust(B);
  else                      set_bad(B);
  B->bdiff=bdiff;  B->difflg=dflag;
  set_bad_cell(B);
  insert_cell1(B,C);
  return B;
}

/*-----------------03-14-95 02:23pm----------------------------------
  col_to_one строит совокупный cell из n cell'ов списка list;
             возвращает указатель на него
-------------------------------------------------------------------*/
cell *col_to_one(cell **clist, int16_t n)
 {
 int16_t i,top,bot,left,right;
 cell *c;
 c_comp *elist[MAX_SECT];

  if ( n==0 ) return NULL;

  c=new_cell();
  c->bdiff=0;        //ошибка в new_cell
 for (top=left=10000,bot=right=-10000,i=0; i<n && i<MAX_SECT; i++)
  {
  if (clist[i]->r_row<top)
   top=clist[i]->r_row;
  if (clist[i]->r_row+clist[i]->h>bot)
   bot=clist[i]->r_row+clist[i]->h;
  if (clist[i]->r_col<left)
   left=clist[i]->r_col;
  if (clist[i]->r_col+clist[i]->w>right)
   right=clist[i]->r_col+clist[i]->w;
  elist[i]=clist[i]->env;
  }
 c->r_row=top;
 c->h=bot-top;
 c->r_col=left;
 c->w=right-left;
 c->row=c->r_row-(int16_t)((int32_t)page_st.nIncline*c->r_col/2048);
 c->col=c->r_col+(int16_t)((int32_t)page_st.nIncline*c->r_row/2048);
  if ( if_dust(c) & 0x0c )  set_dust(c);
  else                      set_bad(c);
  set_bad_cell(c);
  insert_cell1(c,clist[0]);
  if ( c->w > 128 || c->h > 63 )
  {
    del_cell(c); return NULL;
  }
 c->env=compose_comp(i,elist);
 if (n>1) c->cg_flag|=c_cg_comp;
 set_erection(c,erection_compose_inc(n, clist));
 inter_diff(c);
 return c;
 }

/*------------------------------------------------------------------
  overlap_cell если изображения cell'ов C и D образуют связную компо-
               ненту, строит совокупный cell и возвращает указатель
               на него, иначе возвращает NULL
------------------------------------------------------------------*/
static cell *overlap_cell( cell *C, cell *D )
{
  cell *list[2],*P;
  uchar *r;
  MN *mn1;

  if (C->r_col+C->w < D->r_col)  return NULL;
  list[0]=C; list[1]=D;
  if (!(P=col_to_one(list,2)))   return NULL;
  r=(uchar*)save_raster(P);
  mn1=c_locomp(r,(int16_t)((P->w+7)>>3),P->h,P->r_row,P->r_col);
  del_cell(P);
  if (mn1)
    if (!mn1->mnnext)            //склеились
    {
      P=create_my_cell(mn1,C,0,0);
      inter_diff(P);
      return P;
    }
  return NULL;
}

Bool glue_overlap(cell *LC, cell *E)
//склеивает налагающиеся друг на друга cell'ы
{
  cell *B=LC->next,*C;
  while (1)
  {
    cell *P;
    while ( is_dust(B) && B != E )  B=B->next;  //первый не dust
    if (B==E)  break;
    C=B->next;
    while ( is_dust(C) && C != E )  C=C->next;  //следующий не dust
    if (C==E)  break;
    if (P=overlap_cell(B,C))
    {
      if (P->next==LC)
      {
        del_cell(P);  return FALSE;
      }
      del_cell(B); del_cell(C);
      B=P;
      if (B->w>=cgs.minw && !is_wide(B))
        full_recog(B,NULL,cgs.trs2,cgs.trs2);
    }
    else
      B=C;
  }
  return TRUE;
}

/*---------------------------------------------------------------------
  find_vers - ищет версии сегмента (i1,i0) среди ранее распознанных в
              структуре vers_list; возвращает указатель на версии, если
              найдена, и NULL, если нет
---------------------------------------------------------------------*/
seg_vers *find_vers( int16_t i1, int16_t i0, seg_vers **vers_list )
{
  seg_vers *cur_vers;

  for (cur_vers=*(vers_list+i0); cur_vers != NULL ; cur_vers=cur_vers->next)
  {
	  if (cur_vers->px==i1)
	   break;
  }
  return cur_vers;
}

/*---------------------------------------------------------------------
  store_vers - заменяет версии cur_ver сегмента (i1,i0) в структуре
               vers_list (при cur_vers==NULL сохраняет); возвращает
               указатель на обновленные версии
---------------------------------------------------------------------*/
seg_vers *store_vers(seg_vers *cur_vers, seg_vers **vers_list,
         int16_t i1, int16_t i0, SVERS *vers, int16_t ro, int16_t width, char gvar)
{
  if (!cur_vers && (*vers_list))           //-Rўлc //AK! crash //новый
  {
    cur_vers=*vers_list;
    if (cur_vers != (seg_vers *)vers_list)  //есть место
    {
      cur_vers->next=*(vers_list+i0);
      *(vers_list+i0)=cur_vers;
      (*vers_list)++;
    }
    else
      cur_vers=NULL;
  }
  if (cur_vers)              //сохраняем
  {
    cur_vers->px=(char)i1;
    cur_vers->ro=ro;
    cur_vers->width=width;
    cur_vers->gvar=gvar;
    memcpy(&cur_vers->vers,vers,sizeof(SVERS));
  }
  return cur_vers;
}

/*-----------------06-15-95 03:19pm-----------------------------------
  not_connect_sect  проверяет несвязность секции между i1-ым и i0-ым
                    сечениями; возвращает номер сечения-раздела
---------------------------------------------------------------------*/
uchar not_connect_sect(int16_t i1, int16_t i0, struct cut_elm *cut_list)
{
  struct cut_elm *cur=&cut_list[i0],*last=&cut_list[i1];

  for ( cur--; cur>last; cur-- )
    if ( cur->dh == 0 )  return cur-cut_list;
  return 0;
}

/*--------------------------------------------------------------
  on_path если вершина i лежит на пути, заканчивающемся в вершине
          ie, возвращает номер следующей вершины, иначе - 0;
          cut_list - список сечений
--------------------------------------------------------------*/
int16_t on_path(int16_t i, int16_t ie, struct cut_elm *cut_list)
{
  int16_t next=0;
  while (ie>i)
  {
    next=ie;
    ie=cut_list[ie].px;
  }
  return (ie==i) ? next : 0;
}

/*------------------------------------------------------------------------
  quote - проверяет, B и B->prevl на ">>"
------------------------------------------------------------------------*/
static char quote(cell *B)
{
  cell *P;

  if ( !is_dust(B) && B->nvers && !is_fict(P=B->prevl) && P->nvers )
  {
    uchar let1=B->vers[0].let,let2=P->vers[0].let;
    if ( ( let1=='>' && let2=='>' || let1=='<' && let2=='<' )
          && P->col+P->w > B->col )
    {
      uchar p1=B->vers[0].prob,p2=P->vers[0].prob;
      if ( MAX(p1,p2) >= MINlet )
      {
          return 1;
      }
    }
  }
  return 0;
}

/*--------------------------------------------------------------
--------------------------------------------------------------*/
// The dust next to B1 (left of it or over it) between the base lines; NULL: none.
static cell *dust_beside(cell *B1)
 {
 int16_t row;
 cell * wc;

 wc=B1;
 do
   wc=wc->prev;
 while ((wc->flg & c_f_dust) && (wc->cg_flag & c_cg_noglue));
 if (wc->flg & c_f_dust)
   if ( ((row=wc->row)+wc->h >= cgs.my_bases.b1) &&
        (row <= cgs.my_bases.b2) &&
        ((B1->col - wc->col) <= 2)
      )
     return wc;

 wc=B1;
 do
   wc=wc->next;
 while ((wc->flg & c_f_dust) && (wc->cg_flag & c_cg_noglue));
 if (wc->flg & c_f_dust)
   if ( ((row=wc->row)+wc->h >= cgs.my_bases.b1) &&
        (row <= cgs.my_bases.b2) &&
        (wc->col < B1->col+B1->w)
      ) // dust in our vicinity
     return wc;
 return NULL;
 }

static int16_t up_dust_mon(cell *B1)
 {
 int16_t h, w, dust_monus;
 long cellsz, dustsz;
 const cell *wc=dust_beside(B1);

 if (!wc)
   return 0;
 cellsz = (h=B1->h) * (w=B1->w);
 dustsz = wc->h * wc->w;
 if (w < h)       // doubtful as multi_letter cell
   dust_monus = (int16_t)(dustsz * MONdust * 32 / cellsz);
 else
   dust_monus = (int16_t)(dustsz * MONdust * 256 / cellsz);
 if (dust_monus > MONdust) dust_monus = MONdust;
 return dust_monus & 0xfe;
 }

/*-----------------------------------------------------------------
  mark_own_dust помечает dust'ы, покрываемые B, меткой "не клеить"
-----------------------------------------------------------------*/
static void mark_own_dust(cell *B)
{
  int16_t rc=B->r_col+B->w;
  cell *C=B->prev;

  while (is_dust(C))
  {
    if (!lefter(C,B->r_col))  set_noglue(C);
    C=C->prev;
  }
  C=B->next;
  while (is_dust(C))
  {
    if (lefter(C,rc))  set_noglue(C);
    C=C->next;
  }
}

/*--------------------------------------------------------------
--------------------------------------------------------------*/
static int16_t discr_vers(cell *B1, int16_t mon, char all_vers)
 {
 version *v;  uchar c,chg=0;
 if (B1->nvers==0) return 0;
 for (v=B1->vers; ((c=v->let) != 0) && (v->prob != 0); v++)
   if (language == PUMA_LANG_RUSSIAN || accent_tab[c]==0 || all_vers)
   {
     chg++;
     if (v->prob>mon) v->prob -= mon;
     else             v->prob  = 2;
   }
 if ( chg != B1->nvers ) sort_vers(B1);
 return B1->vers[0].prob;
 }

/*--------------------------------------------------------------
--------------------------------------------------------------*/
void adjust_3x5(Bool prerecog)
{
 cell *B=cell_f()->nextl;
 while ( !is_fict(B) )
 {
   if ( B->w <= 3*B->h )
   {
     int16_t dust_monus;

     if (rcm_st.pass4_in)
     {
       uchar let;
       B->pr_vers=B->vers[0];
       if (prerecog)  set_bad_cell(B);
       if (may_glue(B))
       {
         if (prerecog)  full_recog(B,NULL,(int16_t)(-((int16_t)cgs.trs2)),cgs.trs2);
         if ( is_let(B) &&
              ((let=B->vers[0].let)=='m' || let=='n' || let==liga_rt) )
           if ( dust_monus=up_dust_mon(B) )
           {
             if ( discr_vers(B,dust_monus,0)<cgs.trs2 )  let_to_bad(B);
             det_snap(B,"upper dust");
           }
       }
       else
         mark_own_dust(B);
     }
     else  // !pass4_in
     {
       if (language != PUMA_LANG_RUSSIAN &&
           B->nvers==0 && (B->env && (B->env->nl==1) || 3*B->w<=B->h) )
       {
         stick_center_study(B,NULL,1);      // AL, IF : 94.01.07
         det_snap(B,"bring sticks");
       }
       if ( is_let(B) && B->vers[0].prob<cgs.trs2 )  //ненадежные - как плохие
         set_bad(B);
       full_recog(B,NULL,(int16_t)(-((int16_t)cgs.trs2)),cgs.trs2);
       if ( is_let(B) && language != PUMA_LANG_RUSSIAN ||
            B->nvers && memchr("\xac\xad\xaf\xe6\xeb",B->vers[0].let,5) &&
		    !is_russian_baltic_conflict(B->vers[0].let) // 17.07.2001 E.P.
		  )
         if ( dust_monus=up_dust_mon(B) )
           if (language != PUMA_LANG_RUSSIAN)
           {
             if ( discr_vers(B,dust_monus,0)<cgs.trs2 )  set_bad(B);
             det_snap(B,"upper dust");
           }
           else
             if ( !complete_recog(B) )
             {
               let_to_bad(B);
               full_recog(B,NULL,0,cgs.trs2);
             }
       if (quote(B))  //помечаем ">>": все равно плохо распознаются
       {
         set_let(B);  set_let(B->prevl);
       }
     }
     if (is_let(B))
     { char c = B->vers[0].let;
       cell *DOT = NULL;
       c = B->vers[0].let;
       if ((c == 'i') || (c == 'j'))
         DOT = dot_ij (B);
       if (c == 'n')
         DOT = dot_ri (B);
       if (DOT)
         DOT->cg_flag |= c_cg_noglue;
     }
   }
  B=B->nextl;
 }
}


/*-----------------02-28-95 03:51pm----------------------------------
  cg_show_rast  выводит на экран изображение растра r и сообщения msg
--------------------------------------------------------------------*/
void cg_show_rast(cell *C, raster *r, const char *msg, struct cut_elm *cut_list)
{
  int16_t   i,n;
  MN *mn1;
  cell *B,*CI[MAX_SECT];
  void *KIT;

  return;

  KIT=give_kit_addr();     //верхушка стека

  if (!(mn1=c_locomp(r->pict,(int16_t)((r->w+7)>>3),r->h,r->top,r->left)))
  {
     return;
  }
  for ( i=0; i<MAX_SECT && mn1; i++ )
  {
     CI[i]=create_cell(mn1,C,0,0);
     mn1=mn1->mnnext;
  }

  if ((n=i)>1)
  {
    B=col_to_one(CI,n);
    for (i=0; i<n; i++)   del_cell(CI[i]);
  }
  else
    B=CI[0];
  if (strlen(msg)) ;

  del_cell(B);
  take_kit_addr((puchar)(KIT));    //освобождаем стек

}

/*-----------------06-27-95 01:28pm------------------------------
  cg_show_list  выводит на экран изображение списка  N cell'ов cells
---------------------------------------------------------------*/
void cg_show_list(cell **cells, int16_t N, uchar *msg)
{
  int16_t i;
  cell *B;
  c_comp *complist[MAX_SECT];
  void *KIT;

  return;
#ifndef MY_DEBUG
  return;
#endif

  KIT=give_kit_addr();     //верхушка стека
  for ( i=0; i<N; i++ )  complist[i]=cells[i]->env;

  B=comp_to_cell(cells[0],complist,N,0,0);
  glsnap('a',B,(pchar)(msg));
  del_cell(B);
  take_kit_addr((puchar)(KIT));    //освобождаем стек
}

/*------------------------------------------------------------------
  show_dp  выводит на экран состояние графа ДП
------------------------------------------------------------------*/

void det_snap(cell *C, const char *txt)
{
  if (0)
#ifndef MY_DEBUG
    if ( 0 )
#endif
      ;
  cgs.snap=cgs.snap_text; *cgs.snap=0;  //освобождение буфера
}

