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
#include <string.h>
#include <stdio.h>
/*#include <io.h>*/
#include <ctype.h>

#define PC_TYPE 0

#include "leo.h"
#include "alphaset.h"

#include "r35.h"
#include "evn.h"
#include "msk.h"
#include "std.h"
#include "leo_tune.h"
#include "leo_func.h"
#include "snptools.h"

uchar leo_alpha_type, prn_roma_regim;
//extern int nNdxHei;
extern int32_t   GLU_all,
        GLU_rus ,
        GLU_dig ,
        GLU_rom ,
        GLU_rall;
extern int32_t  leo_MSK_ndx[];

unsigned char alphabet[256];

Bool32 leo_add_vers(RecVersions *dst, RecVersions *src)
{
int i,j;
if( !src->lnAltCnt )
	return FALSE;
for(i=dst->lnAltCnt,j=0;i<REC_MAX_VERS && j<src->lnAltCnt; i++, j++)
  dst->Alt[i] = src->Alt[j];
dst->lnAltCnt = i;
return TRUE;
}

int leo_exist_code(RecVersions *ver, uchar code)
{
int i;
for(i=0;i<ver->lnAltCnt;i++)
	{
	if( ver->Alt[i].Code==code )
		return i;
	}
return -1;
}





int32_t cmp_prob( const void *a, const void *b)
{
return (int32_t)(((RecAlt *)b)->Prob) - (int32_t)(((RecAlt *)a)->Prob) ;
}

int leo_sort_vers_prob(RecVersions *v)
{
int i,n0,n1;
uchar c0,c1;
RecAlt a0,a1;
stdQsort(v->Alt,v->lnAltCnt,sizeof(RecAlt),cmp_prob);
if( v->lnAltCnt>1 && v->Alt[0].Prob==v->Alt[1].Prob )
	{
	c0 = v->Alt[0].Code;
	c1 = v->Alt[1].Code;
    a0 = v->Alt[0];
	a1 = v->Alt[1];

	for(n1=n0=i=0;i<v->lnAltCnt; i++)
		{
		n0 += (v->Alt[i].Code==c0);
		n1 += (v->Alt[i].Code==c1);
		}
	if( n1>n0 )
		{
        //a0.Code=c1;
		//a1.Code=c0 ;
        v->Alt[0]=a1;
		v->Alt[1]=a0;

		}
	}
return v->lnAltCnt;
}


void leo_compress( RecVersions *v)
{
uchar alph[256];
RecVersions c;
int i,j;

memcpy(&c,v,sizeof(RecVersions));
memset(alph,0,256);
for(j=i=0;i<v->lnAltCnt;i++)
	{
	if( !alph[c.Alt[i].Code] )
		{
		alph[ c.Alt[i].Code ]=1;
		memcpy(&v->Alt[j++],&c.Alt[i],sizeof(RecAlt));
		}
	}

v->lnAltCnt = j;

return;
}

void leo_decode_to_ansi( RecVersions *v)
{
int i;

for(i=0;i<v->lnAltCnt;i++)
    v->Alt[i].Code = stdAsciiToAnsi(v->Alt[i].Code);

return;
}

void leo_decode_to_acsii( RecVersions *v)
{
int i;

for(i=0;i<v->lnAltCnt;i++)
    v->Alt[i].Code = stdAnsiToAscii(v->Alt[i].Code);

return;
}


void LeoAddOneProb(int Probs[],int Code,int Prob)
{
int p;
p = Probs[Code];
Probs[Code] = p+Prob-p*Prob/255;
}

void LeoAddPVers(int Probs[],RecVersions *v)
{
int i;
RecVersions ver;
memcpy(&ver,v,sizeof(ver));
for(i=0;i<ver.lnAltCnt;i++)
	LeoAddOneProb(Probs,ver.Alt[i].Code,ver.Alt[i].Prob);
return;
}


void leoProbsToVer_expert(int Probs[],RecVersions *v,RecVersions *mod)
{
int i,ii;
for(ii=i=0;i<mod->lnAltCnt;i++)
	if( Probs[ mod->Alt[i].Code ] )
		{
		v->Alt[ii].Code    = mod->Alt[i].Code;
        v->Alt[ii].CodeExt = 0;
		v->Alt[ii].Method  = REC_METHOD_FINAL;
		v->Alt[ii].Prob    = Probs[ mod->Alt[i].Code ];
		ii++;
		}
v->lnAltCnt = ii;
v->lnAltMax = REC_MAX_VERS;
return;
}











int leo_expert_recog(uchar Code,uint16_t *v3x5,
    RecRaster *r , uchar prob_3x5, uchar prob_iva)
{

RecVersions loc;
loc.lnAltMax = REC_MAX_VERS;
loc.Alt[0].Code=Code;
loc.lnAltCnt=1;

if( !prob_3x5 )
    {
    R35RecogCharIm3x5_expert(v3x5, &loc);
    prob_3x5 = loc.Alt[0].Prob;
    }
return prob_3x5;

}

int leo_expert_recog_prn(uchar Code, RecRaster *raster,uint16_t *v3x5, uchar prob_3x5,
        Bool32 enable5x3)
{
RecVersions loc;
uchar       wide_letters[] = {  134,140,148,152,153,155,158,
                                166,172,228,232,233,235,238
                             };// ж   м   ф   ш   щ   ы   ю
uint16_t      v5x3[16];
loc.lnAltMax = REC_MAX_VERS;
loc.Alt[0].Code=Code;
loc.lnAltCnt=1;

if( enable5x3 && memchr(wide_letters,Code,sizeof(wide_letters)) )
    {
    R35Pack(  raster, v5x3, 5,3);
    R35RecogPrintCharIm3x5_expert(v5x3, &loc, TRUE); // 5x3
    prob_3x5 = loc.Alt[0].Prob;
    }
else if( !prob_3x5 )
    {
    R35RecogPrintCharIm3x5_expert(v3x5, &loc, FALSE); // 5x3
    prob_3x5 = loc.Alt[0].Prob;
    }

loc.Alt[0].Prob = prob_3x5;

if( loc.Alt[0].Prob<1 )
    loc.Alt[0].Prob=1;

return loc.Alt[0].Prob;
}

void leo_set_max_vers(RecVersions *v,int p)
{
int i, n, pold;
if( p<1 )
    p=1;
n = v->lnAltCnt;
pold = v->Alt[0].Prob;
v->Alt[0].Prob = p;
if( n>1 )
for(i=1;i<n;i++)
    {
    v->Alt[i].Prob = (v->Alt[i].Prob*p)/pold;
    if( v->Alt[i].Prob<1 )
        v->Alt[i].Prob=1;
    }
return;
}

void leo_expert_prob( RecVersions *v,uint16_t *v3x5,
    RecRaster *r , uchar prob_3x5[], uchar prob_iva[], int32_t prn,Bool32 bonus, Bool32 enable5x3)
{
int p, pold;

if( v->lnAltCnt<1 )
    return;

switch( prn )
   {

   case  1:
      pold =  v->Alt[0].Prob;
      p    = leo_expert_recog_prn(v->Alt[0].Code, r, v3x5,
                   prob_3x5[v->Alt[0].Code], enable5x3   );
      if( bonus && pold>p )
        p = (p+pold)/2;
      break;
   case  0:
      p    = leo_expert_recog(v->Alt[0].Code,v3x5, r,
                 prob_3x5[v->Alt[0].Code],
                 prob_iva[v->Alt[0].Code]);
      if( leo_alpha_type!=ALPH_ROM )
            {
            if( leo_alpha_type==ALPH_DIG )
                p    = (p*246)/255;
            else
                p    = (p*200)/255;
            }
      break;
   default:
       p = prn;
       break;
   }

leo_set_max_vers(v,p);
return;
}

void add_to_prob_array(uchar prob[],RecVersions *v)
{
int i,n;
n= v->lnAltCnt;

if( n<1 )
    return;

for(i=0;i<n;i++)
    prob[ v->Alt[i].Code ] = v->Alt[i].Prob;
return;
}

int leo_comp_codes(uchar c1, uchar c2)
{
return stdLeoCompareChar(c1, c2);
}

uchar * leo_strchr_codes(uchar *c1, uchar c2)
{
uchar   *c;
for(c=c1;*c;c++)
    if( leo_comp_codes( *c, c2) )
        return c;
return NULL;
}

uchar * leo_strchr_codes_ansi(uchar *c1, uchar c2)
{
uchar   *c;
for(c=c1;*c;c++)
    if( leo_comp_codes( stdAnsiToAscii(*c), c2) )
        return c;
return NULL;
}






#define REC_PER_LIMIT 200







