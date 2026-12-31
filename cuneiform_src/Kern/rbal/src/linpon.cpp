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

#include "status.h"
#include "cstr.h"
#include "linear.h"
thread_local static int16_t midcol;
thread_local static int16_t ncut_mult;
thread_local static int16_t killed_box;
thread_local static int16_t obsm;
thread_local static int16_t pen_up;
thread_local static int16_t pen_dn;
#include "ligas.h"
#include "linutil.h"
#include "tuner.h"

static int16_t fincells();
static void mutual_influence();

thread_local static int16_t sMALL_SIZE=SMALL_SIZE;  //NB 3.4.95


static void cell_position(CSTR_rast c);
int16_t if_dust(CSTR_rast C);

void   save_dust(void);
void   restore_dust(void);

extern uchar let_captype[];

thread_local static int16_t DPs, DPsf;

#ifdef __POS_PROT__
static FILE *ff;
static int16_t os2;
void p_prot(int16_t x)
{
  if (os2 & 2)
  {
    ff=fopen("os2.dbg","a");
    fprintf(ff,"%d ",x);
    if (x >= 9000)
       fprintf(ff,"\n");
    fclose(ff);
    return;
  }
  if ((os2 & 1) && (x>=10000))
  {
    ff=fopen("os2.dbg","a");
    fprintf(ff,"%d \n",x);
    fclose(ff);
    return;
  }
}
#endif




// установить c->cpos
static void cell_position(CSTR_rast c)
 {
 int16_t w,f, row;
 CSTR_rast_attr attr;

#ifdef __POS_PROT__
 os2 &= 1;
 if (
      (
        ((c->row==1667) && (c->col==491) && (rb_in.line_number==26) ) ||
        ((c->row==59) && (c->col==139) && (rb_in.line_number==1) )
      ) &&
      (c->vers[0].let=='y')
    )
    os2 |= 2;
#endif

 CSTR_GetAttr(c,&attr);
 if (bal.Nb2==-2)
 {
   attr.cpos=CSTR_p_large;
#ifdef __POS_PROT__
   p_prot(9002);
#endif

   CSTR_SetAttr(c,&attr);
   return;
 }

 attr.cpos=CSTR_p_all;
 row = attr.row - bal.minrow - attr.bdiff;

 f=0;
 if (bal.Nb1!=-1)
 {
  if (row < (bal.bbs1+bal.bbs2)/2)
  {
#ifdef __POS_PROT__
    p_prot(2);
#endif
    attr.cpos=CSTR_p_large+CSTR_p_Q+CSTR_p_Ql+CSTR_p_ex;
  }
  else
   {
	attr.cpos-=CSTR_p_large+CSTR_p_Q+CSTR_p_Ql+CSTR_p_ex;
	f=1;
#ifdef __POS_PROT__
    p_prot(3);
#endif
   }
 }

 if (!f && bal.Nb2!=-1)
 {
  if ((w=row-bal.bbs2)>-2)
  {
	  attr.cpos &= CSTR_p_small+CSTR_p_low;
#ifdef __POS_PROT__
	  p_prot(4);
#endif
  }
  else
   if (w<-4)
   {
	   attr.cpos &= CSTR_p_all-CSTR_p_small-CSTR_p_low;
#ifdef __POS_PROT__
		p_prot(5);
#endif
   }
 }

 if (bal.Nb3!=-1)
  {
  f=0;
  if ((w=row+attr.h-bal.bbs3)>0)
  {
   if (w>=4) { attr.cpos &= CSTR_p_all-CSTR_p_large-CSTR_p_small-CSTR_p_ex;
#ifdef __POS_PROT__
   p_prot(6);
#endif
  }
  else
  {
    if (w>2)
	{
		attr.cpos &= CSTR_p_all-CSTR_p_low-CSTR_p_Ql-CSTR_p_ex;
#ifdef __POS_PROT__
        p_prot(7);
#endif
    }
    else
	{
		attr.cpos &= CSTR_p_large+CSTR_p_small+CSTR_p_t;
#ifdef __POS_PROT__
        p_prot(8);
#endif
    }
    f=1;
    }
   }
  else
  {
   if (w>=-2)
   {
	   attr.cpos &= CSTR_p_large+CSTR_p_small+CSTR_p_t;
#ifdef __POS_PROT__
   p_prot(9);
#endif
   }
   else
   {
    if (w>=-4)
	{
		attr.cpos &= CSTR_p_large+CSTR_p_small+CSTR_p_t+CSTR_p_ex;
#ifdef __POS_PROT__
		p_prot(10);
#endif
    }
    else
	{
		attr.cpos &= CSTR_p_ex;
#ifdef __POS_PROT__
		p_prot(11);
#endif
    }
   }
   f=1;
  }

  if (!f && bal.Nb4!=-1)
  {
#ifdef __POS_PROT__
   p_prot(121);
#endif
   if (row+attr.h-bal.bbs4>-3)
   {
	   attr.cpos &= CSTR_p_low+CSTR_p_Ql+CSTR_p_bra;
#ifdef __POS_PROT__
		p_prot(122);
#endif
   }
   else
   {
	   attr.cpos &= CSTR_p_all-CSTR_p_Ql-CSTR_p_low;
#ifdef __POS_PROT__
		p_prot(13);
#endif
   }
  }
  if (!attr.cpos)
  {
	  attr.cpos=CSTR_p_large;
#ifdef __POS_PROT__
	  p_prot(14);
#endif
  }
 }

#ifdef __POS_PROT__
 p_prot(9000+attr.cpos);
#endif

 CSTR_SetAttr(c,&attr);
}
 /*********************************
 **********************************/
/************

 <upper_type> * 16 + <down_type>
 upper_types:
        1: large  -    l
        2:   small ("ps" size) at bs2
        3:   t [ ] { }
        4:   ( )
        5:   g, p -- bs2 or upper
        10 = 2+8: j, y -- at bs2, not a "ps" size
        0:   free

 down_types :	1: at base-3 lst
		2: sunk      dQ
		3: p         dqQ(
		4: !?
		5: []{}	     qQ(
		6: ()f       lower than bbs3 or at bbs3
		0: free
************/

//   	       b1   b2   b3   b4   b5   b6   b7   b8   b9   ba   bb   bc   bd   be bf c0
//             fi   fl   ff   ffi  rt   ri   %    %   ffl    i.   j.   !.   ?.

//              &    $    /    %    (    ) +    !    #    {    }
//

//   o    p    q    r    s    t    u    v    w    x    y    z
//
//

// NON-FAX penalties

#ifdef PEN_TAB
static unsigned char ptu113[9][9] =
  {
       0,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=0
       0,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=1
      64,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=2

     240, 54,  0,  0,
                       0,  0,  0,  0,  0,  // dist (b2-b1)=3
//           |
     240,110, 36,  0,  0,
                           0,  0,  0,  0,  // dist (b2-b1)=4
//             |
     240,130, 96, 36,  0,  0,
                               0,  0,  0,  // dist (b2-b1)=5
//               |
     240,140, 48, 36, 12,  0,  0,
                                   0,  0,  // dist (b2-b1)=6
//                 |
     240,170, 64, 48, 32, 12,  0,  0,
                                       0,  // dist (b2-b1)=7
//                   |
     240,180, 80, 54, 36, 24, 12,  0,  0   // dist (b2-b1)=8
//                     |
  };
// small above b2
static unsigned char ptu213[9][9] =
  {
       0,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=0
       0,  0,240,240,240,240,240,240,240,  // dist (b2-b1)=1
       0,  0,128,240,240,240,240,240,240,  // dist (b2-b1)=2
       0,  0, 96,240,240,240,240,240,240,  // dist (b2-b1)=3
       0,  0, 64,170,240,240,240,240,240,  // dist (b2-b1)=4
       0,  0, 24,140,180,240,240,240,240,  // dist (b2-b1)=5
       0,  0, 18,128,180,180,240,240,240,  // dist (b2-b1)=6
       0,  0, 12, 96,140,180,240,240,240,  // dist (b2-b1)=7
       0,  0, 12, 54,128,140,180,240,240   // dist (b2-b1)=8
  };
static unsigned char ptust113[9][9] =
  {
       0,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=0
       0,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=1
      64,  0,  0,  0,  0,  0,  0,  0,  0,  // dist (b2-b1)=2

     240, 54,  0,  0,
                       0,  0,  0,  0,  0,  // dist (b2-b1)=3

     240,140, 36,  0,  0,
                           0,  0,  0,  0,  // dist (b2-b1)=4

     240,170,132, 36,  0,  0,
                               0,  0,  0,  // dist (b2-b1)=5
     240,180,140,128, 12,  0,  0,
                                   0,  0,  // dist (b2-b1)=6
     240,180,150,132, 54, 12,  0,  0,
                                       0,  // dist (b2-b1)=7
     240,220,170,140,128, 24, 12,  0,  0   // dist (b2-b1)=8
  };
#else
// large below b1     if b2-b1 > 8 --> prorated to (b2-b1)/8
thread_local static unsigned char ptu1138[9]={0,0,12,24,54,96,140,180,240};
thread_local static unsigned char ptu1136[9]={0,12,36,128,240,240,240,240};
thread_local static unsigned char ptu1130[9]={0,12,48,240,240,240,240};
// small above b2     (prorated to (b2-b1)/8
thread_local static unsigned char ptu2138[9]={0,12,50,180,240,240,240,240};
//static unsigned char ptu2136[9]={0,12,80,140,240,240,240,240};
thread_local static unsigned char ptu2136[9]={0,12,70,120,240,240,240,240};
thread_local static unsigned char ptu2135[9]={0,12,48,240,240,240,240,240};
#endif


thread_local static unsigned char ptu12[8]={0,20,100,240,240,240,240,240};
// too small: prorated to Ps/16
thread_local static unsigned char ptu22[8]={0,0,12,36,72,128,180,240};
// 940123 TRY TO: static unsigned char ptu22[8]={0,0,36,80,128,180,220,240};
thread_local static unsigned char ptu22p[8]={240,180,120,96,64,32,0,0};
/////////  static unsigned char ptu3[8]={112,48,16,0,0,0,0,0};
thread_local static unsigned char ptu3[6][4] =
// 't' penalty depends on j=(b2-b1) and i=(b2-top)
 {  0,0,0,0,
    0,0,0,0,
    48,0,0,0,
    64,0,0,0,
    96,24,8,0,
    112,48,16,0
 };
thread_local static unsigned char ptu4[8]={112,80,20,0,0,0,0,0};
thread_local static unsigned char ptd1[8]={0,0,20,40,80,100,140,240};
thread_local static unsigned char ptd2[8]={0,0,0,0,20,40,60,80};
thread_local static unsigned char ptd3[8]={240,100,20,0,0,0,0,0};
thread_local static unsigned char ptd6[8]={0,0,20,80,120,140,240,240};
thread_local static unsigned char ptd7[8]={140,20,0,0,0,0,0,0}; //  ж й ¤

thread_local static int16_t  top, bot, db, bs1, bs2, bs3, bs4;

// The penalties are applied to the weight; 0: they are too high.
static int16_t penalized(int16_t wp, uchar arg)
{
   const int16_t dps=pen_dn+pen_up;
   wp=wp-dps;

   // trscut  = 36 ---> penalty enough to cut at iterations
   if ((!arg)  && (dps > TRSCUT)) return 0;

   // trsweak = 70 ---> result (obtained by penalty trspnlt > 120))
   if ((wp <= 0) || ((wp < TRSWEAK) && (dps > TRSPNLT))) return 0;
   return wp;
}

// Penalties of chr by the lower line of the cell; false: chr can't stand there.
static bool pen_down_u(uchar chr, const CSTR_rast_attr &attr, int16_t dn, int16_t b3, int16_t b4, int16_t &bsi)
{
  int16_t  i, j;

   switch (dn)
   {
   case 0: break;
   case 1:
    if (bal.Nb3<=0) break;
    bsi=i=bot-b3; j=cpsu(abs(i));
    if (j > 7) return false;
    pen_dn=ptd1[j];
    break;
   case 2:
    if (bal.Nb3>0 )            // OLEG for under cells
    {
		if (cpsau(bot-b3+((attr.flg_new & CSTR_fn_under)?1:0)) < 3)
	     return false;
	}
    if (bal.Nb4<=0)
		break;
    if ((i=cpsu(b4-bot)) < 0)
		break;
    if (i > 7)
		return false;
    pen_dn=ptd2[i];
	break;
   case 3:
   case 5:
    if (bal.Nb3<=0) break;
    if ((i=cpsu(bot-b3)) < 0) return false;
    if (i > 7) break;
    if (memchr("[]{}",chr,4) && i < 7)	// (ptd3 has 8: i++ at 7 read past it)
     i++;
    pen_dn=ptd3[i]; break;
   case 4:
    if (bal.Nb3>0)
     { if (cpsau(bot-b3) > 3) return false; }
    if (bal.Nb4>0)
     { if (cpsu(b4-bot) < 4) return false; }
    break;
   case 6:  /* at bbs3 or lower */
    if (bal.Nb3 <= 0 ) break;
    i=bot-b3;
    if (i >= 0) break;
    j=cpsu(-i);
    if (j > 7) return false;
    pen_dn=ptd6[j];
    break;
   case 7: // Valdemar slightly lower bbs3 ж ¤ й
   if (bal.Nb3<=0)
	   break;
   if ((i=cpsu(bot-b3)) < 0)
	   return false;
   if (i > 7) break;
   pen_dn=ptd7[i]; break;
  } // switch DOWN
  return true;
}

// The same by the upper line; bsi: how much lower than b3 the cell is.
static bool pen_upper_u(uchar chr, uchar dflag, const CSTR_rast_attr &attr, int16_t up, int16_t bsi,
		int16_t b1, int16_t b2, int16_t b3)
{
  unsigned char pen_upr;
  int16_t  i, j, ib2;

   switch (up)
   {
   case 0: break;
   case 1:       // large
    if (bal.Nb1>0)   // b1 known
    {
      i=top-b1;
      if (i<=0) break;
      else
      {
        if (bsi > 0)
          { b1+=bsi; b2+=bsi; i-=bsi;
            if (i<=0) break;
          }
      }
      ib2 = b2-top;
      if (ib2 <= 0) return false;
      j=b2-b1;
#ifdef PEN_TAB
      j=b2-b1;
      if (j > 8)
      {
        i = ib2*8/j;
        if (i > 7) break;
        if  (MEMCHR("lILf",chr,4))
          pen_up = ptust113[8][i];
        else
          pen_up = ptu113[8][i];
        break;
      }
      if (ib2 > 8) break;
      pen_up = ptu113[j][ib2];
      break;
#else
      if (j > 7)
      {
        i=i*8/j;     // scaled in 1/8 bbs2--bbs1
        if (i>7) return false;
        pen_up=ptu1138[i];
        break;
      }
      if (j > 5)
      {
        i=i*6/j;     // scaled in 1/8 bbs2--bbs1
        if (i>7) return false;
        pen_up=ptu1136[i];
        break;
      }
      if (i > 7) return false;
      pen_up=ptu1130[i];
      break;
#endif
    } // NB1 known

    if (bal.Nb2<=0) break;
    if ((i=cpsu(top-b2)+4) <= 0)
		break;  // Valdemar: what is bsi ?
    if (bsi > 0 && language != PUMA_LANG_RUSSIAN)
		i=cpsu(top-b2-bsi)+4;
    if (i <= 0)
		break;
    if (i > 5)
		return false;
    pen_up=ptu12[i];
	break;

   case 2:
    if ((bal.Nb1<=0) && (bal.Nb2<=0)) return false;
    i = (bot-top)-(b3-b2);    // must be of "Ps" size
    if (abs(i) < 2) break;    // OK !!
    // too small - penalize as is; i==2 allow round
    if (i == 2 && (dflag & c_df_round))
		break;
    // fall through

   case 10:  // at bs2
    if ((bal.Nb1<=0) && (bal.Nb2<=0)) return false;
    if ((attr.difflg & CSTR_db_up)  && (attr.h < bal.Ps))     // small, base corrected "up"
      { b1+=1; b2+=1; b3+=1;}
    if ((attr.difflg & CSTR_db_down)  && (attr.h > bal.Ps))     // tall, base corrected "down"
      { b1-=1; b2-=1; b3-=1;}
    if (bal.Nb1>0)
    { if ((i=top+top-b1-b2) < 0)
        { if (bsi >= 0)  return false;
          if (i+bsi+bsi < 0) return false;
        }
    }
    if (bal.Nb2<=0)
    {
      if ((b3-(b3-b1)*2/5) <= top)
	  {
		  pen_up=120;
		  break;
	  }

      i = b3-top;   // compare to Ps
      if (i < 0) return false;
      i = i*8/bal.Ps;
      if (i > 7) break;
      pen_up=ptu22p[i];
      break;
    }
    if ((i=top-b2) > 0)      // too small
    {
      i = i*16/bal.Ps;     // penalize prorated to Ps
      if (i>7) return false;
      pen_up=ptu22[i];
      break;
    }
    j=b2-b1;
    i = -i;
    if ( dflag & c_df_round ) i--;
#ifdef PEN_TAB
    if (j > 8)
    {
      i = i*8/j;
      if (i > 7) return false;
      pen_up = ptu213[8][i];
      break;
    }
    if (i > 7) return false;
    pen_up = ptu213[j][i];
    break;
#else
    if (i < 3) break;
    if (j > 7)  // may use b1...b2 as a scale
    {
      i=i*8/j;     // scaled in 1/8 bbs2--bbs1
      if (i>7) return false;
      pen_up=ptu2138[i];
      pen_upr=i ? ptu2138[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    else if (j > 5)        // may use b1...b2 as a scale
    {
      i=i*6/j;     // scaled in 1/8 bbs2--bbs1
      if (i>7) return false;
      pen_up=ptu2136[i];
      pen_upr=i ? ptu2136[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    else
    {
      if (i > 7) return false;
      pen_up=ptu2135[i];
      pen_upr=i ? ptu2135[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    // 93.01.27
    if ((dflag & c_df_round)  && (i > 1))
    {
    ///  && (pen_up >= 20)) pen_up -= 20;
      pen_up = (pen_up + pen_upr) /2;
    }
#endif
    break;

    case 3:
    i=cpsu(b2-top);
    if (i < 0)
    {
      if (bsi <= 0) return false;
      i=cpsu(b2+bsi-top);
      if (i < 0) return false;
    }
    j = b2-b1;
    if (i <= 3)
    { int j1;
      j1 = (j <= 5)? j:5;
      if (j1 < 0) j1 = 0;	// b2 above b1: not a row of the table
      pen_up=ptu3[j1][i];
    }
    if ((bal.Nb1>0) && (j > 5) && (top <= (b1+2)))
    pen_up+=4;   /* prevent too tall 't'  */
    break;

    case 4:
     if (bal.Nb1>0)
      { if ((i=top+top-b1-b2) < 0) break; }
     if (bal.Nb2<=0) break;
     if ((i=cpsu(b2-top)) < 0)
       {
	if (bsi <= 0) return false;
    i=cpsu(b2+bsi-top);
	if (i < 0) return false;
       }
     if (i > 4) break;
     pen_up=ptu4[i]; break;

    case 5:   // 'g'
     if (bal.Nb2<=0)
     {
       //if (bbsm <= top)  pen_up=120;
       if ((b3-(b3-b1)*2/5) <= top) pen_up=120;
       if (b1-top >= 1) pen_up=4;
       break;
     }
     i=b2-top;
     if ((i < 0) && (bsi > 0))  i+=bsi;
     if ((i=top-b2) > 0)      // too small
     {
       i = i*16/bal.Ps;     // penalize prorated to Ps
       if (i>7) return false;
       pen_up=ptu22[i];
       break;
     }
   } // switch UP
  return true;
}

// возвращается новая оценка для chr. Старая - wp
// С - только для атрибутов!
int16_t cut_by_posu(CSTR_rast C, uchar chr, int16_t wp, uchar flg, uchar arg)
{
  uchar dflag;
  int16_t  up, dn;
  int16_t  bsi, b1, b2, b3, b4;
  CSTR_rast_attr attr;

  CSTR_GetAttr(C, &attr);

  // Nick 31.01.2001
  // Если базовые линии - совершенно ненадежны, ничего по
  // ним не резать !
  if( (bal.Nb1 == 128 || bal.Nb1 <=0) && (bal.Nb2 == 128 || bal.Nb2 <=0) &&
	  (bal.Nb3 == 128 || bal.Nb3 <=0)
     )
	 return wp;

  if (flg==1)
  {
    top=attr.row-bal.minrow;
	bot=top+attr.h;
    db=attr.bdiff;
    def_locbas(C);
    b1=bal.bbs1+db; b2=bal.bbs2+db; b3=bal.bbs3+db; b4=bal.bbs4+db;
  }
  else
  {
    b1=bs1; b2=bs2; b3=bs3; b4=bs4;
  }

  up = rb_in.let_linpos[chr];
  if (up==0)
  {
    if ((chr=='<' || chr=='>') && (bot<=(b2+b3)/2 ||
		9*attr.h>10*(b3-b1)) ||
        chr=='@' && attr.h<b3-b2
		)
     return 0;
    return wp;
  }
  dn=up & 15; up >>= 4;
  dflag = rb_in.let_lindef[chr];
   pen_up=pen_dn=0;

   if (bal.all_caps)
   {
     // letters with twins --> penalize to allow context to overrule
     if (is_lower(chr) && twin(chr))
	 {
		 pen_up=12;
		 return penalized(wp, arg);
	 }

     // p is less solid
     if (chr=='p')
	 {
		 pen_up = 24;
		 return penalized(wp, arg);
	 }

     // smalls are forbidden
     if (rb_in.let_linshape[chr] & 8)
		 pen_up = 140;   // small - penalize deadly
    /*******************************************
     // 940125  not too small
      i = b3-top;   // compare to Ps
      if (i < 0) goto cut;
      i = i*8/Ps;
      if (i <= 7)
        pen_up=ptu22p[i];
    **********************************************/
     return penalized(wp, arg);
   }
   bsi=0;
   if (!pen_down_u(chr, attr, dn, b3, b4, bsi))
     return 0;
   if ((bal.Nb1 > 0 || bal.Nb2 > 0) &&
       !pen_upper_u(chr, dflag, attr, up, bsi, b1, b2, b3))
     return 0;
   return penalized(wp, arg);
}


// FAX 100*200 penalties
// large below b1     (prorated to (b2-b1)/8; /6 /4
// static unsigned char ptu1138[9]={0,0,12,24,54,96,140,180,240};
   thread_local static unsigned char ftu1138[9]={0,0,0,12,24,44,76,120,180};
// static unsigned char ptu1136[9]={0,12,36,128,240,240,240,240};
   thread_local static unsigned char ftu1136[9]={0,0,12,26,100,180,240,240};
// static unsigned char ptu1130[9]={0,12,48,240,240,240,240};
   thread_local static unsigned char ftu1130[9]={0,0,12,28,180,240,240,240};
// small above b2     (prorated to (b2-b1)/8
/*****************
// static unsigned char ptu2138[9]={0,12,80,180,240,240,240,240};
   static unsigned char ftu2138[9]={0,0,12,60,180,240,240,240};
// static unsigned char ptu2136[9]={0,12,128,240,240,240,240,240};
   static unsigned char ftu2136[9]={0,0,12,80,180,240,240,240};
// static unsigned char ptu2135[9]={0,12,48,240,240,240,240,240};
   static unsigned char ftu2135[9]={0,0,12,28,140,240,240,240};
****************/
// static unsigned char ptu2138[9]={0,12,50,180,240,240,240,240};
   thread_local static unsigned char ftu2138[9]={0,0,12,60,180,240,240,240};
// static unsigned char ptu2136[9]={0,12,80,140,240,240,240,240};
   thread_local static unsigned char ftu2136[9]={0,0,12,80,140,240,240,240};
// static unsigned char ptu2135[9]={0,12,48,240,240,240,240,240};
   thread_local static unsigned char ftu2135[9]={0,0,12,28,140,240,240,240};

// static unsigned char ptu12[8]={0,20,100,240,240,240,240,240};
   thread_local static unsigned char ftu12[8]={0,20,100,240,240,240,240,240};
// too small: prorated to Ps/16
// static unsigned char ptu22[8]={0,0,12,36,72,128,180,240};
   thread_local static unsigned char ftu22[8]={0,0,12,36,72,128,180,240};
// static unsigned char ptu3[8]={112,48,16,0,0,0,0,0};
//   static unsigned char ftu3[8]={48,16,0,0,0,0,0,0};
thread_local static unsigned char ftu3[6][4] =
// 't' penalty depends on j=(b2-b1) and i=(b2-top)
 {  0,0,0,0,
    0,0,0,0,
    4,0,0,0,
    12,0,0,0,
    24,8,0,0,
    48,16,0,0
 };

// static unsigned char ptu4[8]={112,80,20,0,0,0,0,0};
   thread_local static unsigned char ftu4[8]={80,20,0,0,0,0,0,0};
// static unsigned char ptd1[8]={0,0,20,40,80,100,140,240};
// 940329   static unsigned char ftd1[8]={0,0,0,20,40,80,100,140};
   thread_local static unsigned char ftd1[8]={0,0,0,20,40,60,80,140};
// static unsigned char ptd2[8]={0,0,0,0,20,40,60,80};
   thread_local static unsigned char ftd2[8]={0,0,0,0,20,40,60,80};
// static unsigned char ptd3[8]={240,100,20,0,0,0,0,0};
   thread_local static unsigned char ftd3[8]={240,100,20,0,0,0,0,0};
// static unsigned char ptd6[8]={0,0,20,80,120,140,240,240};
   thread_local static unsigned char ftd6[8]={0,0,0,20,60,100,120,240};

// Penalties of chr by the lower line of the cell; false: chr can't stand there.
static bool pen_down_f(uchar chr, const CSTR_rast_attr &attr, int16_t dn, int16_t b3, int16_t b4, int16_t &bsi)
{
  int16_t  i, j;

   switch (dn)
   {
   case 0: break;
   case 1:
    if (bal.Nb3<=0) break;
    bsi=i=bot-b3; j=cpsf(abs(i));
    if (j > 7) return false;
    pen_dn=ftd1[j];
    break;
   case 2:
    if (bal.Nb3>0)
     { if (cpsf1(bot-b3) < 3) return false; }
    if (bal.Nb4<=0) break;
    if ((i=cpsaf(b4-bot)) < 0) break;
    if (i > 7) return false;
    pen_dn=ftd2[i]; break;
   case 3:
   case 5:
    if (bal.Nb3<=0) break;
    if ((i=cpsf(bot-b3)) < 0) return false;
    if (i > 7) break;
    if (memchr("[]{}",chr,4) && i < 7)	// (ftd3 has 8, as in pen_down_u)
     i++;
    pen_dn=ftd3[i]; break;
   case 4:
    if (bal.Nb3>0)
     { if (cpsf2(bot-b3) > 3) return false; }
    if (bal.Nb4>0)
     { if (cpsaf(b4-bot) < 4) return false; }
    break;
   case 6:  /* at bbs3 or lower */
    if (bal.Nb3 <= 0 ) break;
    i=bot-b3;
    if (i >= 0) break;
    j=cpsf(-i);
    if (j > 7) return false;
    pen_dn=ftd6[j];
    break;
   } // switch DOWN
  return true;
}

// The same by the upper line; bsi: how much lower than b3 the cell is.
static bool pen_upper_f(uchar chr, uchar dflag, const CSTR_rast_attr &attr, int16_t up, int16_t bsi,
		int16_t b1, int16_t b2, int16_t b3)
{
  unsigned char pen_upr;
  int16_t  i, j;

  switch (up)
  {
   case 0: break;
   case 1:       // large
    if (bal.Nb1>0)   // b1 known
    {
      i=top-b1;
      if (i<=0) break;
      else
      {
        if (bsi > 0)
          { b1+=bsi; b2+=bsi; i-=bsi;
            if (i<=0) break;
          }
      }
      if (top>=b2) return false;
      j=b2-b1;
      if (j > 7)
      {
        i=i*8/j;     /* scaled in 1/8 bbs2--bbs1 */
        if (i>7) return false;
        pen_up=ftu1138[i];
        break;
      }
      if (j > 5)
      {
        i=i*6/j;     /* scaled in 1/8 bbs2--bbs1 */
        if (i>7) return false;
        pen_up=ftu1136[i];
        break;
      }
      if (i > 7) return false;
      pen_up=ftu1130[i];
      break;
    }
    if (bal.Nb2<=0) break;
    if ((i=cpsf(top-b2)+4) <= 0) break;
    if (bsi > 0)  i=cpsf(top-b2-bsi)+4;
    if (i <= 0) break;
    if (i > 5) return false;
    pen_up=ftu12[i]; break;

   case 2:
    if ((bal.Nb1<=0) && (bal.Nb2<=0)) return false;
    i = (bot-top)-(b3-b2);    // must be of "Ps" size
    if (abs(i) < 2) break;    // OK !!
    // too small - penalize as is; i==2 allow round
    if (i == 2 && (dflag & c_df_round)) break;
    // fall through

   case 10:  // at bs2
    if ((bal.Nb1<=0) && (bal.Nb2<=0)) return false;
    if ((attr.difflg & CSTR_db_up)  && (attr.h < bal.Ps))     // small, base corrected "up"
      { b1+=1; b2+=1; b3+=1;}
    if ((attr.difflg & CSTR_db_down)  && (attr.h > bal.Ps))     // tall, base corrected "down"
      { b1-=1; b2-=1; b3-=1;}
    if (bal.Nb1>0)
    { if ((i=top+top+2-b1-b2) < 0)
        { if (bsi >= 0)  return false;
          if (i+bsi+bsi < 0) return false;
        }
    }
    if (bal.Nb2<=0)
    {
      //if (bbsm <= top)  pen_up=120;
      if ((b3-(b3-b1)*2/5) <= top) pen_up=120;
      break;
    }
    if ((i=top-b2) > 0)      // too small
    {
      i = i*16/bal.Ps;     // penalize prorated to Ps
      if (i>7) return false;
      pen_up=ftu22[i];
      break;
    }
    j=b2-b1;
    i = -i;
    //93.01.27if (i && (dflag & CSTR_df_round)) i--;
    if (i < 2) break;
    // if (i==2)
    // { pen_up = 12; break; }
    if (j > 7)        // may use b1...b2 as a scale
    {
      i=i*8/j;     /* scaled in 1/8 bbs2--bbs1 */
      if (i>7) return false;
      pen_up=ftu2138[i];
      pen_upr=i ? ftu2138[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    else if (j > 5)        // may use b1...b2 as a scale
    {
      i=i*6/j;     /* scaled in 1/8 bbs2--bbs1 */
      if (i>7) return false;
      pen_up=ftu2136[i];
      pen_upr=i ? ftu2136[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    else
    {
      if (i > 7) return false;
      pen_up=ftu2135[i];
      pen_upr=i ? ftu2135[i-1] : 0;	// i may scale down to 0 (used only for i > 1)
    }
    // 93.01.27
    if ((dflag & c_df_round)  && (i > 1))
    {
    ///  && (pen_up >= 20)) pen_up -= 20;
      pen_up = (pen_up + pen_upr) /2;
    }
    //// if ((pen_up >= 20) && (dflag & CSTR_df_round)) pen_up -= 20;
    break;

    case 3:
     i=cpsf(b2-top);
     if (i < 0)
     {
       if (bsi <= 0) return false;
       i=cpsf(b2+bsi-top);
       if (i < 0) return false;
     }
    // if ((i < 8) && ((b2-b1) > 3))
    //   pen_up=ftu3[i];
    j = b2-b1;
    if (i <= 3)
    { int j1;
      j1 = (j <= 5)? j:5;
      if (j1 < 0) j1 = 0;	// b2 above b1: not a row of the table
      pen_up=ftu3[j1][i];
    }
    //if ((Nb1>0) && (j > 4) && (top <= (b1+2)))
    if ((bal.Nb1>0) && (j > 5) && (top <= (b1+2)))
      pen_up+=4;   /* prevent too tall 't'  */
    break;

    case 4:
     if (bal.Nb1>0)
      { if ((i=top+top-b1-b2) < 0) break; }
     if (bal.Nb2<=0) break;
     if ((i=cpsf(b2-top)) < 0)
       {
	if (bsi <= 0) return false;
    i=cpsf(b2+bsi-top);
	if (i < 0) return false;
       }
     if (i > 4) break;
     pen_up=ftu4[i]; break;

    case 5:   // 'g'
     if (bal.Nb2<=0)
     {
       //if (bbsm <= top)  pen_up=120;
       if ((b3-(b3-b1)*2/5) <= top) pen_up=120;
       if (b1-top >= 1) pen_up=4;
       break;
     }
     i=b2-top;
     if ((i < 0) && (bsi > 0))  i+=bsi;
     if ((i=top-b2) > 0)      // too small
     {
       i = i*16/bal.Ps;     // penalize prorated to Ps
       if (i>7) return false;
       pen_up=ftu22[i];
       break;
     }
   } // switch UP
  return true;
}

// для факса
// возвращается новая оценка для chr. Старая - wp
// С - только для атрибутов!
int16_t cut_by_posf(CSTR_rast C, uchar chr, int16_t wp, uchar flg, uchar arg)
{
  uchar dflag;
  int16_t  up, dn;
  int16_t  bsi, b1, b2, b3, b4;
  CSTR_rast_attr attr;

  CSTR_GetAttr(C,&attr);

  if (flg==1)
  {
    top=attr.row-bal.minrow;
	bot=top+attr.h;
    db=attr.bdiff;
    def_locbas(C);
    b1=bal.bbs1+db; b2=bal.bbs2+db; b3=bal.bbs3+db; b4=bal.bbs4+db;
  }
  else
  {
	  b1=bs1; b2=bs2; b3=bs3; b4=bs4;
  }

  up = rb_in.let_linpos[chr];
  if (up==0)
  {
    if ((chr=='<' || chr=='>') && (bot<=(b2+b3)/2 || attr.h>=b3-b1))
     return 0;
    return wp;
  }
  dn=up & 15; up >>= 4;
  dflag = rb_in.let_lindef[chr];
   pen_up=pen_dn=0;
   if (bal.all_caps)
   {
     // letters with twins --> penalize to allow context to overrule
     if (is_lower(chr) && twin(chr)) { pen_up=12; return penalized(wp, arg); }
     // p is less solid
     if (chr=='p') { pen_up = 24; return penalized(wp, arg); }
     // smalls are forbidden
     if (rb_in.let_linshape[chr] & 8) pen_up = 140;   // small - penalize deadly
     return penalized(wp, arg);
   }
   bsi=0;
   if (!pen_down_f(chr, attr, dn, b3, b4, bsi))
     return 0;
   if ((bal.Nb1 > 0 || bal.Nb2 > 0) &&
       !pen_upper_f(chr, dflag, attr, up, bsi, b1, b2, b3))
     return 0;
   return penalized(wp, arg);
}

int16_t cut_by_pos(CSTR_rast C, uchar chr, int16_t wp, uchar flg, uchar arg)
{
  if (rb_in.actual_resolution > 64 )
  {
    DPs  = (bal.Ps  * 300 )/ rb_in.actual_resolution;
    DPsf = (bal.Psf * 300 )/ rb_in.actual_resolution;
    if( DPs<1  ) DPs=1;
    if( DPsf<1 ) DPsf=1;
  }
  else
  {
	  DPs = bal.Ps; DPsf = bal.Psf;
  }

  if( rb_in.no_linpen )
    return wp;
  else if (rb_in.fax1x2)
    return cut_by_posf(C, chr, wp, flg, arg);
  else
    return cut_by_posu(C, chr, wp, flg, arg);
}

static bool has_other_than_sticks(CSTR_rast C)
{
 UniVersions vers;

 CSTR_GetCollectionUni(C,&vers);
 for(int i=0;i<vers.lnAltCnt;i++)
 {
   const uchar chr = vers.Alt[i].Liga;
   if(! memchr("LTJ()<>[]trI1l!/",chr,16) && (chr!=liga_i) &&
      !(language == PUMA_LANG_TURKISH &&  // 30.05.2002 E.P.
        (chr==i_sans_accent||chr==II_dot_accent)
       ) &&
      (chr!=liga_inv_exm)
     )
     return true;
 }
 return false;
}

// проверить - изменить оценки версий по БЛ
int16_t levcut(CSTR_rast C, int16_t arg)
{
 int16_t ncut, nalive, wp, np;
 int16_t pold, pnew, flcv;
// version  *v0;
 uchar  chr, surviver;
 UniVersions vers;
 int i;
 CSTR_rast_attr attr;

 CSTR_GetAttr(C,&attr);

 top=attr.row-bal.minrow;
 bot=top+attr.h;
 db=attr.bdiff;

 flcv = 0;
 nalive=ncut=0;

// v0=C->vers;
// if (v0->let == bad_char)
//	 return 0;  // bad cell
 CSTR_GetCollectionUni(C,&vers);
 if( vers.lnAltCnt <= 0 )
	 return 0;

 bal.ntot_cells++;
 attr.bas_acc &= ~CSTR_ba_killed;
 CSTR_SetAttr(C,&attr);

 if( arg && (attr.flg & CSTR_f_solid))
	 return 0; // Valdemar 12-21-95 08:35pm

 def_locbas(C);
 bs1=bal.bbs1+db; bs2=bal.bbs2+db; bs3=bal.bbs3+db; bs4=bal.bbs4+db;

// for (; v0->let != 0;  v0++)
 for(i=0;i<vers.lnAltCnt;i++)
 {
   //chr=v0->let;
   //wp=v0->prob;
   chr = vers.Alt[i].Liga;
   wp  = vers.Alt[i].Prob;

   pold = wp & 1;
   wp &= 0xfe;

//   if (chr==bad_char)
//	   return 0;

   np = cut_by_pos(C,chr,wp,0,(uchar)arg);
   if (np > 0)
   {
     pnew = 0;
     // ALIVE CRITERIUM WAS 220 before 931229
     if (np >= 200)
     {
       surviver = chr;
       nalive++;     // as if apply penalty
     }
     if (arg)                      // apply penalty ?
       // v0->prob = np & 0xfe;
	   vers.Alt[i].Prob = np & 0xfe;
     else
       //v0->prob &= 0xfe;           // remove old mark
	   vers.Alt[i].Prob &= 0xfe;
   }
   else
   {
     if (pold==0)
		 ncut++;
     pnew = 1;
     if (arg)
	 {
      // v0->prob=v0->let=0;
	     vers.Alt[i].Prob = 0;
		 vers.Alt[i].Liga = 0;
	 }
     else
       //v0->prob |= 1;          // mark as cut
	   vers.Alt[i].Prob |= 1;    // mark as cut
   }

   if (pold != pnew)
     flcv=1;
 }  // FOR versions

 CSTR_StoreCollectionUni(C,&vers);

 if (flcv)
   bal.change_vote++;
 if (arg)
   cell_position(C);
 if (arg)
   sort_vers(C);

// entirely killed cell
 if (((nalive==0) ||
     ((nalive==1) && (surviver == invers_exm) && language != PUMA_LANG_RUSSIAN)
    ) && has_other_than_sticks(C))
 {
   attr.bas_acc |= CSTR_ba_killed;
   CSTR_SetAttr(C,&attr);
   bal.ncut_cells++;
 }
 return ncut;
}
///////////
void gen_reset()
{
 int16_t nc, sm;
 CSTR_rast C;
 CSTR_rast_attr attr;
 //version *v0;
 UniVersions vers;
 int i;
 int16_t wc, wr;

 bal.all_diffs_made = 0;
 bal.minrow=bal.mincol=32000;
 bal.maxrow=bal.maxcol=0;
 nc = 0;
 sm = 0; // Piter add init sm=0

 C=cell_f();
 C=CSTR_GetNext(C);
//while ((C=C->next)->next)
 for(;C;C=CSTR_GetNext(C))
 {
   CSTR_GetAttr(C,&attr);

   if (attr.flg & CSTR_f_space)
	   continue;

   CSTR_GetCollectionUni(C,&vers);

   wc=attr.col;
   wr=attr.row;

   if (bal.minrow > wr) bal.minrow=wr;
   if (bal.maxrow < (wr+attr.h))
	   bal.maxrow=wr+attr.h;
   if (bal.mincol > wc)
	   bal.mincol=wc;
   if (bal.maxcol < wc)
	   bal.maxcol=wc;       // min & max s_t_a_r_t !!!  COLs

   attr.bas_acc &=~(CSTR_ba_chance);

   if (attr.flg & (CSTR_f_let|CSTR_f_bad))
   {
     //if (C->vers[0].let == bad_char) set_bad_cell(C);
     if( vers.lnAltCnt <= 0 )
	 {
		 CSTR_SetAttr(C,&attr);
		 set_bad_cell(C);
		 // изменились при set_bad_cell !!
		 CSTR_GetAttr(C,&attr);
	 }

     attr.basflg=attr.bas1=attr.bas2=attr.bas3=attr.bas4=0;
     attr.bdiff = 127;
     if (attr.flg & CSTR_f_let)
       bal.cells_inln++;
     nc++;
     sm = sm + attr.row-bal.minrow+attr.h;

//     for (v0=C->vers; v0->let !=0; v0++)
//       v0->prob  &= 0xfe;
	 CSTR_GetCollectionUni(C,&vers);
	 for(i=0; i < vers.lnAltCnt;i++)
		 vers.Alt[i].Prob &= 0xfe;

	 CSTR_StoreCollectionUni(C,&vers);
   }

   CSTR_SetAttr(C,&attr);
 }

 midcol=(bal.maxcol+bal.mincol)>>1;
 if (nc)
   bal.bbs3 = sm/nc;
}
/*
//////////////
// черновое определение БЛ
//
// Для новой	 версии :
// Или 2 строки - наша новая вмеcто cell и ln - как была,
// оттуда брать dust
// Или специально пометить dust в ln
// Или пересмотреть defbas()
// Или ??

void basedraft(CSTR_line ln)
{
 char riter1, riter0;
 int16_t i;
 CSTR_rast C;

 //if (line_number == 0)
 if ( line_number <= 1 )
	 oldPs2 = -1;
 else
 {
   oldPs2=bbs3-bbs2;
   oldPs1=bbs3-bbs1;
   oldPs4=bbs3-bbs4;
   oldn1=Nb1; oldn2=Nb2; oldn4=Nb4;
   oldmult = multi_bas;
 }

 #ifdef __POS_PROT__
 os2 = 0;

 C=cell_f();
 while ((C=C->nextl)->nextl)
 {
  if (
       (
        ((C->row==1667) && (C->col==491) && (line_number==26) ) ||
        ((C->row==59) && (C->col==139) && (line_number==1) )
      ) &&
      (C->vers[0].let=='y')
    )
    os2 = 1;
 }
 #endif

 lin_str = ln;
 lin_pass = 1;
 dust_in = 0;
 riter0=2;
 it_done=0;

again_for_dust:
 riter0--;
 let_to_dust = 0;
 diff_curv = 0;
 change_vote=0;
 hist_done = 0;
 oNb1=oNb2=oNb3=oNb4=0;
 cells_inln = 0;
 gen_reset();
 trans_total = 0;
 fl_artifact = 0;
 ntot_old = ncut_old = nmult_old = ndead_old = nvers_old = 0;

 // сбор статистики, поиск БЛ
 defbas(0);

 bsdust_ps = Ps;
 sum_letlth = sum_cellth = 0;
 ncut_vers=ncut_cells=ntot_cells=0;
 i = bbs2 - (bbs3-bbs2)/2;
 bsdust_upper = MIN(i,bbs1) - 2 + minrow;
 if (language != LANG_ENGLISH)
   bsdust_upper -= (MAX(2,(bbs3-bbs2)/7));
 bsdust_lower = bbs4 + minrow;

 if (db_status)
 { char ww[128];
   sprintf(ww, "for dust: Ps=%d upper=%d lower=%d",
              bsdust_ps, bsdust_upper, bsdust_lower);
   glsnap ('d',cell_f()->next,ww);
 }

 riter1 = 0;
 while (riter1 < 3)
 {
   if ((forbiset) && (db_status))
     li_snap("forbid=");
   trans_total = forbiset;
   hist_done = 0;

//   add dust from lin_str (riter1==0),
//   check dust-letter
   bring_dust(riter1);


//   if (cell_f()->nextl->next == NULL)
   if( !CSTR_GetNextRaster(cell_f(),f_letter) )
   	   goto drfin;  // line emptied


// найти-уточнить наклон nIncline
   skew_corr(ln,1);  // skew_corr(ln,0); if CSTR_line

   C=cell_f();
//   while (C && C->next && (C=C->next)->next != NULL)            //AK add c/g 06.03.98
   for(C=CSTR_GetNext(C);C;C=CSTR_GetNext(C))
     ideal_rc(C);

   if (!trans_total)
	   break;
   if (riter0)
	   goto again_for_dust;

   if (fl_artifact > 1)
	   break;

   // уточнить БЛ
   defbas(0);
   riter1++;
 }

drfin:
 if (db_status)
	 li_snap("draft fin");
 bbs0 = min_crow;
}
*/
/****************************************************/
void approve_bases()
{
  int16_t appr;
  appr = 0;

  if (bal.bbs1 >= (bal.bbs2-1))
  {
    if (bal.Ns2 > bal.Ns1)
      bal.bbs1=(3*bal.bbs2-bal.bbs3)>>1;
    else
      bal.bbs2=(2*bal.bbs1+bal.bbs3)/3;
    appr = 1;
  }
  if (bal.bbs4 < (bal.bbs3+1))
    { bal.bbs4=(3*bal.bbs3-bal.bbs2)>>1; appr = 1; }
  if (appr)
    set_basarr(&bal.all_bases[0],-32000,32000);
}
/****************************************************/
// Whether the line seems to have several bases: too many of its cells are killed.
static bool several_bases(int16_t dead_cells)
{
 if (bal.multi_bas)
   return true;
 if (bal.all_caps)
   return false;

 if (bal.ntot_cells > 10)
 {
   if (language == PUMA_LANG_RUSSIAN) // Valdemar
     return ncut_mult > 2 || (dead_cells > 2 && killed_box > 32000);
   if ((ncut_mult > 1) || (killed_box > 32000) || (dead_cells > 1))
     return true;
 }
 return (bal.ntot_cells > 5) && (killed_box > 32000) && (dead_cells > 1);
}

// Finds the bases and applies the penalties; false: the line is emptied.
static bool linpos_pass(int16_t &dead_cells)
{
 int16_t riter1;
 int32_t sumbox;
 int16_t sum_n,v_prom;

 bal.hist_done = 0;


 bal.lin_pass = 2;
 bal.histiter = 0;     // forget previosly done iterations
 bal.krit_hist = 0;

 gen_reset();

 bstat.it_done=riter1 = 0;
 while (riter1 < 10)
 {
//   if (cell_f()->nextl->next == NULL)
   if( !CSTR_GetNextRaster(cell_f(),f_letter) )
	 return false;  // line emptied

   bal.multi_bas = 0;
   bal.ntot_old  = bal.ntot_cells;
   bal.ncut_old  = bal.ncut_cells;
   bal.nmult_old = ncut_mult;
   bal.ndead_old = dead_cells;
   bal.nvers_old = bal.ncut_vers;
   bal.ntot_cells=bal.ncut_vers=bal.ncut_cells=ncut_mult=killed_box=sum_n=dead_cells=0;

// найти БЛ
   defbas(f_cut);          // histogramms allowed now

   if (bal.multi_bas)
	   break; // 1:b1 split; 2:b2 split
   if (bal.histofl > 1)
	   break; // multiple base case
   if (bstat.page_stat)
	   break; // Valdemar: base lines defined by page statistic
   bstat.it_done++;
   all_cell_levcut(0);   // forbid versions

#ifdef __POS_PROT__
p_prot (11001);
#endif

   ncut_mult=killed_box=sum_n=v_prom=0;
   if (bal.ncut_cells)
   {
     CSTR_rast wc;
     CSTR_rast_attr attr;

     sum_n=ncut_mult=dead_cells=0;
     sumbox=0;

//   for (wc=(cell_f())->nextl; wc->nextl!=NULL; wc=wc->nextl)
	 wc = CSTR_GetNextRaster(cell_f(),f_letter);
	 for(;wc;wc=CSTR_GetNextRaster(wc,f_letter))
     {
       CSTR_GetAttr(wc,&attr);
       if (attr.bas_acc & CSTR_ba_killed)
       {
         if ( (attr.basflg & (CSTR_bs_b1a | CSTR_bs_b2a)) == (CSTR_bs_b1a | CSTR_bs_b2a))
         {
		   ncut_mult++;
		   continue;
		 }
         // agrees to stay as cap and as small --- killed by unstable (splitted) lines
         if ( (attr.bas_acc & CSTR_ba_chance) || language != PUMA_LANG_RUSSIAN )
         {
           CSTR_rast wd;
		   CSTR_rast_attr attr2 = {};	// (stays empty past the last cell)
		   int16_t weight;
		   UniVersions vers = {};
		   uchar chr;

//  no scaling h,w,... - we scaled on input to BAL !
           weight = rb_in.RSTR_rast_is_BOX_solid(wc,0);     // solid BOX estimate -- killed
           // 940105
           //wd = wc->next;
		   wd = CSTR_GetNext(wc);
		   CSTR_GetAttr(wd,&attr2);
		   CSTR_GetCollectionUni(wc,&vers);
		   if( vers.lnAltCnt<=0)
			   chr = 0;
		   else
			   chr = vers.Alt[0].Liga;

           if (
                (attr2.flg & CSTR_f_dust)       &&
                (attr.col+attr.w > attr2.col)   &&
//                (wc->vers[0].let != 'i')    &&
//                (wc->vers[0].let != 'j')
                chr != 'i' &&
				chr != 'j'
              )
              weight -= 500;

           sumbox += weight;
           if (weight >= 31000) dead_cells++;
           sum_n++;
           //if ( cell_is_BOX_solid(wc) > 31000)     // solid BOX estimate -- killed
           //killed_box ++;
         }
        else
        {
         uint16_t iI,nv_o;
         int16_t pidx;
		 uchar let;
		 UniVersions vers;

         attr.bas_acc|=CSTR_ba_chance;  // try one more
		 CSTR_SetAttr(wc,&attr);

         CSTR_GetCollectionUni(wc,&vers);

         //nv_o=wc->nvers;
		 nv_o = (int16_t)vers.lnAltCnt;
         pidx=prop_index(attr.h,attr.w);

//         for(iI = 0; iI < wc->nvers; iI++)
		 for(iI = 0; iI < vers.lnAltCnt; iI++)
         {
		  // insert twin
          // may be - replace some version

          //let = wc->vers[iI].let;
          let = vers.Alt[iI].Liga;
          if(!(attr.flg & CSTR_f_let) || !isletter(let))
			  continue;
          if(!twin(let))
			  continue;
          let = is_lower(let) ? to_upper(let) : to_lower(let);
          if( !el_pidx_crit((uint16_t)let,pidx) )
			  continue;

		  // версия вставляется и переупорядочивается!
		  //
          promote(0,wc,let,0); // insvers

		  // возможно, иные значения !
		  CSTR_GetCollectionUni(wc,&vers);

          // wc->vers[wc->nvers].let=wc->vers[wc->nvers].prob=0;
         } // loop on vers

         if( vers.lnAltCnt > nv_o )
		 {
			 v_prom++;
             CSTR_StoreCollectionUni(wc,&vers);
		 }
        }  // else
       }
     }

     if (sum_n)
		 killed_box = sumbox/sum_n;

     if(v_prom > 0)
     {  // ins sum versions
      all_cell_levcut(0);
     }
   }
//   if (db_status) li_snap("cut:");

   if (bal.ncut_vers+v_prom == 0)
     break;

   bal.obs1=bal.bbs1; bal.obs2=bal.bbs2; bal.obs3=bal.bbs3; bal.obs4=bal.bbs4; bal.oPs=bal.Ps; obsm=bal.bbsm;
   bal.oNb1=bal.Ns1;  bal.oNb2=bal.Ns2;  bal.oNb3=bal.Ns3;  bal.oNb4=bal.Ns4;
   bal.minold = bal.minrow;
   riter1++;
   if (bal.fl_artifact) break;
 }

// many killed cells --- assume multibase case
///  931020  if ((4*ncut_cells > ntot_cells)  && (ntot_cells > 10) && (all_caps == 0))
#ifdef __POS_PROT__
p_prot (12000+bal.multi_bas);
p_prot (12000+ncut_mult);
p_prot (12000+dead_cells);
p_prot (killed_box);
#endif

 if (several_bases(dead_cells) &&
     !(language == PUMA_LANG_RUSSIAN && !bstat.stable_b3))  // gleb
 {
   if (bal.multi_bas == 0)
	   bal.multi_bas = 4;
   bal.histofl = 3;
   bal.obs1=bal.bbs1; bal.obs2=bal.bbs2; bal.obs3=bal.bbs3; bal.obs4=bal.bbs4; bal.oPs=bal.Ps; obsm=bal.bbsm;
   bal.oNb1=bal.Ns1;  bal.oNb2=bal.Ns2;  bal.oNb3=bal.Ns3;  bal.oNb4=bal.Ns4;
   bal.minold = bal.minrow;

#ifdef __POS_PROT__
p_prot(11002);
#endif

   multi_hist(bal.multi_bas);
   if (bal.bs_int_no > 5)
   // too many intervals ----> unable to make multi_base
   {
     bal.bbs1=bal.obs1; bal.bbs2=bal.obs2; bal.bbs3=bal.obs3; bal.bbs4=bal.obs4; bal.Ps=bal.oPs; bal.bbsm=obsm;
     bal.Ns1=bal.oNb1;  bal.Ns2=bal.oNb2;  bal.Ns3=bal.oNb3;  bal.Ns4=bal.oNb4; bal.minrow = bal.minold;
     set_basarr(&bal.all_bases[0],-32000,32000);
     bal.multi_bas &= 0x3f;
   }

   if (bal.bs_int_no==1)
   {
     bas_ln *bw;
     int16_t fl;
     fl = 0;
     bw = &bal.all_bases[0];
     bal.bbs1 = bw->b1; bal.bbs2 = bw->b2; bal.bbs3 = bw->b3; bal.bbs4 = bw->b4;
     bal.Ns1  = bw->n1; bal.Ns2  = bw->n2; bal.Ns3  = bw->n3; bal.Ns4  = bw->n4;
     bal.Ps   = bw->ps;
     if ((bal.Ns4<=0) && (bal.oNb4>0))  { bal.Ns4=bal.oNb4; bal.bbs4=bal.obs4-bal.minrow+bal.minold; }
     if (fl) bal.Ps = bal.bbs3-bal.bbs2;
     bal.bbsm = (bal.bbs2 + bal.bbs3)/2;
     set_basarr(&bal.all_bases[0],-32000,32000);
     bal.multi_bas &= 0x7f;
   }
 }

 /*****************************/
 #ifdef __MULTI_PROT__
 if (bal.multi_bas & 7)
 {
   FILE *ff; int16_t mi;
   mi = bal.multi_bas & 15;
   if (bal.multi_bas & 64)  mi+=100;
   if (bal.multi_bas & 128) mi+=200;
 ff = fopen ("multi.pro","a");
 fprintf(ff,"%s%2d %2d %3d --> %d\n ",group_name,page_number,rb_in.line_number+1,mi,bal.bs_int_no);
 fclose (ff);
 }
 #endif
 /*****************************/

 if (bal.multi_bas == 0)
   approve_bases();

 all_cell_levcut(1);    // apply penalties

#ifdef __POS_PROT__
p_prot(11003);
#endif
 return true;
}

// уточнить БЛ, обрезать версии, противоречащие БЛ
void linpos(CSTR_line ln)
{
 int16_t finCSTR_n = 0, dead_cells = 0;

 rb_in.lin_str = ln;

//  iterate dust_to_let AND let_to_dust

// if (cell_f()->nextl->next == NULL)
 if( !CSTR_GetNextRaster(cell_f(),f_letter) )
	 return;  // line emptied

#ifdef __POS_PROT__
p_prot (10000+rb_in.line_number);
#endif

 while (linpos_pass(dead_cells))
 {
   bal.bbs0 = bal.min_crow;
   if (!fincells() || (finCSTR_n++ >= 3))
     break;
 }
}

///////////////
static int16_t influate(CSTR_rast c, CSTR_rast b)
{
  uchar in_flag, cc, bc, dfc, dfb;
  int16_t wp, dp, dp2;
  //version  *v0;
  UniVersions vers;
  int i;

  in_flag = 0;

  CSTR_GetCollectionUni(c,&vers);
  if( vers.lnAltCnt > 0 )
	  cc = vers.Alt[0].Liga;
  else
	  cc = 0;

//  dfc = let_lindef[(cc = c->vers[0].let)];
  dfc = rb_in.let_lindef[cc];

//  v0 = b->vers;
  CSTR_GetCollectionUni(b,&vers);

//  for (; v0->let != 0;  v0++)
  for(i=0;i<vers.lnAltCnt;i++)
  {
    //bc = v0->let;
    bc = vers.Alt[i].Liga;
    if (bc == 't')
		continue;   // don't touch  't'
    //wp = v0->prob;
	wp = vers.Alt[i].Prob;

    dfb = rb_in.let_lindef[bc];

    cut_by_pos(b,bc,254,1,1);

    if ((dp=pen_up) <= 0)
      continue;   // not touched by LINEAR

    dp2 = dp/2;
    if (bal.bbs2-bal.bbs1 < 4)
      dp = dp2;    // close b1, b2 --> weak influence
    dp &= 0xfe;
    dp2 &= 0xfe;
    bool add = false, sub = false;
    if (dfc & CSTR_db_b2)   // major small
    {
      if (dfb & (CSTR_db_b2 | c_df_b2a))  // minor small or agrees to be small
        add = true;
      else if (dfb & (CSTR_db_b1 | c_df_b1a))  // minor large or agrees to be large
        sub = true;
    }
    if (!add && !sub && (dfc & CSTR_db_b1))   // major large
    {
      if (bal.all_caps)   // don't touch small by capital's influence
        if (is_lower(bc))
          continue;
      if (dfb & (CSTR_db_b1 | c_df_b1a))  // minor large or agrees to be large
        add = true;
      else if (dfb & (CSTR_db_b2 | c_df_b2a))  // minor small or agrees to be small
        sub = true;
    }
    if (add)
    {
      wp += dp;
      if (wp > 254)
        wp = 254;
    }
    else if (sub)
    {
      wp -= dp2;
      if (wp < 0) wp = 0;
    }
    else
      continue;
    in_flag = 1;
    vers.Alt[i].Prob = wp & 0xfe;
  }  // FOR all versions

  if (in_flag)
  {
    CSTR_rast_attr attr;
	CSTR_GetAttr(b,&attr);
    //b->difflg |= CSTR_db_b4;   // indicate: influented
	attr.difflg |= CSTR_db_b4;   // indicate: influented
    CSTR_SetAttr(b,&attr);

	CSTR_StoreCollectionUni(b,&vers);
    sort_vers(b);
  }

  return in_flag;
}
/////////////////

////////////////

static int16_t influ_b1b2(CSTR_rast b)
{
  uchar in_flag, bc;
  int16_t wp, top, db, b1, b2, b12, d12;
//  version  *v0;
  UniVersions vers;
  int i;
  CSTR_rast_attr attr;

  CSTR_GetAttr(b,&attr);

  top=attr.row-bal.minrow;
  db=attr.bdiff;

  def_locbas(b);

  b1=bal.bbs1+db; b2=bal.bbs2+db;
  b12 = (b1+b2)/2;
  d12 = top - b12;

  in_flag = 0;

//  v0 = b->vers;
  CSTR_GetCollectionUni(b,&vers);
//  for (; v0->let != 0;  v0++)
  for (i=0; i<vers.lnAltCnt;  i++)
  {
    //bc = v0->let;
    bc = vers.Alt[i].Liga;
    //wp = v0->prob;
	wp = vers.Alt[i].Prob;
    if (d12 <= 0 )
		continue;   // like capital -- wasn't penalized
    if (is_upper(bc) && twin(bc))
      wp -= 48;
    // letters with twins --> penalized 12 to allow context to overrule
    else if (is_lower(bc) && twin(bc))
      wp += 12;
    // p is less solid
    else if (bc=='p')
      wp += 24;
    else if (3*attr.h > 2*bal.Ps)
      wp += 140;    // small (not too small !!)
                    // still alive below b12 -- depenalize it
    in_flag = 1;

    if (wp > 254) wp=254;
    else if (wp < 0) wp = 0;

    //v0->prob = wp & 0xfe;
	vers.Alt[i].Prob = wp & 0xfe;

  }  // FOR all versions

  if (in_flag)
  {
    CSTR_StoreCollectionUni(b,&vers);
    sort_vers(b);
  }
  return in_flag;
}

static void mutual_influence()
{
 CSTR_rast C;
 CSTR_rast_attr attr;
 int16_t crow, brow, suminfl;
 suminfl = 0;

 C=cell_f();
 C=CSTR_GetNextRaster(C,f_letter);
// while ((C=C->nextl)->nextl)
 for(;C;C=CSTR_GetNextRaster(C,f_letter))
 {
  CSTR_GetAttr(C,&attr);
  attr.difflg &= ~CSTR_db_b4;  // use  b4 as "solid influented"
  CSTR_SetAttr(C,&attr);
 }

 C=cell_f();
 C=CSTR_GetNextRaster(C,f_letter);
// while ((C=C->nextl)->nextl)
 for(;C;C=CSTR_GetNextRaster(C,f_letter))
 {
   CSTR_GetAttr(C,&attr);
   if (!(attr.flg & CSTR_f_let)) continue;

   if (attr.difflg & CSTR_db_solid)
   { CSTR_rast B;
     CSTR_rast_attr attrb;

     crow = attr.row - attr.bdiff;
     B=C;
//     while ((B=B->nextl)->nextl)
	 B=CSTR_GetNextRaster(B,f_letter);
     for(;B;B=CSTR_GetNextRaster(B,f_letter))
     {
       CSTR_GetAttr(B,&attrb);
       if (!(attrb.flg & CSTR_f_let)) continue;
       if (attrb.difflg & CSTR_db_solid) break;
       brow = attrb.row - attrb.bdiff;
       if (abs(crow-brow) < 2)
         suminfl += influate(C,B);
       else
         break;
     }

	 // могли измениться флаги!
	 CSTR_GetAttr(C,&attr);
     B=C;
//     while ((B=B->prevl)->prevl)
	 B=CSTR_GetPrevRaster(B,f_letter);
	 for(;B;B=CSTR_GetPrevRaster(B,f_letter))
     {
	   CSTR_GetAttr(B,&attrb);
       if (!(attrb.flg & CSTR_f_let))
		   continue;

	   // вынести ?
       if ( attr.difflg & CSTR_db_b4)
		   continue; // already influented

       if (attrb.difflg & CSTR_db_solid)
		   break;
       brow = attrb.row - attrb.bdiff;
       if (abs(crow-brow) < 2)
         suminfl += influate(C,B);
       else
         break;
     }
   } // IF major solid
 }   // WHILE all cells

 if (suminfl)
   glsnap('d',cell_f()->next,"linear influence");
 if (bal.all_caps)
 {
   suminfl = 0;

   if(!(bal.all_doubts & 32)) {
     C=cell_f();
	 C=CSTR_GetNextRaster(C,f_letter);
//     while ((C=C->nextl)->nextl)
     for(;C;C=CSTR_GetNextRaster(C,f_letter))
     {
       CSTR_GetAttr(C,&attr);
       if (!(attr.flg & CSTR_f_let))
		   continue;
       suminfl += influ_b1b2(C);
     }
   }
   if (suminfl)
     glsnap('d',CSTR_GetNext(cell_f()),"all_caps influence");
 }
}
////////////////////
int16_t count_line_hi(void); // only for russian

// окончательная установка/проверка линий
void basefin(CSTR_line ln)
{
 CSTR_rast B1;
// version *v0;
 UniVersions vers;
 int i;

 rb_in.lin_str = ln;

 bstat.it_done=0;
 if (bal.multi_bas & 0x40)
	 return;
 // if (all_bases[0].endcol != 32000) return;  // array of bases
 if (bal.fl_artifact > 1)
	 return;

// if (cell_f()->nextl->next == NULL)
 if( !CSTR_GetNextRaster(cell_f(),f_letter) )
	 return;  // line emptied

 if(language == PUMA_LANG_RUSSIAN)
	 count_line_hi(); // collect some info about line
 mutual_influence();

 bal.lin_pass = 3;
 bal.obs1=bal.bbs1; bal.obs2=bal.bbs2; bal.obs3=bal.bbs3; bal.obs4=bal.bbs4; bal.oPs=bal.Ps; obsm=bal.bbsm;
 bal.oNb1=bal.Ns1;  bal.oNb2=bal.Ns2;  bal.oNb3=bal.Ns3;  bal.oNb4=bal.Ns4;

 // найти БЛ
 defbas(f_retain);

 if (bal.histofl   // switched to histo ---> forget
    || bal.Ps>72)  // Oleg : 10-27-95 07:24pm : exist this bad virtual strings
 {
   bal.bbs1=bal.obs1; bal.bbs2=bal.obs2; bal.bbs3=bal.obs3; bal.bbs4=bal.obs4; bal.Ps=bal.oPs; bal.bbsm=obsm;
   bal.Ns1=bal.oNb1;  bal.Ns2=bal.oNb2;  bal.Ns3=bal.oNb3;  bal.Ns4=bal.oNb4;
 }

// B1=cell_f();
 B1=CSTR_GetNextRaster(cell_f(),f_letter);
//  while ((B1=B1->nextl)->nextl)
 for(;B1;B1=CSTR_GetNextRaster(B1,f_letter))
 {
   CSTR_GetCollectionUni(B1,&vers);
//   for (v0=B1->vers; v0->let != 0; v0++)
   for(i=0;i<vers.lnAltCnt;i++)
//     v0->prob &= 0xfe;
       vers.Alt[i].Prob &= 0xfe;

   CSTR_StoreCollectionUni(B1,&vers);
 }

}
////////////////////

void interdif(CSTR_rast P, CSTR_rast N, CSTR_rast B1)
{
 int16_t bsc, bsp, bsn, wdn, wdp, clp, cln, clc;
 CSTR_rast_attr attrP,attrN,attrB;

 CSTR_GetAttr(P,&attrP);
 CSTR_GetAttr(N,&attrN);
 CSTR_GetAttr(B1,&attrB);

 bsp=attrP.h+attrP.row-bal.minrow;
 bsn=attrN.h+attrN.row-bal.minrow;

 clp=attrP.col;
 cln=attrN.col;

 // (a fictive cell has no difference)
 wdp=(attrP.flg & CSTR_f_fict) ? 0 : attrP.bdiff;
 wdn=(attrN.flg & CSTR_f_fict) ? 0 : attrN.bdiff;

 bsc=attrB.h+attrB.row-bal.minrow;
 clc=attrB.col;

 const bool letter = (attrB.flg & (CSTR_f_let|CSTR_f_bad)) != 0;
 if (letter)
 {
 // 93.01.26 to be done for letters only;
   attrB.difflg &= ~(CSTR_db_down | CSTR_db_up);
   CSTR_SetAttr(B1,&attrB);
 }

 // the difference of B1 by its neighbour with the difference wd and the lower line bs;
 // false: B1 jumps
 auto fit_to = [&](int16_t wd, int16_t bs)
 {
   switch (bs-bsc)
   {
   case  1: attrB.bdiff = wd-1;
     attrB.difflg |= CSTR_db_up;
     return true;
   case -1: attrB.bdiff = wd+1;
     attrB.difflg |= CSTR_db_down;
     return true;
   case  0: attrB.bdiff = (char)wd;
     return true;
   }
   return false;
 };

 if ((attrP.flg & CSTR_f_fict) && (attrN.flg & CSTR_f_fict))
   attrB.bdiff=0;
 else if (attrP.flg & CSTR_f_fict)
 {
   attrB.bdiff = (char)wdn;
   if (letter)
     fit_to(wdn, bsn);
 }
 else if (attrN.flg & CSTR_f_fict)
 {
   attrB.bdiff = (char)wdp;
   if (letter)
     fit_to(wdp, bsp);
 }
 /* both P, N -- usual cells; defined baseline */
 else if (!letter || (!fit_to(wdp, bsp) && !fit_to(wdn, bsn)))
 {
   // dust - from nearest: set diff of whoever is closer to cell
   if ((clc-clp) > (cln-clc))
     attrB.bdiff=(char)wdn;
   else
     attrB.bdiff=(char)wdp;
 }
  CSTR_SetAttr(B1,&attrB);

  if(bal.Ns1+bal.Ns2 > 0 && attrB.bdiff != 0)
  {
	  smart_diff( B1 ); // Valdemar
	  CSTR_GetAttr(B1,&attrB);
  }

  if (abs(attrB.bdiff) < 2 && language != PUMA_LANG_RUSSIAN) // Valdemar
  {
   if ((wdn==0) && (wdp==0) && (bal.diff_curv==0))
   {
     attrB.bdiff=0;
     attrB.difflg &= ~(CSTR_db_down | CSTR_db_up);
   }
   // forget diff correction when all were small (-1 <=  <= +1)
   if ((abs(wdn) < 2) && (abs(wdp) < 2) && (bal.diff_curv==0))
     attrB.difflg &= ~(CSTR_db_down | CSTR_db_up);

   CSTR_SetAttr(B1,&attrB);
  }

}

////////////////

static int16_t fincells()
 {
 CSTR_rast B1;
 CSTR_rast_attr attr;
 int16_t top, done;
// version *v0;
 UniVersions vers;
 int i;

 done = 0;

 B1=cell_f();
 B1=CSTR_GetNextRaster(B1,f_letter);
// while((B1=B1->nextl)->nextl)
 for(;B1;B1=CSTR_GetNextRaster(B1,f_letter))
 {
   int16_t b2m, bm3, h;
//   CSTR_rast wc;

   def_locbas(B1);
   CSTR_GetAttr(B1,&attr);

   b2m = (bal.bbs2+bal.bbsm)/2;
   bm3 = (bal.bbs3+bal.bbsm)/2;

   if (  ((top=attr.row-bal.minrow) > bm3) ||
         ((top + (h=attr.h)) < b2m)   // dust
         || (2*h <= bal.Ps)         // small
      )
   {
     attr.flg = CSTR_f_dust;
	 CSTR_SetAttr(B1,&attr);
//	 wc = CSTR_GetPrevRaster(B1,f_letter);
//     (wc=B1->prevl)->nextl=B1->nextl;
//     B1->nextl->prevl=B1->prevl;
//     err_pnlet(B1); // AL 940319
//     B1=wc;
     done++;
     continue;
   }

   bal.all_diffs_made = 1;          // diff defined now in all cells

   CSTR_GetCollectionUni(B1,&vers);

//   for (v0=B1->vers; v0->let != 0; v0++)
   for(i=0;i<vers.lnAltCnt;i++)
//     v0->prob &= 0xfe;
       vers.Alt[i].Prob &= 0xfe;

   if ( vers.lnAltCnt <= 0 ||
	    vers.Alt[0].Prob  < 220)
   {
     //B1->flg = CSTR_f_bad;
     attr.flg = CSTR_f_bad;
	 CSTR_SetAttr(B1,&attr);
   }

   if ( vers.lnAltCnt == 2 )
   { uchar c1, c2, p1, p2;
     c1=vers.Alt[0].Liga;
     c2=vers.Alt[1].Liga;
     if (
         (to_lower(c1)==to_lower(c2))  && twin(c1)
        )
     {
       p1=vers.Alt[0].Prob;
       p2=vers.Alt[1].Prob;
       if ((p1 > 248) && (p2 < 128))
       {  vers.lnAltCnt=1;
	      vers.Alt[1].Liga=vers.Alt[1].Prob=0;
		  CSTR_StoreCollectionUni(B1,&vers);
	   }
     }
   }
 }
 return done;
}
////////////////
// проверить все версии по БЛ
// arg !=0  - не трогать некоторые единичные версии
//
void all_cell_levcut(int16_t arg) // Valdemar makes func global
{
 CSTR_rast C;
 CSTR_rast_attr attr;
 UniVersions vers;

 C=cell_f();
 bal.ncut_vers=bal.ncut_cells=bal.ntot_cells=0;

// while ((C=C->nextl)->nextl)
 for(C=CSTR_GetNextRaster(C,f_letter);C;C=CSTR_GetNextRaster(C,f_letter))
 {
  CSTR_GetAttr(C,&attr);
  attr.bas_acc &= ~CSTR_ba_killed;

  if (!(attr.flg & CSTR_f_let))
  {
	  CSTR_SetAttr(C,&attr);
	  continue;
  }

  CSTR_GetCollectionUni(C,&vers);

//  no scaling in RSTR_rast_is_BOX_solid for attr.h,w,...
//  - we scaled on input to BAL !
  if ( arg &&
       (vers.lnAltCnt==1) &&
       (memchr("4ERAFMbm",vers.Alt[0].Liga,8)) &&
       ( rb_in.RSTR_rast_is_BOX_solid(C,0) > 31500)
	 )
  {
	  vers.Alt[0].Prob &= 0xfe;
	  attr.difflg |= CSTR_db_solid;
	  CSTR_StoreCollectionUni(C,&vers);
	  CSTR_SetAttr(C,&attr);
	  continue;
  }

  CSTR_SetAttr(C,&attr);
  bal.ncut_vers+=levcut(C,arg);
 }
}
////////////
void discrim_by_dust()
{
  CSTR_rast c, d;
  CSTR_rast_attr attr,attrd;

  c=cell_f();
//  while ((c=c->nextl)->nextl)
  while( (c=CSTR_GetNextRaster(c,f_letter)) !=NULL )
  {
    CSTR_GetAttr(c,&attr);

    if (attr.difflg & 0x40)
		continue;
    if (attr.flg & CSTR_f_bad)
		continue;

    //d=c->prev;
    d = CSTR_GetPrev(c);

	if( d )
	{
	 CSTR_GetAttr(d,&attrd);

     if (attrd.flg & CSTR_f_dust)
     { if (attrd.col+attrd.w > attr.col)
        attr.difflg |= 0x40;
     }
	}

    //d=c->next;
	d = CSTR_GetNext(c);

	if( d )
	{
	 CSTR_GetAttr(d,&attrd);

     if (attrd.flg & CSTR_f_dust)
     { if (attr.col+attr.w > attrd.col)
        attr.difflg |= 0x40;
     }
	}

	CSTR_SetAttr(c,&attr);

  }
}
///////////////

void all_cell_ledust()
{
 CSTR_rast C;
 CSTR_rast_attr attr;
 int16_t df;

 C=cell_f();
// while ((C=C->nextl)->nextl)
 while( (C=CSTR_GetNextRaster(C,f_letter)) )
 {
//   CSTR_rast wc;

   df = if_dust(C);
   if ((df & 7) && ((df & 16) == 0))
   {
     bal.trans_total++;
     bal.let_to_dust = 1;

	 CSTR_GetAttr(C,&attr);
     attr.flg = CSTR_f_dust;
	 CSTR_SetAttr(C,&attr);
//     (wc=C->prevl)->nextl=C->nextl;
//     C->nextl->prevl=C->prevl;
//     err_pnlet(C);  // AL 940319
//     C=wc;
   }
 }
}
///////////////

int16_t if_dust(CSTR_rast C)
{
 int16_t rb, w1, wh, wps;
 CSTR_rast_attr attr;

 // Check position in the string - have to intersect with string middle
 // MUST request local BASELINES !!!!!!!!!!!!!!

 rb = 0;
 wps = def_locbas(C);
 CSTR_GetAttr(C,&attr);

 /////////  931230 if (5*C->h > 3*wps) rb |= 16;    // indicate LARGE
 w1=(attr.row - bal.minrow)-bal.bbsm-attr.bdiff;
 if (w1 >= 0)
   rb |= 1;
 else
 {
   w1=w1+1+attr.h+((rb_in.fax1x2)?2:0);
   if (w1 < 0)
     rb |= 2;
 }
			       // Check height of cell:
			       // height(cell) + 4 >= main_base-small_base
 wh=attr.h+((rb_in.fax1x2)?2:0);

 if ((wh <= sMALL_SIZE) || (5*wh < 3*wps))  //NB 3.4.94
  return (rb | 4);

 if (4*wh < 3*wps)
  return (rb | 8);

 return 0;
}
////////////////


///////////


//////////////
int16_t dust_to_let()
{
 int16_t n;
 CSTR_rast c;
 CSTR_rast_attr attr;
 int line_scale = 0;

 if( rb_in.lin_str )
 {
	 CSTR_attr at;
	 CSTR_GetLineAttr(rb_in.lin_str, &at);
	 line_scale = at.scale;
 }


// glsnap('d',cell_f()->next,"dust_to_let beg");

// for (n=0,c=cell_f()->next; c->next!=NULL; c=c->next)
 for (n=0,c=CSTR_GetNext(cell_f()); c && c!=cell_l(); c=CSTR_GetNext(c) )
 {

/*  Nick commented  - need tuning accord to OLEG
   if (c->env && (c->env)->large&ch_underlined)
   {
     cell *cp,*cn;
     cp=c->prev;
     cn=c->next;
     //n+=shaving_let(c); // OLEG : need tunning
     c=cp->next;
     if (c==cn)  //  nothing brought by shaving
      { c = cp; continue; }
   }
*/

   CSTR_GetAttr(c,&attr);
   if ( attr.flg & CSTR_f_dust)   // brought as dust
   {
	 int16_t wr;

     if ((((wr=if_dust(c)) & 7) == 0) || (wr & 16))
     // not posed as dust, not sized as small dust
     {
       // eliminate as dust; if "inside" -- bring as letter
       wr = attr.row - bal.minrow + attr.h/2;
       if( (wr <= bal.bbs1) || (wr >= bal.bbs4) )
         continue;   // outside the line - not to be letter

       // AL 940411
       bal.trans_total++;

//       (c->next)->prev=c->prev;
//  	 (cp=c->prev)->next=c->next;

       set_bad_cell(c);
       short_recog_cell(c,line_scale);
//       insert_cell(c,cp);

	   CSTR_GetAttr(c,&attr);
       if ( attr.flg & CSTR_f_let)
		   n++;
     }
   } // if dust
 }   // for cells

 // glsnap('d',cell_f()->next,"dust_to_let end");
 return n;
 }
////////////////

