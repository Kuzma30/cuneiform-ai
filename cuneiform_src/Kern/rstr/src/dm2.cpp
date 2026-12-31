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


/*********************************************************************/
/*                                                                   */
/*                           module DM2                              */
/*                                                                   */
/*********************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "struct.h"
#include "cuthdr.h"
#include "dmconst.h"
#include "func.h"
#include "status.h"
#include "ligas.h"
#include "lang.h"
#include "linutil.h"

#include "tuner.h"

#include "compat_defs.h"
#include "diffstate.h"

thread_local static char txg6[]={"n,a,m,e,l"};
// bad letters are allowed to eat good letters:
//    if the eaten letter is in list
//    if the result is registered
//    if the result is better than 190
//    if the result is better than ( 2*good + bad)/3
// different letters and results are allowed in (bad+good) and in (good+bad)

/*
	0,1 pos reserved for liga_i,liga_exm
	10,11 for UKR_I,II
	12,13 for turkish palka
*/
thread_local static uchar sticks_left_to_bad[]  =  {"  /l1IJ)}]  11"};


thread_local static uchar letters_left_to_bad[] =  {" nrvtcC(u<>\xec\x9c\xaf|\xe1\x91\xa3"}; // 0th pos for sticks

thread_local static char ltmp0[] = "kDPbh\x8f\xaf "; /* stick */
thread_local static char ltmp1[] = "m"; /* n */
thread_local static char ltmp2[] = "nm"; /* r */
thread_local static char ltmp3[] = "w"; /* v */
thread_local static char ltmp4[] = "u"; /* t */
thread_local static char ltmp5[] = "ao"; /* c */
thread_local static char ltmp6[] = "O6"; /* C */
thread_local static char ltmp7[] = "oO6"; /* ( */
thread_local static char ltmp8[] = "w"; /* u */
thread_local static char ltmp9[] = "od\xae"; /* < */
thread_local static char ltmp10[] = "xX\xe5"; /* > */
thread_local static char ltmp11[] = "\xeb"; /* м */
thread_local static char ltmp12[] = "\x9b"; /* › */
thread_local static char ltmp13[] = "\xe8\xe9"; /* Ї */
thread_local static char ltmp14[] = "\xad\x8d\xa8\x88\xaf\x8f\xaa\x8a\xac\x8c"; /* | */
thread_local static char ltmp15[] = "\xae"; /* б */
thread_local static char ltmp16[] = "\x8e"; /* ‘ */
thread_local static char ltmp17[] = "\xaf"; /* Ј */

thread_local static char *results_left_to_bad[] = {
        ltmp0, ltmp1, ltmp2, ltmp3, ltmp4, ltmp5, ltmp6, ltmp7, ltmp8, ltmp9,
        ltmp10, ltmp11, ltmp12, ltmp13, ltmp14, ltmp15, ltmp16, ltmp17
};

/*
	0 pos reserved for liga_i
	6-7 pos for turkish II_dot_accent, i_sans_accent 21.05.2002 E.P.
*/
thread_local static uchar sticks_right_to_bad[] =  {" /l1I]11"};  // 1st pos reserved for liga_i
thread_local static uchar letters_right_to_bad[] = {" nvt)u><\xe1\xe6\x96\xae\x8e\xaa\xf7"}; // 0th pos for sticks

thread_local static char rtmp0[] = "d\xad\xa8\xaf\x8f";
thread_local static char rtmp1[] = "m"; /* n */
thread_local static char rtmp2[] = "w"; /* v */
thread_local static char rtmp3[] = "u"; /* t */
thread_local static char rtmp4[] = "o"; /* ) */
thread_local static char rtmp5[] = "w"; /* u */
thread_local static char rtmp6[] = "bop6D\xae"; /* < */
thread_local static char rtmp7[] = "kXx\xaa\xa6"; /* > */
thread_local static char rtmp8[] = "\xaa\xa6"; /* б */
thread_local static char rtmp9[] = "\xe9"; /* ж */
thread_local static char rtmp10[] = "\x99"; /* – */
thread_local static char rtmp11[] = "\xee"; /* ® */
thread_local static char rtmp12[] = "\x9e"; /* Ћ */
thread_local static char rtmp13[] = "\xa6"; /* Є */
thread_local static char rtmp14[] = "\xe8"; /* ч */

thread_local static char *results_right_to_bad[] = {
        rtmp0, rtmp1, rtmp2, rtmp3, rtmp4, rtmp5, rtmp6, rtmp7, rtmp8, rtmp9,
        rtmp10, rtmp11, rtmp12, rtmp13, rtmp14,
};

thread_local static char *ltoi;
thread_local static int16_t lton;
thread_local static int16_t glue_pass;
thread_local static char percgot;       // percent was got as result of a glue

void collect_pat(cell *BC, s_glue *GL, cell *EC);
cell * finpat(cell *BC, s_glue *GL, int16_t var, uchar flag,uchar pen);

//extern uchar accent_tab[];

static void glue_let_dust();
static void glue_let_bad();
static void glue_dust_dust();
#ifdef UFA
static void glue_all_dusts();
#endif
static int16_t contain(cell *,cell *);
thread_local static cut_pos cposd;
// russian glue-heuristics
static void glue_III();
static Bool config_III(cell *BC,cell *EC, cell *ECN);
static Bool config_brace_and_K(cell *BC,cell *EC);
static Bool config_CapRusGe_and_bad(cell *BC,cell *EC);

static int16_t is_bad_turkish_glue(uchar c1, uchar c2, uchar c3); // 27.06.2002 E.P.

void make_all_glues()
 {
 cell *BC;
 uint16_t i;

 sticks_left_to_bad[0] = liga_i;	// 10.09.2000 E.P.
 sticks_left_to_bad[1] = liga_exm;	// 10.09.2000 E.P.

  // Турецкие палки
 if(is_turkish_language(language))
	{
	sticks_left_to_bad[12]=II_dot_accent;
	sticks_left_to_bad[13]=i_sans_accent;

	sticks_right_to_bad[6] = II_dot_accent;
	sticks_right_to_bad[7] = i_sans_accent;

	results_left_to_bad[9][2] = 'd';
	results_left_to_bad[15][0] = 0;
	}
 else
	{
	sticks_left_to_bad[12]='1';
	sticks_left_to_bad[13]='1';

	sticks_right_to_bad[6] = '1';
	sticks_right_to_bad[7] = '1';

	results_left_to_bad[9][2] = '\xae';
	results_left_to_bad[15][0] = '\xae';
	}

  if( status_st.langUkr ){
     sticks_left_to_bad[10] = UKR_I;
     sticks_left_to_bad[11] = UKR_II;
     *((uchar*)&results_left_to_bad[0][7]) = (uchar)'\x8a';
  }

 snap_newpass('b');
 percgot = 0;
 BC=cell_f();
 while (1)
 {
  BC=BC->next;
  if (BC->flg & c_f_fict)
   break;
 if(BC->flg & (c_f_solid|c_f_space)) BC->cg_flag |= c_cg_noglue; // Vald
 else          BC->cg_flag &= ~c_cg_noglue;
 }
 BC=cell_f();
 while (1)
 {
  cell *DOT;
  BC=BC->nextl;
  if (BC->flg & c_f_fict)
   break;
  if(BC->cg_flag & c_cg_noglue) continue; // Vald
  if( BC->accent_leader )
    continue; // Oleg : 06/10/97 17:51 : can't glued fictive images
  if ((BC->nvers > 0) && (BC->vers[0].prob > 220))
  { char c;
    DOT = NULL;
    c = BC->vers[0].let;
    if ((c == 'i') || (c == 'j'))
      DOT = dot_ij (BC);
    if (c == 'n')
      DOT = dot_ri (BC);
    if (DOT)
      DOT->cg_flag |= c_cg_noglue;
  }
 }
 number();
 glue_pass = 0;
 glue_let_dust();
 glue_pass = 1;
 glue_let_dust();
 glue_let_bad();
 glue_pass = 0;
 glue_dust_dust();
#ifdef UFA
 glue_all_dusts();
#endif
 if( language==PUMA_LANG_RUSSIAN )
  glue_III();
 if (percgot)    // a % was got at glue (bad to dust)
   perc();
 BC=cell_f();
 while (1)
  {
  BC=BC->nextl;
  if (BC->flg & c_f_fict)
   break;
  i= BC->vers[0].prob;
  if (i > 70)
    if( !(BC->flg & (c_f_solid|c_f_space)) ) BC->flg = c_f_let;
  }
 }

void collect_pat(cell *BC, s_glue *GL, cell *EC)
 {
 //cell *WC;
 int16_t  n, fl;
 fl = 0;
 EC=EC;
 GL_to_SBOX(GL);     // GL --> SBOX
 SBOX_to_static();          // SBOX --> globals
 static_to_cell(BC);         // globals --> cell
/*
 for (n=0; n < GL->maxnc; n++)
  {
  WC=GL->maxlist[n];
  if ((WC != BC) && (WC != EC))
     del_cell(WC);
  }
 if (EC)
     del_cell(EC);
     */
    compose_cell (GL->maxnc, GL->maxlist, BC);
 //BC->cg_flag |= c_cg_noenv;
 n = GL->ncell = GL->maxnc;
 }


// Make the cells of the glued patterns; return the one containing the old pattern bc,
// NULL: there is no such one or it is garbage or dust.
static cell *make_glued_cells(MN *mn, cell *LC, int16_t bdiff, char dflag, cell &bc,
                              s_glue &GL, int16_t &ngc)
 {
 cell *CC,*WC;

 WC=NULL;                             // new cell containing old pattern
 ngc=0;
 while(/*1*/ngc<MAX_CELLS_IN_LIST)
 {
   GL.nclist[ngc++]=CC=create_cell(mn,LC,(char)bdiff,dflag);
   inter_diff(CC);
   if (!CC->env)
     return NULL;  // NOT to recog garbage
   if (if_dust(CC) & 7)              //  posed OR sized as dust
   {
     if (CC->flg & (c_f_let|c_f_bad))  // brought as letter - redo list
     {  CC->flg=c_f_dust;
        CC->prevl->nextl=CC->nextl;
        CC->nextl->prevl=CC->prevl;
        err_pnlet(CC);  // AL 940318 make err links
     }
   }
   else  // posed and sized as letter
     if (CC->flg & c_f_dust)   // brought as dust
     { cell *cc1;
       (CC->next)->prev=CC->prev; (cc1=CC->prev)->next=CC->next; // DELETE
       set_bad_cell(CC);
       CC->flg = c_f_bad;
       insert_cell(CC,cc1);
     }
   if (contain(CC,&bc)) WC=CC;
   if (!mn->mnnext)
     break;
   mn=mn->mnnext ;
 }
 if (WC && (WC->flg & c_f_dust))
   return NULL;
 return WC;
 }

// Is the letter with its dust (or its part) better than it was: c1l,p1l; c1,p1: after the discrimination ?
// defl: the dust is a defis.
static bool better_with_dust(cell *WC, s_glue &GL, int16_t nsc, int16_t ngc, int16_t inc,
                             uchar c1l, int16_t p1l, int16_t p1, char defl)
 {
 int16_t i, p2;
 SVERS svv1;
 uchar cp;

 if (ngc == nsc)                      // same number of comps
 {
   GL.arg   = GAtigr+GAallest;
   GL.flarg = GFcut;
   cposd.flag=8;
   i=estcomp('b',WC,&svv1,TRSG2,0,0,&GL,&cposd,&cposd,0,0,0);
#ifdef UFA
   if( (i>=TRSG2-20) && (i > p1) && (GL.var & 15))
#else
   if ((i>=TRSG2) && (i > p1) && (GL.var & 15))
#endif
   {
     if (GL.var & 15)
       collect_pat(WC,&GL,NULL);
     if (WC->nextl->cg_flag & c_cg_cutl) WC->cg_flag |= c_cg_cutr;
     if (WC->prevl->cg_flag & c_cg_cutr) WC->cg_flag |= c_cg_cutl;
     return true;
   }
   return false;
 }
 // glued - check compound cell
 if (!(WC->flg & (c_f_let|c_f_bad)))  // glued pattern doesn't contain
   return false;
 set_erection(WC, inc);
 GL.arg   = GAtigr+GAallest;
 GL.flarg = GFcut;
 cposd.flag=8;
 i=0;
 if (WC && (WC->flg & (c_f_bad | c_f_let)))
   i=estcomp('b',WC,&svv1,TRSG2,0,0,&GL,&cposd,&cposd,0,0,0);
 if (i<TRSG2)
   return false;

 const int16_t var_w = GL.var & 15;
 p2 = p1;
 cp=WC->vers[0].let;
 if (cp == c1l)    // same letter got -- must be better
   p2 = p1l;       // than non_discriminated by dust
 if (defl)         // dust was defis  -- must be seriously better
   { p2=p1+16; if (p2 > 254) p2=254; }
 if (!((i > p2) ||
       ((i==p2) && (var_w > 0) && (var_w < 8))   // boxed - can be equal
      ))
   return false;

 if ((cp==liga_uperc) || (cp==liga_lperc))
	 percgot =1;
 if (GL.var)
 {
   if (GL.var == 8)
     finpat(WC, &GL, 8, 0, 240);
   else
     collect_pat(WC,&GL,NULL);
 }
 if (WC->nextl->cg_flag & c_cg_cutl) WC->cg_flag |= c_cg_cutr;
 if (WC->prevl->cg_flag & c_cg_cutr) WC->cg_flag |= c_cg_cutl;
 return true;
 }

static void glue_let_dust()
 {
//
//	This procedure organizes the process of decision making.
//	Namely it is responsible to make post recognition.
//	ON ENTRY: start_cell is the address of the beginning of
//		  string of components.
//	ON EXIT : better recognized string.
//
 s_glue GL={0};
 cell *BC,*WC,*WS,*DC;
 int16_t bdiff; char dflag;
 int16_t nsc, ngc, n, p1, p1l;
 char  defl;
 uchar c1, c1l;
 cell bc;
 MN *mn;
 int16_t  inc=0;

 snap_newpass('b');

 BC=cell_f();
 while (1)
 {
  BC=BC->nextl;
  if (!BC) break;
  if (!BC->next) break;  	       // dummy cell at end reached
  defl=0; // dust is NOT defis;
  if (BC->h<<1 < BC->w) continue;      // too extended to be glued
  if( BC->accent_leader )
    continue; // Oleg : 06/10/97 17:51 : can't glued fictive images
  if (!tsimple(BC)) continue; // not simple ( "glued" earlier)
  c1l = c1 = BC->vers[0].let;
  p1l = p1 = BC->vers[0].prob;
    if ((p1 > 140) &&
      ( memchr("ij?!",c1,4) || c1==invers_exm || c1==invers_qm ||
       (accent_tab[c1] /*&& language != LANG_RUSSIAN*/))
     )   // russian don't have accents
     continue;

  if (decidust(BC))
    p1=discrid(BC,MONdust);
  if (p1 > TRSG1 && !(language == PUMA_LANG_RUSSIAN && memchr("\xa3\x83\xf7",c1,3)))
   {   // allow glue with good 'Ё' 'Ј' 'u'
   BC->flg &= ~c_f_bad;
   BC->flg |= c_f_let;
   continue;
   }
  nsc=crepat(BC,&GL,3,0);              // close and far cells to list
  if (nsc < 2) continue;
  memcpy(&bc,BC,sizeof(bc));
  bdiff=BC->bdiff;
  dflag = BC->difflg & 0xf0;
  WS=BC->prevl;
  mn=glue(GL.complist, glue_pass);
  inc = erection_compose_inc(GL.ncell, GL.celist);
  if (mn == NULL) {  BC=WS->nextl; continue; }
  for (n=0; n < nsc; n++)
  {
    DC=GL.celist[n];
    if (DC->flg & c_f_dust)
      if (is_defis(DC))
        defl=1;
    GL.kitlist[n]=del_save_cell(DC);
  }
  ngc=0;
  WC=make_glued_cells(mn,WS,bdiff,dflag,bc,GL,ngc);    // new cell containing old pattern
  if (!WC || !better_with_dust(WC,GL,nsc,ngc,inc,c1l,p1l,p1,defl))
  {
  for (n=0; n < ngc; n++)
    del_cell(GL.nclist[n]);
  for (n=0; n < nsc; n++)
    rest_cell(GL.kitlist[n],WS);
  }
  BC=WS->nextl;
  }
 }


thread_local static char txt11[]="B-->B";
thread_local static char txt12[]="B-->L";
thread_local static char txt21[]="B<--B";
thread_local static char txt22[]="L<--B";

thread_local static int lll=0;
int16_t glue_to_o (uchar c2, uchar c3, cell *BC, cell *EC)
{
  if (
       ( ( c2=='(' ) || ( c2=='<')  )  &&
       ( ( c3==')' ) || ( c3=='>')  )
     )
     return 1;
  if (memchr("cC\xe1\x91",c2,4) &&
      !is_russian_baltic_conflict(c2)&&	// 17.07.2001 E.P.
	  !is_russian_turkish_conflict(c2)	// 21.05.2002 E.P.
	 )
    if ((c3==')') || (c3=='>'))
      if ((BC->col+BC->w+3) > EC->col)
        if ( (BC->h+2) >= EC->h )
          return 1;
  return 0;
}


// Two neighbour cells to be glued
struct GLUE_PAIR
 {
 cell *BC,*EC;            // the left one and the right one (BC: the glued one after success)
 cell *B1,*B2;            // the same ones, the bad one is the first
 cell *BD;                // dust between them, if fgd
 char  fgd;
 uchar c2,c3;             // letters
 uint16_t p1,p2,pt;       // probabilities; the glued one must have pt
 int16_t trsuccess;       //                                    and this one
 uchar rus_iee;           // flag to promote 'л'
 char  gtofl;             // the result must be 'o'
 };

enum PAIR_RESULT { PAIR_SKIPPED, PAIR_GLUED, PAIR_RESTORED };

// Two good letters look like the halves of a cut one
static bool looks_cut(GLUE_PAIR &P, uchar flb)
 {
 const uchar c2=P.c2, c3=P.c3;

    if(language==PUMA_LANG_RUSSIAN)
    {/* Valdemar patch some special cases */
     if(memchr("\xec\x9c\x9a",c2,3) &&
        !is_russian_baltic_conflict(c2) &&	// 17.07.2001 E.P.
		!is_russian_turkish_conflict(c2)&&	// 21.05.2002 E.P.
		 (memchr("/1!()\xf8",c3,6) || c3==liga_exm) && // 10.09.2000 E.P.
        flb == 2 && abs(P.BC->h - P.EC->h) < 4 &&
             abs(P.BC->row - P.EC->row) < 4
	) /*to paste л */
     { P.rus_iee = is_lower(c2) ? 1 : 2;   return true; }

       if(memchr("\xec\x9c\x9a",c2,3) &&
          !is_russian_baltic_conflict(c2) &&	// 17.07.2001 E.P.
		  !is_russian_turkish_conflict(c2)&&	// 21.05.2002 E.P.
		   c3=='|' && P.BC->vers[0].prob < 150
		 )
         return true; /* bad 'м' try to paste л */
    }
    if (memchr("lI1/J)!",c2,7) ||         // stick character ?
		c2==liga_i ||
		   language==PUMA_LANG_TURKISH &&  // 30.05.2002 E.P.
			(c2==i_sans_accent||c2==II_dot_accent)
			||
		c2==liga_exm
		)
      if (P.BC->cg_flag & c_cg_cutr)        // cut at right side
        if ((c3=='c') || (c3=='(') || (c3=='<') || (c3==')'))
          return true;
    if (memchr("lI1/J)!",c3,7) ||         // stick character ?
		c3==liga_i ||
		   language==PUMA_LANG_TURKISH &&  // 30.05.2002 E.P.
			(c3==i_sans_accent||c3==II_dot_accent)
			||
		c3==liga_exm
		)
      if (P.EC->cg_flag & c_cg_cutl)        // cut at left  side
        if ((c2=='c') || (c2=='(') || (c2=='<') || (c2==(uchar)'\x83'))
          return true;
  return false;
 }

// Glue the pair as two bad ones
static void as_two_bad(GLUE_PAIR &P)
 {
  ltoi=NULL;
  P.c2=1;    // dummy character, not to coincide with any pattern
  P.trsuccess=70;
  P.B1=P.BC; P.B2=P.EC;
  P.BD=P.BC->next;
  P.fgd = P.BD!=P.EC;                  // dust inside
 }

// Glue the pair as a bad one with a good one; false: they are not to be glued
static bool as_bad_and_good(GLUE_PAIR &P)
 {
 cell *BC=P.BC, *EC=P.EC, *&B1=P.B1, *&B2=P.B2, *&BD=P.BD;
 uint16_t &p1=P.p1, &p2=P.p2, &pt=P.pt;
 uchar &c2=P.c2;
 char  &fgd=P.fgd;
 uchar  *tx1, *tx2, **rp1, *rp2, *rps;

  P.trsuccess=140;
  BD=BC->next;
   fgd = 0;  // AL 940311
    if (BD!=EC) fgd=1;                   // dust inside
	if (!fgd) // Is it dust between comps
		{
		if(BD->flg & c_f_fict)
			return false; // Oleg 26-07-99
		}
  // if ((BC->flg & c_f_bad) || (BC->cg_flag & c_cg_rqdot))
  if (BC->flg & c_f_bad )   // 93.08.19 no more RQDOT
  {
    B1=BC; B2=EC; tx1=(uchar*)(txt11); tx2=(uchar*)(txt12);
    rp1=(uchar**)results_right_to_bad;
    rp2=letters_right_to_bad;
    rps=sticks_right_to_bad;
    rps[0] = liga_i;
  }
  // if ((EC->flg & c_f_bad) || (EC->cg_flag & c_cg_rqdot))
  else if (EC->flg & c_f_bad )   // 93.08.19 no more RQDOT
  {
    B1=EC; B2=BC; tx1=(uchar*)(txt21); tx2=(uchar*)(txt22);
    rp1=(uchar**)results_left_to_bad;
    rp2=letters_left_to_bad;
    rps=sticks_left_to_bad;
    rps[0] = liga_i;
	rps[1] = liga_exm; // 10.09.2000 E.P.
  }
  else
    return false;                      // both good and not to be glued
  p1 = B1->vers[0].prob;
  p2 = B2->vers[0].prob;
  c2 = B2->vers[0].let;
  ltoi=NULL;
  /**** 93.08.19 no more RQDOT
  if (B2->cg_flag & c_cg_rqdot)
   {
     glsnap('b',BC,tx1);
     pt = p2 = 190; goto trygl;
   }
  ***********  RQDOT *********/
  if (p2 < 140)
   { glsnap('b',BC,(pchar)(tx1)); pt=p2; }
  else
  {
    ltoi=(char*)(strchr(rps,c2));   // is letter a proper stick?
    if (ltoi)
      ltoi=(char*)(rp1[0]);
    else
    {
    ltoi=(char*)(strchr(rp2,c2));  // is letter in the list ?
    if (!ltoi ||
        is_russian_baltic_conflict(c2)||// 17.07.2001 E.P.
		is_russian_turkish_conflict(c2)	// 21.05.2002 E.P.
	   )
    {
       return false;
    }
    lton=ltoi-(char*)rp2;
    ltoi=(char*)(rp1[lton]);
    }
    glsnap('b',BC,(pchar)(tx2));
    pt=((p2<<1)+p1)/3;
  }
  return true;
 }

// Is the glued cell BC with the estimate i good enough ?
static bool good_pair(const GLUE_PAIR &P, cell *BC, int16_t i)
 {
 const uint16_t p1=P.p1, p2=P.p2, pt=P.pt;
 const uchar c2=P.c2, c3=P.c3, rus_iee=P.rus_iee;
 uchar cw;

  /* cursiv 'л' confuse with '¬' let's promote him */
  if( language == PUMA_LANG_RUSSIAN && rus_iee)
    if( rus_iee == 1 )
      promote(1,BC,'\xeb',60);
   else if(rus_iee == 2)
	      promote(1,BC,'\x9b',60);

  if (P.gtofl)
  { uchar vers_c;
    vers_c = BC->vers[0].let;
    if (! ( memchr("oO0\xae\x8e",vers_c,5) &&
			!is_russian_turkish_conflict(BC->vers[0].let)	// 21.05.2002 E.P.
		)
	   )
    {
      return false;
    }
  }
  if ((i<pt) || (i<P.trsuccess))               // 50 - bad symbol penalty
  {
    return false;
  }
  if (!ltoi)                           // not a  restricted result
    return true;
  cw = BC->vers[0].let;

  if (strchr(ltoi,cw) &&
      !is_russian_baltic_conflict(cw) &&	// 17.07.2001 E.P.
	  !is_russian_turkish_conflict(cw)&&	// 21.05.2002 E.P.
	  (
		// Сомнительные приклейки i_sans_accent 27.06.2002 E.P.
		!is_bad_turkish_glue(c2,c3,cw) ||
			( i > 220 && (i+i) > (p1+p2) )
	  )
	 )
    return true;
  if (i > p2 ||
      (c2=='|' && i > p1)
     )                          // more than biggest
    return true;
  if ((cw=='m') && (c2=='r'))
  {
    if ((i > 220) && ((i+i) > (p1+p2)))
      return true;
  }
  if( language==PUMA_LANG_RUSSIAN && BC->vers[0].prob>230 &&
      c2==(uchar)'\xaf' && c3==(uchar)'\xf8' && cw==(uchar)'\xf5' )
      return true; // Oleg : 30-03-1995 : near cursive rus n+cursive rus ge
  return false;
 }

static PAIR_RESULT glue_pair(GLUE_PAIR &P, s_glue &GL)
 {
 cell *&BC=P.BC, *EC=P.EC, *B1=P.B1, *B2=P.B2, *BD=P.BD, *WS;
 const char fgd=P.fgd;
 int16_t   i, j, dist, ndist, wdg, bdiff;
 char dflag;
 void  *k1, *k2, *k3;
 c_comp *S[8];
 char sgfl, flgBOX;
 MN  *mn;
 cell w;
 SVERS svv1, sav1, sav2;
 int16_t inc=0;     cell *C[8];
 bool made=true;

					       // Check width of compound letter
  i=BC->r_col+BC->w;
  j=EC->r_col+EC->w;
  wdg = j - BC->r_col;
  dist=EC->r_col-i; ndist = 3;
  if (fgd) // Is it dust between comps
  {
    if(BD->flg & c_f_space) return PAIR_SKIPPED; // Valdemar 12-09-95 07:08pm
    dist -= BD->w;
    ndist = 6;
  }
  /* Valdemar 12.11.93
   There is none-serific л that lay so far */
  if(language == PUMA_LANG_RUSSIAN ){
   if(BC->stick_inc == NO_INCLINE)   // inc don't counted
       stick_center_study(BC,NULL,1);
    if(EC->stick_inc == NO_INCLINE)
       stick_center_study(EC,NULL,1);
   if(memchr("\xec\x9c\x9a",BC->vers[0].let,3) &&
      !is_russian_baltic_conflict(BC->vers[0].let) &&	// 17.07.2001 E.P.
	  !is_russian_turkish_conflict(BC->vers[0].let)		// 21.05.2002 E.P.
	 )
	   ndist += BC->h/10 + 1;
   else if(BC->stick_inc && EC->stick_inc )
   {  ndist += BC->h/6; diff_st.broken_ii=1; ltoi=NULL;}
  }      // end if lang RUSSIAN
  if (dist > ndist)
    return PAIR_SKIPPED;
  if (wdg > 2*B1->h)
    return PAIR_SKIPPED;

				       // Glue only 2 components
  WS=BC->prevl;
  S[0]=B1->env;
  S[1]=B2->env;
  S[2]=NULL;
  C[0]=BC;
  C[1]=EC;
  inc = erection_compose_inc(2, C);
  if (fgd)
   { S[2]=BD->env; S[3]=NULL; }
				       // Try to glue and if success
				       //     try to recognize
  mn=glue(S,2);        // allow distant glue at top and bottom
  if (mn == NULL) return PAIR_SKIPPED;

  if (mn->mnnext || diff_st.broken_ii)   // glued
   {
   flgBOX=1;                            // try to recognize by BOX
				       //     compound component
   memcpy(&w,BC,sizeof(w));
   // perform "crepat" actions: collect cells and envelopes
   if( fgd ){
   GL.celist[0]=B1;
   GL.celist[1]=B2;
   GL.celist[2]=BD;
   GL.celist[3]=NULL;
   GL.maxlist[0]=B1;
   GL.maxlist[1]=B2;
   GL.maxlist[2]=BD;
   GL.maxlist[3]=NULL;
   GL.maxnc = 3;
   GL.ncell=3;
   GL.var = 0; GL.fres = 0;
   GL.arg=0;
   //GL.flarg=GFfinal+GFcut;
   GL.flarg=GFcut;
   GL.complist[0]=B1->env;
   GL.complist[1]=B2->env;
   GL.complist[2]=BD->env;
   GL.complist[3]=NULL;
   inc = erection_compose_inc(3, GL.celist);
   }
   else { // no dust inside
   GL.celist[0]=B1;
   GL.celist[1]=B2;
   GL.celist[2]=NULL;
   GL.maxlist[0]=B1;
   GL.maxlist[1]=B2;
   GL.maxlist[2]=NULL;
   GL.maxnc = 2;
   GL.ncell=2;
   GL.var = 0; GL.fres = 0;
   GL.arg=0;
   //GL.flarg=GFfinal+GFcut;
   GL.flarg=GFcut;
   GL.complist[0]=B1->env;
   GL.complist[1]=B2->env;
   GL.complist[2]=NULL;
   inc = erection_compose_inc(2, GL.celist);
   }
   i=0;
   if ( crecell(B1,&GL,3) >= 0)  // (otherwise make_broken_raster rejects cells)
   {
   SBOX_to_static();
   SBOX_to_GL(&GL);
   sgfl = BC->cg_flag;
   BC->cg_flag |= c_cg_noenv;  // no envelope provided
   set_bad_cell(BC);
   dmBOX(BC,&GL);
   BC->cg_flag = sgfl;
   i= BC->vers[0].prob;
   }
   }
  else
   {
   flgBOX=0;
   bdiff=B1->bdiff; dflag = BC->difflg;
   save_vers(B1,&sav1);
   save_vers(B2,&sav2);
   k1=del_save_cell(B1);
   k2=del_save_cell(B2);
   if (fgd) k3=del_save_cell(BD);
   BC=create_cell(mn,WS,(char)bdiff, dflag);
   inter_diff(BC);
   made = BC->env != NULL;            // NOT to recog dust
   if (made)
   {
   set_erection(BC, inc);
   GL.arg = GAtigr + GAown;
   //GL.flarg = GFfinal + GFcut;
   GL.flarg = GFcut;
   cposd.flag=8;
   i=0;
   if (BC && (BC->flg & (c_f_bad | c_f_let)))
     i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
   }
   }

  if (made && good_pair(P,BC,i))         // accept new cells
  {
  if (BC->nextl->cg_flag & c_cg_cutl) BC->cg_flag |= c_cg_cutr;
  if (BC->prevl->cg_flag & c_cg_cutr) BC->cg_flag |= c_cg_cutl;
  if (flgBOX)
   {
     collect_pat(BC,&GL,NULL);
   }
  else
  {
     if (GL.var == 8)
        finpat(BC, &GL, 8, 0, 32);
  }
  return PAIR_GLUED;
  }

                                       // restore pre-glue cells
  if (flgBOX)
  {
   memcpy(BC,&w,sizeof(w));
  }
  else
  {
   del_cell(BC);
     // AL 940311 change order of crete_cell's: k1 [k3] k2
     BC=rest_cell(k1,WS);
     i=0;
   if (BC && (BC->flg & (c_f_bad | c_f_let)))
   {
     i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
        if ((BC->flg & c_f_bad) && sav1.nvers)
        rest_vers(BC,&sav1);
     }
     if (fgd) rest_cell(k3,WS);
     BC=rest_cell(k2,WS);
   i=0;
   if (BC && (BC->flg & (c_f_bad | c_f_let)))
   {
     i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
     if ((BC->flg & c_f_bad) && sav2.nvers)
      rest_vers(BC,&sav2);
   }
   BC = WS->nextl;
  }
  return PAIR_RESTORED;
 }

static void glue_let_bad()
 {
 uchar flb;
 GLUE_PAIR P;
 cell *&BC=P.BC, *&EC=P.EC, *BP;
 s_glue GL={0};

 lll++;
 // 1st pass:  B+B  only; 2nd one: glue backward two bad cells;
 // russian have a special (3rd) pass to paste 'л'
 for (flb=0; flb <= (language==PUMA_LANG_RUSSIAN ? 2 : 1); flb++)
 {
 BC=cell_f();
 while (1)
  {
  BC=BC->nextl;
  if (!BC) break;
  EC=BC->nextl;
  BP=BC->prevl;
  if (!EC) break;                      // BC = dummy cell at end
  if (!EC->next) break;                // EC = dummy cell at end
  if( BC->accent_leader )
    continue; // Oleg : 06/10/97 17:51 : can't glued fictive images
  P.rus_iee = 0;                        // flag to promote 'л'
  diff_st.broken_ii = 0;                        // two sticks flag
   if (!tsimple(BC)) continue;          // not simple ( "glued" earlier)
   if (!tsimple(EC)) continue;          // not simple ( "glued" earlier)
   if(BC->cg_flag & c_cg_noglue ||
      EC->cg_flag & c_cg_noglue ) continue; // Valdemar 12-09-95 06:47pm
   P.gtofl = 0;
   P.c2 = P.c3 = 0;	// (no letters: is_bad_turkish_glue reads them below)
  if (BC->nvers && EC->nvers)  // recovering after stick cut
  {
    P.c2=BC->vers[0].let;
    P.c3=EC->vers[0].let;
    P.p1=P.p2=P.pt=0;   // allow any glue estimate
    if (glue_to_o(P.c2,P.c3,BC,EC))
    {
      P.gtofl = 1;
      as_two_bad(P);
      if (glue_pair(P,GL) != PAIR_RESTORED)
        continue;
      P.gtofl = 0;                     // (+)--> o failed; make registered
    }
    BC=BP->nextl;
    EC=BC->nextl;
    if( !EC ) break; //. Oleg : 23mar00
    if( language==PUMA_LANG_RUSSIAN &&
        ((P.c2=='>' && P.c3=='>') || (P.c2=='<' && P.c3=='<')) &&
        BC->vers[0].prob > 200 && EC->vers[0].prob > 200 )
       continue; // stay till punctuation
    if (looks_cut(P,flb))
    {
      as_two_bad(P);
      glue_pair(P,GL);
      continue;
    }
  }
  if (flb == 2)
	  continue; // 3nd pass - glue 'л'
  if (flb)      // 2nd pass - good to bad
  {
	  if (!as_bad_and_good(P))
		  continue;
  }
  else
  {
	  if (!(BC->flg & c_f_bad) || (!(EC->flg & c_f_bad)))
		  continue;

	  P.p1 = BC->vers[0].prob;
	  P.p2 = EC->vers[0].prob;
	  P.pt= MAX(P.p1,P.p2);
	  as_two_bad(P);
  }
  glue_pair(P,GL);
  }
 }
 }

static void glue_dust_dust()
 {
 int16_t  i,j, bdiff;
 char dflag;
 cell *BC, *EC, *WS;
 void *k1, *k2;
 c_comp *S[8];
 cell   *C[8]; int16_t inc=0;
 MN  *mn;
 SVERS svv1, sav1, sav2;
 s_glue GL = {};

 BC=cell_f();
 while (1)
  {
  BC=BC->next;
  if (!BC) break;
  EC=BC->next;
  if (!EC) break;                      // BC = dummy cell at end
  if (!EC->next) break;                // EC = dummy cell at end
  if (!(BC->flg & c_f_dust)) continue;
  if (!(EC->flg & c_f_dust)) continue;
  if( BC->accent_leader )
    continue; // Oleg : 06/10/97 17:51 : can't glued fictive images
  i=MAX(EC->r_col+EC->w,BC->r_col+BC->w)-BC->r_col;
  j=MAX(EC->r_row+EC->h,BC->r_row+BC->h);
  j-=MIN(EC->r_row,BC->r_row);
  if (i < 10) continue;
  if (j < 10) continue;
				       // Check width of compound letter
  i=EC->r_col+EC->w;
  if (i < (j=BC->r_col+BC->w)) i=j;
  i-=BC->r_col;
  if (i > (BC->h <<1)) continue;
				       // Glue only 2 components
  WS=BC;
  while (1)
   {
   WS=WS->prev;
   if (WS->flg & (c_f_let|c_f_bad)) break;
   if (WS->flg & c_f_fict) break;
   }

  S[0]=BC->env;
  S[1]=EC->env;
  S[2]=NULL;
  C[0]=BC;
  C[1]=EC;
  inc = erection_compose_inc(2, C);
				       // Try to glue and if success
  mn=glue(S,0);        //   try to recognize
  if (mn == NULL) {  continue; }
  if (mn->mnnext) continue;            // not glued
  // dusts MUST be GLUED, not COLLECTED  (changing cell type "dust" to "bad")

   bdiff=BC->bdiff; dflag = BC->difflg & 0xf0;
   save_vers(BC,&sav1);
   save_vers(EC,&sav2);
   k1=del_save_cell(BC);
   k2=del_save_cell(EC);
   BC=create_cell(mn,WS,(char)bdiff,dflag);
   inter_diff(BC);
   i=0;
   if (BC->env && !(BC->flg & c_f_dust))
    {
   set_erection( BC, inc );
   GL.arg = GAtigr + GAown;
   // GL.flarg = GFfinal + GFcut;
   GL.flarg = GFcut;
   cposd.flag=8;
   if (BC && (BC->flg & (c_f_bad | c_f_let)))
     i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
    }
  if (i<140)                           // 50 - bad symbol penalty
   {
    del_cell(BC);
    BC=rest_cell(k2,WS);
    i=0;
    if (BC && (BC->flg & (c_f_bad | c_f_let)))
    {
      i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
      if ((BC->flg & c_f_bad) && sav2.nvers)
        rest_vers(BC,&sav2);
    }
    BC=rest_cell(k1,WS);
    i=0;
    if (BC && (BC->flg & (c_f_bad | c_f_let)))
    {
      i=estcomp('b',BC,&svv1,140,0,0,&GL,&cposd,&cposd,0,0,0);
      if ((BC->flg & c_f_bad) && sav1.nvers)
        rest_vers(BC,&sav1);
    }
   }
  }
 }


static int16_t contain(cell *new_, cell *old)
//
//	This procedure check whether new cell contains old one.
//
 {

 if (new_->r_col > old->r_col)
  return 0;
 if (new_->r_col+new_->w < old->r_col+old->w)
  return 0;
 if (new_->r_row > old->r_row)
  return 0;
 if (new_->r_row+new_->h < old->r_row+old->h)
  return 0;
 return 1;
 }

void glsnap(char I, cell *C, const char *txt)
 {

 return;
 }


#ifdef UFA
extern uchar pitch;
static void glue_all_dusts()
 {
s_glue GLG;
B_LINES bl;
int16_t f_u,f_d,f_r,f_l;
cell *BC,*EC,*C;
int16_t ngl=0,row,col,w,h,ngreat;
int16_t rrow,rcol;


BC=cell_f();

while (1)
 {
 EC = BC;
 while( (EC=EC->next)->next && !(EC->flg&(c_f_let|c_f_fict))
        && !((EC->flg&c_f_bad)&&EC->nvers>0) );
  if( (BC->flg&c_f_fict) && (EC->flg&c_f_fict) ) break;
  if( BC->next!=EC )
    {
    get_b_lines(BC,&bl);
    f_u = bl.b1;
    f_d = bl.b3;
    f_l = MAX(BC->next->col,(BC->flg&c_f_fict)?0:BC->col+BC->w+2);
    f_r = MIN(EC->prev->col+EC->prev->w,((EC->flg&c_f_fict)?10000:EC->col)-2);
    if(f_r-f_l<pitch )
    {
    row = f_d; col = f_r;
    h   = f_u; w   = f_l;
    memset(&GLG,0,sizeof(GLG));
    for(ngreat=1,ngl=0,C=BC;C!=EC->next;C=C->next)
      {
      if( !(C->flg&(c_f_dust|c_f_bad)) )  continue;
      if( C->row+C->h<f_u || C->row>f_d || C->col+C->w<f_l || C->col>f_r )
        continue;
      if( C->row<row )     {row = C->row;     rrow = C->r_row;}
      if( C->row+C->h>h )   h   = C->row+C->h;
      if( C->col<col )     {col = C->col;     rcol = C->r_col;}
      if( C->col+C->w>w )   w   = C->col+C->w;
      GLG.celist[ngl]=C;
      GLG.maxlist[ngl]=C;
      GLG.complist[ngl]=C->env;
      if( C->env->scale>ngreat ) ngreat=C->env->scale;
      ngl++;
      if( ngl==MAX_CELLS_IN_LIST-1 )  break;
      }
    h -= row;
    w -= col;
    ngreat = 1<<ngreat;
    if( ngl>1 && w*ngreat>pitch/2 && h>((bl.b3-bl.b2)*3)/4 )
       {
       GLG.row   = row; GLG.col  = col;
       GLG.width = w; GLG.height = h;
       GLG.ncell = ngl;
       GLG.maxnc = ngl;
       GLG.complist[ngl]=0;
       GLG.celist[ngl]  =0;
       GLG.maxlist[ngl] =0;

       GLG.arg = GABOXR;
       GLG.flarg = GFcut;
       cposd.flag=8;

       C = new_cell();
       if ( crecell(C,&GLG,3) >= 0)  /* make_broken_raster rejects cells */
         {
         C->col = col;
         C->row = row;
         C->r_col = rcol;
         C->r_row = rrow;
         C->w   = w;
         C->h   = h;
         C->flg = c_f_bad;

         insert_cell(C,BC);
         set_bad_cell(C);
         compose_cell_save(2,GLG.celist,C);
         dmBOX(C,&GLG);
         if( C->vers[0].prob>TRSG2-20 )
          C->flg = c_f_let;
         else
          C->flg = c_f_bad;

        C->cg_flag = 8|c_cg_comp;  /* no envelope provided */
        compose_cell(ngl,GLG.celist,C);
        EC=C;
        } /* end of crecell */
       else
        free_cell(C);
       } /* end of ngl>1 */
    } /* end of many dusts */
    } /* end of normal width */
  if( EC->next==NULL )  break;  /* EC is last letter */
  BC = EC;
  } /* end of loop */


return;
} /* end glue_all_dusts */

#endif

Bool config_III(cell *BC,cell *EC, cell *ECN)
{
return(  (EC->flg&c_f_bad) &&
       (ECN->flg&c_f_let) &&
       BC->broken_II && (BC->flg&c_f_let) && BC->nvers>0 &&
       (BC->vers[0].let==(uchar)'\xaf' ||
       BC->vers[1].let==(uchar)'\xaf'&& BC->vers[1].prob==BC->vers[0].prob ||
       BC->vers[2].let==(uchar)'\xaf'&& BC->vers[2].prob==BC->vers[0].prob) );

}

Bool config_CapRusGe_and_bad(cell *BC,cell *EC)
{
cell *BP,*BPP;
BP  = ( BC!=cell_f())?BC->prev:NULL;
if( !BP )	return FALSE;
BPP = ( BP!=cell_f())?BP->prev:NULL;
if( !BPP )	return FALSE;

return ( !(BP->flg&c_f_fict) && !(BC->flg&c_f_fict) && !(EC->flg&c_f_fict) &&
         (BP->nvers>0 && memchr("\xeb\xae\xe3\xa0\xa5\xa8\xed",BP->vers[0].let,7) &&
			!is_russian_baltic_conflict(BP->vers[0].let)&&	// 17.07.2001 E.P.
			!is_russian_turkish_conflict(BP->vers[0].let)	// 21.05.2002 E.P.
		 ||
         BP->nvers>0 && BP->vers[0].let=='|' &&
           BPP!=NULL && BPP->nvers>0 && BPP->vers[0].let==(uchar)'\xec' &&
			!is_russian_baltic_conflict(BPP->vers[0].let) &&// 17.07.2001 E.P.
			!is_russian_turkish_conflict(BPP->vers[0].let)	// 21.05.2002 E.P.
		 )&&
         BC->nvers>0 && BC->vers[0].let==(uchar)'\x83' && BC->vers[0].prob<220 &&
         EC->nvers<1 );
}

Bool config_brace_and_K(cell *BC,cell *EC)
{
return( BC->nvers>0 && BC->vers[0].let==(uchar)'>' &&
        EC->nvers>0 && EC->vers[0].let==(uchar)'\xaa' &&
        EC->col - BC->col - BC->w<3 );
}
thread_local static s_glue GLG;
thread_local static cell *C;

void glue_III()
 {
cell *BC,*EC;
int16_t ngl=0,row,col,w,h, inc=0;
int16_t rrow,rcol;
uchar res[30];


BC=cell_f();

while (1)
 {
 EC = BC->next;
 res[0]='\0';
 if( config_III(BC,EC,EC->next) || config_III(EC,BC,BC->prev) )
  strcat((char*)(res),"\xe8\x98");

 if( config_CapRusGe_and_bad(BC,EC) )
	{
	 if (is_turkish_language(language)) // 21.05.2002 E.P.
		strcat((char*)(res),"\x89");
	 else
		strcat((char*)(res),"\xa9\x89");
	}

 if( config_brace_and_K(BC,EC) )
  strcat((char*)(res),"\xa6\x86");
 if( res[0] )
    {
    memset(&GLG,0,sizeof(GLG));
    row  = BC->row;   col=BC->col;
    rrow = BC->r_row; rcol = BC->r_col;
    h   = BC->row+BC->h; w=BC->col+BC->w;
    for(ngl=0,C=BC;C!=EC->next;C=C->next)
      {
      if( C->row<row )     {row = C->row;     rrow = C->r_row;}
      if( C->row+C->h>h )   h   = C->row+C->h;
      if( C->col<col )     {col = C->col;     rcol = C->r_col;}
      if( C->col+C->w>w )   w   = C->col+C->w;
      GLG.celist[ngl]=C;
      GLG.maxlist[ngl]=C;
      GLG.complist[ngl]=C->env;
      ngl++;
      if( ngl==MAX_CELLS_IN_LIST-1 )  break;
      }
    h -= row;
    w -= col;

    GLG.row   = row; GLG.col  = col;
    GLG.width = w; GLG.height = h;
    GLG.ncell = (uchar)ngl;
    GLG.maxnc = (uchar)ngl;
    GLG.complist[ngl]=0;
    GLG.celist[ngl]  =0;
    GLG.maxlist[ngl] =0;
    GLG.arg = GABOXR;
    GLG.flarg = GFcut;
    cposd.flag=8;

    C = new_cell();
    if ( crecell(C,&GLG,3) >= 0)  /* make_broken_raster rejects cells */
      {
      C->col = col;
      C->row = row;
      C->r_col = rcol;
      C->r_row = rrow;
      C->w   = w;
      C->h   = h;
      C->flg = c_f_bad;

      insert_cell(C,BC);
      set_bad_cell(C);
      inc = erection_compose_inc(GLG.ncell, GLG.celist);
      set_erection(C,inc);
      compose_cell_save(2,GLG.celist,C);
      dmBOX(C,&GLG);
      if( C->vers[0].prob>TRSG2-20 && memchr(res,C->vers[0].let,strlen((const char*)(res))) &&
		  !is_russian_baltic_conflict(C->vers[0].let) &&// 17.07.2001 E.P.
		  !is_russian_turkish_conflict(C->vers[0].let)	// 21.05.2002 E.P.
		)
        {
        C->flg = c_f_let;
        C->cg_flag = 8|c_cg_comp;  /* no envelope provided */
        compose_cell(2,GLG.celist,C);
        EC=C;
        } /* save good glue */
      else
        del_cell(C);
      } /* end of crecell */
      else
        free_cell(C);

      }

  if( EC->next==NULL )  break;  /* EC is last letter */
  BC = EC;
 } /* end of loop */


return;
} /* end glue_III */

// 27.06.2002 E.P.
int16_t is_bad_turkish_glue(uchar c1, uchar c2, uchar c3)
{
/*
	Определение неудачной турецкой склейки. 27.06.2002 E.P.

	с1 - левая половина
	с2 - правая половина
	с3 - результат склейки

*/
	if (!is_turkish_language(language))
		return FALSE;

	if (
		c2==i_sans_accent && c3=='h'
	   )
		return TRUE;

	return FALSE;
}
