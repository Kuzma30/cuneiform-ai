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

#include "abris.h"
#include <string.h>

thread_local static int16_t gl_mincol;
thread_local static int16_t gl_minrow;
thread_local static int16_t gl_maxcol;
thread_local static int16_t gl_maxrow;
thread_local static uchar lxmin11;
thread_local static uchar lxmin12;
thread_local static uchar lxmin21;
thread_local static uchar lxmin22;
thread_local static uchar ljmp1;
thread_local static uchar ljmp2;
thread_local static uchar leftfl;
thread_local static uchar rxmin12;
thread_local static uchar rxmin21;
thread_local static uchar rxmin22;
thread_local static uchar rjmp1;
thread_local static uchar rjmp2;
thread_local static uchar rightfl;
thread_local static uchar sfl;
thread_local static uchar botfl;
thread_local static uchar tmin2;
thread_local static uchar txmin12;
thread_local static uchar txmin21;
thread_local static uchar txmin22;
thread_local static uchar txmax2;
thread_local static uchar topfl;
thread_local static int16_t total_lth_inter_white;
thread_local static int16_t total_lth_black;
constexpr auto MLTPLR = 64;

thread_local static uchar pen_over_b2[8]={ 0,0,20,80,120,200,220,240 };
thread_local static int16_t  x_beg, y_beg, delta_x, delta_y;
thread_local static int16_t  orient;
thread_local static uchar pen_for_convex[6] = { 0, 32, 48, 64, 128, 240 };


void abris_reset()
{
 sfl=0;
 ab.abriflag=leftfl=rightfl=topfl=botfl=0;
}

int16_t make_histo ( uchar *array, uchar max_num)
{
int16_t i,j, mode_val;

 memset(ab.histo,0,128);
 ab.histo_max_value = 0;
 mode_val = -1;

 for (i=0; i< max_num; i++)
  {
   j = array[i];
   ab.histo[j] ++;
   if ( j > ab.histo_max_value )
     ab.histo_max_value = (uchar)j;
  }
 for (i=0, j=0; i <= ab.histo_max_value; i++)
  {
   if ( ab.histo[i] > j )
    { j = ab.histo[i]; mode_val = i; }
  }
 return mode_val;
}
/****************************************/
void make_abris(s_glue *GL, cell *cl)
{
 lnhead *Lp1, *Lp2;
 interval *int1;
 c_comp *cp1;
 cell *a;
 uchar *rpsum, *rpln, *rpleft, *rpright, *rpwid;
 uchar intbeg, intend, intlth;
 int16_t  Lc1, lc1, nc,
      hw, hm, rowd, cold;

 get_b_lines(cl,&ab.bases);
 gl_mincol=gl_minrow=32000;
 gl_maxcol=gl_maxrow=-32000;
 ab.ncells=0;
 ab.abriflag=1;
 memset(ab.let_mon,0,8);
 while ((a=GL->celist[ab.ncells++]) != NULL)
 {
  if (a->env == NULL)
    { ab.abriflag=2; return; }
  if (gl_mincol > a->col) gl_mincol=a->col;
  if (gl_minrow > a->row) gl_minrow=a->row;
  if (gl_maxrow < (a->row+a->h)) gl_maxrow=a->row+a->h;
  if (gl_maxcol < (a->col+a->w)) gl_maxcol=a->col+a->w;
 }
 ab.ncells--;

 {
  int16_t h = gl_maxrow - gl_minrow; int16_t w = gl_maxcol - gl_mincol;
  // a letter larger than the abris arrays (on a big photo) has no abris
  if (h >= (int16_t)sizeof(ab.l_abr) || w >= (int16_t)sizeof(ab.top))
    { ab.abriflag=2; return; }
   memset(ab.l_abr,255,h);
   memset(ab.r_abr,255,h);
   memset(ab.top,255,w);
   memset(ab.bot,255,w);
   memset(ab.linh,0,h);
   memset(ab.sumh,0,h);
   memset(ab.wid,0,h);
 }

 ab.fullh=gl_maxrow-gl_minrow;
 ab.midh=ab.fullh/2;
 ab.fullw=gl_maxcol-gl_mincol;
 ab.midw=ab.fullw/2;
 nc=0;
 ab.total_num_black_int = 0;
 total_lth_inter_white = 0;
 total_lth_black = 0;
 ab.num_lines_of_comp = 0;
 while ((a=GL->celist[nc++]) != NULL)
 {
  rowd=a->row - gl_minrow;  // cell_to_box_relative row
  cold=a->col - gl_mincol;  // cell_to_box_relative col
  cp1 = a->env;
  Lc1=cp1->nl;        // number of lines in component
  Lp1=(lnhead *) ( (char *)cp1 + cp1->lines + 2); // beginning of first line
  Lp2=Lp1;
  for (lc1=0; lc1 < Lc1; lc1++)
  {
      hm = Lp1->row + rowd;
      rpleft=&ab.l_abr[hm];
      rpright=&ab.r_abr[hm];
      rpsum=&ab.sumh[hm];
      rpwid=&ab.wid[hm];
      rpln=&ab.linh[hm];
      int1=(interval *)(Lp1+1);		// ptr to first interval
      if (Lp1->h > 1) ab.num_lines_of_comp++;
    // vertical abris
      for ( hw = 0; hw < Lp1->h;
            int1++, hm++, hw++ ,rpleft++, rpright++, rpsum++, rpln++, rpwid++)
      {
        intend=int1->e+cold;
        intlth=int1->l;
        intbeg=intend-intlth;
        {
            uchar bhm = (uchar)hm;
            uchar bfl = ab.fullh-hm;
            int32_t i, e = intend;
            for (i=intbeg; i<e; i++)
            {
                if ((uchar)bhm < (uchar)ab.top[i] ) ab.top[i]=bhm;
                if ((uchar)bfl < (uchar)ab.bot[i] ) ab.bot[i]=bfl;
            }
        }
        intend=ab.fullw-intend;
        *rpsum += intlth;
        *rpln  += 1;
        if (*rpright > intend) *rpright = intend;
        if (*rpleft  > intbeg) *rpleft  = intbeg;
        *rpwid=(ab.fullw - *rpright - *rpleft);
      }
      if (Lp1->h > 1)  ab.total_num_black_int += Lp1->h;

      Lp2=Lp1=(lnhead *) ((char *)Lp2+Lp2->lth);   // next line
  }  // for all lines
 }  // while all cells

 for ( nc = 0; nc < ab.fullh; nc++ )
 {
    total_lth_inter_white += ab.wid[nc] - ab.sumh[nc];
    total_lth_black += ab.sumh[nc];
 }
 ab.bold_flag = LIGHT_COMP;
 if ( abs( total_lth_black - total_lth_inter_white ) < ab.midw )
    ab.bold_flag = SEMI_BOLD_COMP;
 else
 {
    if ( total_lth_black > 3 * total_lth_inter_white )
        ab.bold_flag = BOLD_COMP;
 }

}
/***************************************/
/*************************************/
void make_left_max()
{ int16_t i; uchar *pfun, sb, nb;
 if (leftfl & 1) return;
 leftfl |= 1;
 ab.lmin1=ab.lmin2=255;
 ab.lmax=0;
 for (i=0, pfun=ab.l_abr; i< ab.fullh/3; i++,pfun++)
  {
   if (ab.lmin1 > *pfun)  { ab.lmin1 = *pfun; lxmin11=(uchar)i; }
   if (ab.lmin1 == *pfun)                  lxmin12=(uchar)i;
  }
 for (i=ab.fullh-i, pfun=&ab.l_abr[i]; i<ab.fullh; i++,pfun++)
  {
   if (ab.lmin2 > *pfun)  { ab.lmin2 = *pfun; lxmin21=(uchar)i; }
   if (ab.lmin2 == *pfun)                  lxmin22=(uchar)i;
  }

 ab.ljmp=0;  ab.lnmid=255;
 for (i=lxmin12, pfun=&ab.l_abr[i], sb=*pfun; i<lxmin21; i++, pfun++,sb=nb)
  {
    if (ab.linh[i] < ab.lnmid) ab.lnmid=ab.linh[i];
    nb=*pfun;
    if (ab.lmax < nb) {  ab.lmax=nb; ab.lxmax1=(uchar)i; }
    if (ab.lmax == nb)   ab.lxmax2=(uchar)i;
    if ((nb > sb) && (ab.ljmp==0))   { ab.ljmp=1; ljmp1=(uchar)i; }  // 1st right jump
    if ((nb < sb) && (ab.ljmp > 0))  { ab.ljmp=2; ljmp2=(uchar)i; }  // last left jump
  }
}

void make_right_max()
{
 int16_t i; uchar *pfun, sb, nb;
 if (rightfl & 1) return;
 rightfl |= 1;
 ab.rmin1=ab.rmin2=255;
 ab.rmax=0;
 for (i=0, pfun=ab.r_abr; i< ab.fullh/3; i++,pfun++)
  {
   if (ab.rmin1 > *pfun)  { ab.rmin1 = *pfun; ab.rxmin11=(uchar)i; }
   if (ab.rmin1 == *pfun)                  rxmin12=(uchar)i;
  }
 for (i=ab.fullh-i, pfun=&ab.r_abr[i]; i<ab.fullh; i++,pfun++)
  {
   if (ab.rmin2 > *pfun)  { ab.rmin2 = *pfun; rxmin21=(uchar)i; }
   if (ab.rmin2 == *pfun)                  rxmin22=(uchar)i;
  }

 ab.rjmp=0;
 for (i=rxmin12, pfun=&ab.r_abr[i], sb=*pfun; i<rxmin21; i++, pfun++,sb=nb)
  {
    nb=*pfun;
    if (ab.rmax < nb) {  ab.rmax=nb; ab.rxmax1=(uchar)i; }
    if (ab.rmax == nb)   ab.rxmax2=(uchar)i;
    if ((nb > sb) && (ab.rjmp==0))   { ab.rjmp=1; rjmp1=(uchar)i; }  // 1st  left  jump
    if ((nb < sb) && (ab.rjmp > 0))  { ab.rjmp=2; rjmp2=(uchar)i; }  // last right jump
  }
}

void make_top_max()
{ int16_t i; uchar *pfun;
 if (topfl & 1) return;
 topfl |= 1;
 ab.tmin1=tmin2=255;
 ab.tmax=0;
 for (i=0, pfun=ab.top; i< ab.fullw/3; i++,pfun++)
  {
   if (ab.tmin1 > *pfun)  { ab.tmin1 = *pfun; ab.txmin11=(uchar)i; }
   if (ab.tmin1 == *pfun)                  txmin12=(uchar)i;
  }
 for (i=ab.fullw-i; i<ab.fullw; i++,pfun++)
  {
   if (tmin2 > *pfun)  { tmin2 = *pfun; txmin21=(uchar)i; }
   if (tmin2 == *pfun)                  txmin22=(uchar)i;
  }

 for (i=txmin12, pfun=&ab.top[i]; i<txmin21; i++, pfun++)
  {
    if (ab.tmax < *pfun) {  ab.tmax=*pfun; ab.txmax1=(uchar)i; }
    if (ab.tmax == *pfun)   txmax2=(uchar)i;
  }
}



void    make_inter_white_histo()
{
uchar i;

    ab.histo_max_value = 0;
    memset( ab.histo, 0, 128 );
    for ( i = 0; i < ab.fullh; i++ )
    {
        ab.histo[i] = ab.wid[i] - ab.sumh[i];
        if ( ab.histo[i] > ab.histo_max_value )
            ab.histo_max_value = ab.histo[i];
    }
    return;
}

uchar    find_2int_zone( uchar from, uchar to, puchar beg, puchar end )
{
    uchar ret_code, i;
    int16_t wb, we;
    ret_code = NOT_FOUND_TWO_INT_ZONE;
    wb = we = -1;
    memset( ab.histo, 0, 128 );

    for( i = from; i < to; i++ )
    {
        if ( ( (ab.linh[i] == 2) && ( (ab.linh[i+1] == 2) || (i > 2) ) ) ||
             ( ( ab.linh[i] == 3 ) && ( ab.linh[i-1] == 2 ) && ( ab.linh[i+1] <= 2 ) ) )
        {
            we = i;
            ab.histo[i] = ab.wid[i] - ab.sumh[i];
            if ( wb < 0 )
                wb = i;
        }
        else
        {
            if ( wb < 0 ) continue;
            we = i;
            break;
        }

    }
    if ( we - wb > 1 )
    {
        ret_code = FOUND_TWO_INT_ZONE;
        *beg = (uchar)wb;
        *end = (uchar)(we-1);
    }
    return ret_code;
}

 uchar    find_1int_zone( uchar from, uchar to, puchar beg, puchar end )
{
    uchar ret_code, i;
    int16_t wb, we;
    ret_code = NOT_FOUND_ONE_INT_ZONE;
    wb = we = -1;

    for ( i = (uchar)ab.midh; i >= from; i-- )
    {
        if ( (ab.linh[i] == 1) ||
             ( (ab.linh[i] == 2) && (ab.linh[i-1] == 1) &&
               (ab.linh[i+1] == 1) && (ab.wid[i] - ab.sumh[i] <= 1) ) )
            wb = i;
        else
        {
            if ( wb < 0 )   continue;
            break;
         }
    }
    for ( i = (uchar)ab.midh; i <= to; i++ )
    {
        if ( ab.linh[i] == 1 )
            we = i;
        else
            break;
    }
    if ( ( wb < 0 ) || ( we < 0 ) )
        goto F1Z_Ret;
    if ( we - wb >= ( (ab.fullh + 9)/10 ) )
    {
        ret_code = FOUND_ONE_INT_ZONE;
        *beg = (uchar)wb;
        *end = (uchar)we;
    }
F1Z_Ret:
    return ret_code;
}

uchar r_tail ( uchar lev)
{
uchar xtail=0, ltail, j, fl, tresh;
 ltail = ab.fullh / 5;

 for ( j = ab.fullw -1; j >= ab.midw; j--)
  {
    if (
        ( ab.top[j] > ab.midh ) &&
        ( ( ab.top[j-1] < ab.midh ) ||
          ( ( ab.top[j] > ab.top[j-1]) && ( ab.top[j-2] < ab.midh ) )
        )
       )
      { xtail = j; break; }
  }
 if ( ( xtail ) && ( abs (ab.top[xtail] - lev) <= ltail ) )
   return 1;
 tresh = ab.fullw/10;
 if ( tresh > 0 )
    tresh--;
 fl = monotonous_decrease( ab.l_abr, 1, (uchar)(ab.fullh - (ab.fullh/4)), &j, tresh );
 if ( fl == NOT_FOUND_MON_DECR )
    return 0;
 if ( ab.top[ab.fullw -1] > 3 )
    return 0;
 fl = monotonous_increase( ab.r_abr, ab.top[ab.fullw -1], (uchar)(ab.fullh - 1), &j, 0 );
 if ( fl != NOT_FOUND_MON_INCR )
    return 0;
 fl = monotonous_increase( ab.r_abr, (uchar)(j + 2), (uchar)(ab.fullh - 1), &ltail, 0 );
 if ( fl == FOUND_MON_INCR )
    return 1;
 return 0;
}


uchar rb_corner()
{
#define PNL_ROUND_RBC  10      // Round abris at right bottom corner

 uchar pen, shift;
 int16_t  fl, i1, i2, i3, i4, j1, j2, j3, j4;

 make_right_max();
 if (ab.fullw < 4 || ab.fullh < 4)
    return 0;	// too small for the 4 columns and rows looked at: no corner found
 i1=ab.fullh-1; i2=i1-1; i3=i2-1; i4=i3-1;
 j1=ab.fullw-1;
 shift = ( ab.fullw >> 2 );

 if ( ( (ab.bot[ab.fullw-1] - ab.bot[ab.fullw-shift])  > ab.midh  ) ||
      ( (ab.rmin1 < BOT_MIN_RGHT_S) && (ab.rmin2 > TOP_MIN_RGHT_S) ) )  // italic
    j1 = ab.fullw - shift;              // shift to left on 1/4 of width
 j2=j1-1; j3=j2-1; j4=j3-1;

   fl=0;


   if ( (ab.bot[j1] > ab.bot[j2]) &&
	(ab.bot[j2] > ab.bot[j3]) &&
	(ab.bot[j3] > ab.bot[j4]) )
      fl += 2;

  if ( (ab.bot[j1]  > ab.bot[j3]) && (ab.bot[j2]  > ab.bot[j4]) )
      fl +=1 ;

  if ( fl <= 1 ) goto Penalty;

  if ( (ab.r_abr[i1] > ab.r_abr[i2]) &&
    (ab.r_abr[i2] > ab.r_abr[i3]) &&
    (ab.r_abr[i3] > ab.r_abr[i4])     )
      fl += 2;
   if ( (ab.r_abr[i1] > ab.r_abr[i3]) &&
    (ab.r_abr[i2] > ab.r_abr[i4]) )
       fl += 1;

Penalty:
 pen = fl * PNL_ROUND_RBC;
 return pen;
}

uchar a_rb_corner( int16_t cur_p )
{
int16_t pnl_rbc, newprob;

 pnl_rbc = rb_corner();
 if ( ab.linh[ab.fullh-2] == 2 )          // the bottom abris likes letter 'a'
   pnl_rbc = ( (pnl_rbc >> 2) & 0xfe);
 newprob = cur_p - pnl_rbc;

 if (newprob <= 0 )
  newprob = 2;
 return( (uchar)newprob );
}

uchar round_rb_corner()
{
#define PNL_NOT_ROUND_RBC  10      // Penalty for not round
                                   //  abris at right bottom corner

 uchar pen;
 int16_t  st, bnd, prev, cur;

 pen = 0;
 bnd = ab.fullh - (ab.fullh >> 2) - 1;

 for ( st=4, cur=ab.fullh-1, prev=ab.fullh-2; ( cur>bnd && st>0); prev--, cur-- )
  {
    if ( ab.r_abr[cur] - ab.r_abr[prev] > 3 )
     { st = 4; continue; }
    if ( ab.r_abr[cur] - ab.r_abr[prev] < 0 )
     { st = 4; break; }
    if ( ab.r_abr[cur] == ab.r_abr[prev] ) continue;
    st --;
  }

  if ( ab.fullh < 22 )                                 st -= 2;
  if ( ( ab.fullh >= 22 ) && ( ab.fullh < 36 ))           st --;

  if ( st > 0 )  pen = st * PNL_NOT_ROUND_RBC;
 return pen;
}

 uchar test_bottom_corner( puchar abris, int16_t *size)
{

 uchar type;
 int16_t  pen, convex_st, concave_st, bnd, prev, cur;

 pen = 0; type = 0;
 bnd = ab.fullh - (ab.fullh >> 2) - 1;


 for ( cur=ab.fullh-1, prev=ab.fullh-2, concave_st = 0, convex_st=0;
       ( cur>bnd && abs(concave_st)<5 && convex_st < 5);
      prev--, cur-- )
  {
    if ( abris[cur] - abris[prev] > 3 )   // jump case - reset counters
     { concave_st = 0; convex_st = 0; continue; }
    if ( abris[cur] - abris[prev] < 0 )   // the sign of concave abris
     { concave_st --; continue; }
    if ( abris[cur] == abris[prev] )      // flat abris
     continue;
    convex_st ++;                         // the sign of convex abris
  }

  if ( ( concave_st != 0 ) && ( convex_st != 0 ) )
   {
    type = BC_SERIF;
    if ( concave_st + convex_st == 0 )
     {
      if ( convex_st - concave_st == 2 )
        type = BC_STRAIGHT_ANGLE;
      pen = 4;
     }
    else
      pen = abs ( concave_st + convex_st );
    pen = pen * PNL_FOR_SERIF_BC;
    goto TBC_Ret;
   }
  if ( convex_st > 0 )
   {
    type = BC_CONVEX;
    pen = convex_st * PNL_FOR_CONVEX_BC;
   }
  if ( concave_st < 0 )
   {
     type = BC_CONCAVE;
     pen = (-concave_st) * PNL_FOR_CONCAVE_BC;
   }
TBC_Ret:
  *size = pen;
  return type;
}

int16_t two_int_over_b2 ( cell *curc, int16_t *loc_2_int)
// This procedure determines the apperance two black intervals near 2nd base
// This procedure is used by discriminaters of follow letters: 'b', 'h' and 'd'
{
int16_t twoint, retpen, h14, i;
uchar  shift_from_top;

 retpen = 0;
 twoint = -1;
 shift_from_top = 1;                  // default shift from top of the box

 get_b_lines(curc,&ab.bases);

 i = ab.bases.b2 - ab.bases.b1;

 if ( ( curc->h > TALL_LETTER_bdh ) && ( i > DISTANCED_BASE_LINES ) )
   shift_from_top = ( curc->h >> 3 ) + 2;    // shift = 1/8 of full height

 if ( i > 2 )
   h14 = (ab.bases.b2 - curc->row);   // distance between second base line and
                                   // top of the box
 else
   h14 = ((curc->h - 2) >> 2) - 1;

// searching for the point where two black intervals take place in box
    for ( i = shift_from_top; i < curc->h; i++ )
     {
        if ( ( ab.linh[i] > 1 ) && ( ab.linh[i+1] > 1) )
        {
          // to avoid italic letters with small tail at top
          if ( ( ab.linh[i] == 2 ) &&
               ( curc->h > MEDIUM_LETTER_bdh ) &&
               ( curc->h <= TALL_LETTER_bdh ) &&
               ( ab.wid[i] - ab.sumh[i] < ( curc->h/10 ) ) )
            continue;
          else
            { twoint = i; break; }
       }
     }

 *loc_2_int = twoint;   // return resulting value
 if (twoint >= 0)  // place with 2 intervals has been found
 {
   if ( (i=h14 - twoint) > 1 )  // 2 intervals found above b2
   {
     i= (i<<3)/(ab.bases.b2 - ab.bases.b1);
     if (i >= (sizeof(pen_over_b2)/sizeof(pen_over_b2[0])))
       i = (sizeof(pen_over_b2)/sizeof(pen_over_b2[0]))-1;
     retpen += pen_over_b2[i];
   }
 }
 return retpen;
}

 int16_t Let_bint_index( char Let )
{
 switch (Let)
  {
   case 'a':   return 145;
   case 'h':   return 128;
   case 'b':   return 115;
   case 'd':   return 128;
   case 'o':   return 128;
   case 'R':   return 128;
   case 's':   return 110;
   default :   return ab.wint;
  }
}

constexpr auto GAP_MAX_SIZE = 128;
 int16_t gap_in_side(
       uchar from, uchar to, uchar code_func, int16_t tresh, uchar *flit)
{
int16_t retgap;
uchar fmax, fmin, xmax, xmin, i;
uchar *func;

   *flit = 0; retgap = 0;
   switch ( code_func )
    {
     case LEFT_S:
       func = ab.l_abr;
       break;
     case RIGHT_S:
       func = ab.r_abr;
       break;
     case TOP_S:
       func = ab.top;
       break;
     case BOTTOM_S:
       func = ab.bot;
       break;
     default: goto GIS_Ret;
    }
   // find extremum onto interval (from, to) of the func
   get_max_min ( func, from, to, &fmax, &fmin, &xmax, &xmin );
   if ( ab.ncells > 1 ) goto  GIS_AfterSideTest;
    for ( i = from; i < to - 1; i++ )
     {
       if ( abs ( func[i] - func[i+1] ) > tresh )
         retgap += abs ( func[i] - func[i+1] ) - tresh;
       if ( abs ( func[i] - func[i+2] ) > tresh )
         retgap += abs ( func[i] - func[i+2] ) - tresh;
       if ( abs ( func[i+1] - func[i+2] ) > tresh )
         retgap += abs ( func[i+1] - func[i+2] ) - tresh;
     }

GIS_AfterSideTest:
   if ( ( retgap == 0 ) && ( (fmax - fmin) > tresh ) )
   {
     if (code_func == RIGHT_S)
     {
      if ( xmax > xmin )     // incline as straight slash
       {
        *flit = 1;          // italic's flag
        retgap = fmax - func[xmax + 2] - 1;
       }
      if ( xmax < xmin )
       retgap =  fmax - func[xmax - 2] - 1;
     }
     if (code_func == LEFT_S)
     {
      if ( xmax < xmin )     // incline as straight slash
       {
        *flit = 1;          // italic's flag
        retgap = fmax - func[xmax - 2] - 1;
       }
      if ( xmax > xmin )     // incline as back slash
       retgap =  fmax - func[xmax + 2] - 1;
     }
     if ( retgap < 0 )  retgap = 0;
    }
  if ( retgap > GAP_MAX_SIZE ) retgap = GAP_MAX_SIZE;
GIS_Ret:
  return retgap;
}

void get_max_min ( puchar func, uchar from, uchar to,
                     puchar fmax, puchar fmin, puchar x_fmax, puchar x_fmin )
{
uchar i;

   for ( i=from, *fmax=0, *fmin=255; i < to; i++ )
    // find extremum onto interval (from, to) of the func:
    // maximum - most far from start; minimum - most near from start
    {
     if ( func[i] >= *fmax )    { *fmax = func[i]; *x_fmax = i; }
     if ( func[i] < *fmin )     { *fmin = func[i]; *x_fmin = i; }
    }
    return;
}

 uchar constancy_vally_lth (puchar func, uchar from, uchar to, uchar tresh)
{
uchar i, cvlth, fl, beg, end;

   cvlth = 0; fl = 0; beg = 0; end = 0;
   for ( i = from + 1; i < to - 1; i++, fl = 0 )
    {
      if ( abs(func[i+1] - func[i-1]) > tresh )
       fl++;
      if ( abs(func[i+1] - func[i]) > tresh )
       fl++;
      if ( abs(func[i-1] - func[i]) > tresh )
       fl++;
      if ( fl > 0 )
       {
         if ( beg > 0 )
           {
            if ( i - beg > 3)  break;
            else               beg = 0;
           }
         continue;
       }
      else
       {
        if ( beg > 0 )  continue;
        beg = i - 1;
       }
    }
   if ( beg )
    {
     end = i + 1;
     cvlth = end - beg;
    }
   return cvlth;
}

uchar monotonous_decrease
        ( puchar func, uchar from, uchar to, puchar last_decr, uchar tresh)
{
int16_t  delta;
uchar ret_code, smooth_sum, i;

    ret_code = FOUND_MON_DECR;
    for ( smooth_sum = 0, i = from; i < to - 1; i++ )
    {
        delta = func[i+1] - func[i];
        if ( delta > tresh )                     // function increasing
        {
            ret_code = NOT_FOUND_MON_DECR;
            *last_decr = i;
            break;
        }
        if ( abs(delta) <= tresh )
            smooth_sum ++;
    }
    if  ( smooth_sum == to - from - 1 )
        ret_code = SMOOTH_FUNC;
    return ret_code;
}

 uchar monotonous_increase
        ( puchar func, uchar from, uchar to, puchar last_incr, uchar tresh)
{
int16_t  delta;
uchar ret_code, smooth_sum, i;

    ret_code = FOUND_MON_INCR;
    for ( smooth_sum = 0, i = from; i < to - 1; i++ )
    {
        delta = func[i] - func[i+1];
        if ( delta > tresh )                     // function decreasing
        {
            ret_code = NOT_FOUND_MON_INCR;
            *last_incr = i;
            break;
        }
        if ( abs(delta) <= tresh )
            smooth_sum ++;
    }
    if  ( smooth_sum == to - from - 1 )
        ret_code = SMOOTH_FUNC;
    return ret_code;
}

 int16_t top_end_bottom_weights_delta()
{
uchar i, wto, wfrom;
int16_t  delta, wi, bot_sum, top_sum;

    wi = 1;
    wto = ab.midh - 1;

    if ( (ab.fullh & wi) == 1 )      // fullh is odd
        wfrom = ab.midh + 1;
    else                          // fullh is even
        wfrom = (uchar)ab.midh;

    for ( top_sum = 0, i = 0; i <= wto; i++ )
        top_sum += ab.sumh[i];

    for ( bot_sum = 0, i = wfrom; i < ab.fullh; i++ )
        bot_sum += ab.sumh[i];

    delta = top_sum - bot_sum;
    return delta;

}

 uchar new_prob( int16_t penalty )
{
uchar ret_prob;
int16_t wprob;

 wprob = ab.cprob - penalty;
 if ( wprob < 2 )
  ret_prob = 2;
 else
  ret_prob = (uchar)wprob;
 return ret_prob;
}

void construct_line_by_two_points( uchar x1, uchar y1, uchar x2, uchar y2 )
{
    x_beg   = MLTPLR * x1;
    y_beg   = MLTPLR * y1;
    delta_x = MLTPLR * abs( x1 - x2 );
    delta_y = MLTPLR * abs( y1 - y2 );
    if ( x1 >= x2 )
        orient = -1;
    else
        orient = 1;
    return;
}

int16_t get_x_coord( uchar y_coord )
{
	int16_t xc;
	//AK! add for no divide by zerro
		if ( delta_y )
					xc = x_beg + orient * ( (( (y_coord * MLTPLR) - y_beg ) * delta_x ) / delta_y );
			else
					xc = x_beg;
		return xc;
}

uchar test_against_convex( puchar func, uchar from, uchar to )
{
int16_t  x, i, dx;
uchar pen, cnt;
int32_t    total;

    pen = 0;
    total = 0;
    construct_line_by_two_points( func[from], from, func[to], to );
    for ( cnt = 0, i = from; i <= to; i++ )
    {
        x = get_x_coord( (uchar)i );
        if ( ( dx = abs(x - (MLTPLR * func[i])) ) > 0 )
        {
            total += dx;
            cnt ++;
        }
    }
    if ( cnt )
    {
        i = total / cnt;
        i = i / MLTPLR ;
        if ( i > 5 )
            i = 5;
        pen += pen_for_convex[i];
    }
    return pen;
}

