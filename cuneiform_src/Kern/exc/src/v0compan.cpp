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

#include <stdio.h>
#include "globus.h"
#include "struct.h"
//#include "func.h"
#include "v1comp.h"
#include "seglines.h"
struct main_memory_str; using Ecom = main_memory_str;
//#include "status.h"
#include "msgerr.h"
#include "excstate.h"

thread_local extern struct main_memory_str Q;

extern Bool16 component_account(void);
extern void alone_comp(void);
extern void picture_process(MN * mn);
extern void SpecCompPut (MN * mn);

void set_active_MN(MN * mnnew,MN * mnold); // pic_apx.c
MN * accept_greate_picture(MN * mn);        // pic_apx.c

thread_local static BWS *op, *np;    // pointers to segment representation
thread_local static int16_t ol,nl;       // location counters

static void simple_cont();
static void dead_line();
static void new_line();
static void merge_lines();
static void new_line_cont();
static void no_box();

void analise()
{
 struct Actions
 {
  void simple_cont() const   { ::simple_cont(); }
  void new_line_cont() const { ::new_line_cont(); }
  void merge_line() const    { ::merge_lines(); }
  void new_line() const      { ::new_line(); }
  void dead_line() const     { ::dead_line(); }
 };
 op = Q.oldline; np = Q.newline;
 LinePairWalk(op, np, ol, nl, Actions()).run(0);
}

static void simple_cont()
{
 BOX * bp, *bpp;
 BOXINT * ip;
 MN * mn;

 bp = op->box;
 ip = (BOXINT *) ((uchar*)bp + bp->boxptr);
 while (bp->boxptr > BOXBOUNDARY)       // the box is full
  {
   if (bp->boxptr == BOXSIZE)     // double fax forcing
    { bp->boxptr = sizeof(BOX) + sizeof(LNSTRT); np->box = bp; return; }

   ip->l = -1;
   if ((bpp = Q.boxalloc) != NULL)      // go on in a new one
    {
     Q.boxalloc = bpp->boxnext;
     bpp->boxnext = bp->boxnext; bp->boxnext = bpp;
     mn = bpp->boxmain = bp->boxmain; mn->mnboxcnt++; bp = bpp;
     bp->boxleft = (bp->boxright = nl) - np->b; bp->boxflag = 0;
     bp->boxptr = sizeof(BOX);
    }
   else
    {
     no_box();
     bp = op->box;
    }
   ip = (BOXINT *) ((uchar*)bp + bp->boxptr);
  }

 ip->l = np->b; ip->d = nl-ol; bp->boxptr += sizeof(BOXINT);
 if (nl > bp->boxright) bp->boxright = nl;
 if (nl - ip->l < bp->boxleft) bp->boxleft = nl-ip->l;
 np->box = bp;
}

static void new_line()
{
 BOX * bp;
 MN * mn;
 LNSTRT * lp;
 while ((bp = Q.boxalloc) == NULL) no_box();
 if ((mn = Q.mainalloc) == NULL) error_exit (ERR_comp, 3);
 Q.mainalloc = (MN *) (mn->mnfirstbox);

 mn->mnfirstbox = bp; mn->mncounter = mn->mnboxcnt = 1; mn->mnflag = 0;
 mn->mnlines = mn->mnbegs = 1; mn->mnends = 0;

 Q.boxalloc = bp->boxnext; bp->boxnext = NULL; np->box = bp;
 bp->boxflag = BOXFREEBEG; bp->boxptr = sizeof(BOX) + sizeof(LNSTRT);
 lp = (LNSTRT *)((uchar*)bp + sizeof(BOX));
 mn->mnupper = lp->y = Q.lineno; bp->boxmain = mn;
 bp->boxright = lp->x = nl; bp->boxleft = nl - (lp->l = np->b);
 if (cdata.double_fax)  { mn->mnupper++; lp->y++; bp->boxptr = BOXSIZE; }
}

static void new_line_cont()
{
 MN * mn;
 BOX *bp, *bpp;
 LNSTRT *lp;
 mn = (bpp = (np-1)->box)->boxmain;
 while ((bp = Q.boxalloc) == NULL) no_box();
 Q.boxalloc = bp->boxnext; bp->boxnext = bpp->boxnext; bpp->boxnext = bp;
 np->box = bp;

 mn->mnlines++; mn->mncounter++; mn->mnboxcnt++;

 bp->boxptr = sizeof(BOX) + sizeof(LNSTRT); bp->boxmain = mn;
 bp->boxflag = BOXBEG; bp->boxleft = nl;
 lp = (LNSTRT *)((uchar*)bp + sizeof(BOX));
 nl += (lp->l = np->b); bp->boxright = lp->x = nl; lp->y = Q.lineno;
}

static void merge_lines()
{
 BOX *bp, *bpp;
 MN *mn, *mnn, *mnw;
 BOXINT *ip;
 uint16_t n;

 bp = op->box; ip = (BOXINT *)((uchar*)bp + (bp->boxptr)++); ip->l = 0;
 bp->boxflag |= BOXEND;
 bp->boxey = Q.lineno; bp->boxel = op->b; bp->boxex = ol;

 mn = bp->boxmain; bpp = np->box; mnn = bpp->boxmain;
 if (mn == mnn) { mn->mncounter--; return; }

 if ((n = mn->mnboxcnt) > usual_box_count)
  {if (n > mnn->mnboxcnt) {n = mnn->mnboxcnt; mnw = mnn; mnn = mn; mn = mnw;}}

 set_active_MN(mnn,mn); // Vald for picture extraction

 mnn->mnflag |= mn->mnflag; mnn->mncounter += mn->mncounter - 1;
 mnn->mnlines += mn->mnlines; mnn->mnbegs += mn->mnbegs;
 mnn->mnends += mn->mnends; mnn->mnboxcnt += n;
 if (mn->mnupper < mnn->mnupper) mnn->mnupper = mn->mnupper;

 bp = (BOX*)(mn->mnfirstbox); bpp = (BOX*)(mnn->mnfirstbox); mnn->mnfirstbox = bp;
 mn->mnfirstbox = (BOX *) Q.mainalloc; Q.mainalloc = mn;
 while (--n) { bp->boxmain = mnn; bp = bp->boxnext; }
 bp->boxmain = mnn; bp->boxnext = bpp;
 return;
}


static void dead_line()
{
 BOX *bp, *bpp;
 BOXINT *ip;
 MN *mn;
 uint16_t lnum;
 Bool16 lcomp;

 bp = op->box; lnum = Q.lineno;

 if (cdata.double_fax)
  {
//      Double Fax preprocessing
   lnum--;
   while (bp->boxptr < sizeof(BOX) + sizeof(LNSTRT))    // back to the box before
    {
     mn = bp->boxmain; mn->mnboxcnt--; bpp = (BOX*)(mn->mnfirstbox);
     while (bpp->boxnext != bp) bpp = bpp->boxnext;
     bpp->boxnext = bp->boxnext; bp->boxnext = Q.boxalloc;
     Q.boxalloc = bp; bp = bpp; op->box = bp;
    }
   ip = (BOXINT *)((uchar*)bp + bp->boxptr);
   if (bp->boxptr > sizeof(BOX) + sizeof (LNSTRT))
    { (ip-1)->l = 0; bp->boxptr -= sizeof (BOXINT) + 1; }
   else
    { ip->l = 0; mn = bp->boxmain;
      if (mn->mnupper == lnum)
       {mn->mnupper--; ((LNSTRT *)((uchar*)bp + sizeof(BOX)))->y--; }
    }
  }
 else
  {
   ip = (BOXINT *)((uchar*)bp + bp->boxptr);
   ip->l = 0; bp->boxptr++;     // if regukar case
  }

//      Finish the line
 bp->boxey = lnum; bp->boxex = ol; bp->boxel = op->b;
 bp->boxflag |= BOXFREEEND;
 mn = bp->boxmain; mn->mnends++;
 if (--(mn->mncounter)) return;

//      Component dies
 mn->mnlower = lnum; cdata.main_number_ptr = mn;
 lcomp = component_account();
 bp = Q.boxalloc; Q.boxalloc = cdata.boxchain; cdata.dl_last_in_chain->boxnext = bp;
 if (lcomp)
    alone_comp();
 else
    picture_process (mn);
 mn->mnfirstbox = (BOX *)(Q.mainalloc); Q.mainalloc = mn;
}

static void no_box()
{
 BWS * bwp;
 BOX *bp, *bpp, *bww;
 MN *mn, *mmax;
 LNSTRT *lp;
 int16_t left, right;
 uint16_t n, i;
 //     Clear references to box in the new line
 bwp = np; do bwp->box = NULL; while ((bwp++)->w > 0);
 //     Look for main number with maximal box number
 for (i = 0, n=0, mn = mmax = Q.mnstart; i<SEG_MAX_NUM; i++, mn++)
  {
   if ((mn->mnboxcnt > n) && mn->mncounter )
    { n = mn->mnboxcnt; mmax = mn; }
   else
    if (mn->mnboxcnt == 0) break;
  }
 SpecCompPut(mmax);     // Save information about component to delete
 accept_greate_picture(mmax); // Vald for picture extaction

 // Mark all boxes within component
 for (i=0, bp = (BOX*)(mmax->mnfirstbox); i<n; i++, bp = bp->boxnext) bp->boxwf = 1;

 for (i=0, bwp = Q.oldline; i<2; i++, bwp=Q.newline)
  {
   n=0; do
    {
     if ((bp=bwp->box) != NULL)
       if (bp->boxmain == mmax)
        {
         bp->boxwf = 0; bp->boxptr = sizeof(BOX) + sizeof(LNSTRT);
         lp = (LNSTRT *)((uchar*)bp + sizeof(BOX));
         lp->y = Q.lineno - 1 + i; lp->x = n + (lp->l = bwp->b);
         bp->boxflag = BOXFREEBEG;
        }
     n += bwp->b + bwp->w;
    } while ((bwp++)->w > 0);
  }


 n= mmax->mnboxcnt; bpp = NULL; mmax->mnflag = mnpicture; mmax->mnboxcnt = 0;
 bp = (BOX*)(mmax->mnfirstbox); left = bp->boxleft; right = bp->boxright;

 while (bp)
  {
   if (bp->boxleft <= left) left = bp->boxleft;
   if (bp->boxright >= right) right = bp->boxright;
   if (bp->boxwf)
    {
     bp->boxmain = NULL;
     bww = bp->boxnext; bp->boxnext = Q.boxalloc; Q.boxalloc = bp;
     bp = bww;
     continue;
    }
   if (bpp) bpp->boxnext = bp; else mmax->mnfirstbox = bp;
   bpp = bp; bp = bp->boxnext; mmax->mnboxcnt++;
   if (--n == 0) error_exit(ERR_comp,4);
  }

 bpp->boxnext = NULL; bpp = (BOX*)(mmax->mnfirstbox);
 bpp->boxleft = left; bpp->boxright = right;
}
