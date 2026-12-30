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


#include "lst3_win.h"
#include <vector>

#include "ful_txt.h"
#include "globus.h"
#include "wind32.h"
#include "aldebug.h"
#include "decl.h"
#include "frmtstate.h"
	////////////// functions, which are moved from other modules //////////////

/* These were in ful_txt.h. That caused missing symbols
 * so I moved them here. JussiP.
 */

thread_local FulText ful;
/* End of things brought from ful_txt.h. */

/* Rectangles are written in frmtfile.cpp and they contain 16-bit integers.
 * They are processed as 32-bit integers here, so we need to convert.
 */

static void readSRECT(SRECT *r, FILE *f) {
    Rect16 r16;
    fread(&r16, sizeof(Rect16), 1, f);
    r->left = r16.left;
    r->top = r16.top;
    r->right = r16.right;
    r->bottom = r16.bottom;
}


thread_local static uint16_t NumZ,NumW,NumS;

// The median height of all character boxes, into frmt_st.SizeYGlob.
// (The original also gathered per-column and per-line statistics and revised
// the b1 and b2 base lines from them, but it classified letters through a
// FeatLet table that was never filled in, so none of that had any effect.)
int CalcStatTiger(void)
{
  std::vector<int> heights;
  for(int nc=0; nc <= ful.NumCol; ++nc)
    for(int ns=0; ns <= ful.NumStr[nc]; ++ns)
      for(int nw=0; nw < ful.TitleStr[nc][ns].S_Gen.S_NumWord; ++nw)
        for(int nz=0; nz < ful.TitleWord[nc][ns][nw].W_Gen.W_NumSym; ++nz)
        {
          SRECT *r=&ful.Zn[nc][ns][nw][nz].Title.Z_Rect;
          heights.push_back(r->bottom-r->top);
        }
  if(heights.empty())
    return -1;
  int ave, sig=0, mod;
  frmt_st.SizeYGlob=INDEF;	// nonzero: Statist computes the median into it
  Statist(heights.data(),(int)heights.size(),&ave,&sig,&frmt_st.SizeYGlob,&mod,0);
  return 0;
}

//Формат файла:
//int16_t ScanResolution
//int16_t NumCol,NumZ,NumW,NumS - числа колонок, знакомест, слов и строк in all page
//int16_t MonoSpaceAllPage - distance between left margin letters-neighdoors from one word
//int16_t HeiStrAllPage - distance between top margin
//Fragm[0], ..., Fragm[NumCol-1] фрагменты
//  Fragm[nf]: один фрагмент
//    Rect16 RectFragm
//    int16_t  NumStr число строк
//    Str[0], ..., Str[NumStr-1] строки
//      Str[nf][ns]:
//        Rect16 S_Rect // 4 base lines
//        int16_t  NumWordStr; число слов текущей строки
//        Word[0], ..., Word[NumWordStr-1] слова
//          Word[nf][ns][nw]: одно слово
//            int16_t NumSym число знакомест слова (пробелов нет)
//            Sym[0], ..., Sym[NumSym-1] знакоместа
//              Sym[nf][ns][nw][nz]:
//                Rect16 Z_Rect     рамка знакоместа
//                int16_t  NumAlt     число альтернатив
//                Alt[0], ..., Alt[NumAlt-1] альтернативы
//                  Alt[nf][ns][nw][nz][na] одна альтернатива
//                    uchar Code код
//                    uchar Prob  вероятность
//                    uchar Spell check end string for -
//                    uchar Base  base number чтобы задавать шрифты для таблицы шрифтов RTF (семейство + имя)

// -------  paragraphs mark --------
//if(BEG_PARAG1(Zn[nc][ns][0][0].Title.Z_Id) == 1 ||
//  (Zn[nc][ns][0][0].Title.Z_Num_Alt==1 &&
//   Zn[nc][ns][0][0].Alt[0].a_Code=='#') )
//     ++k_parag[nc];


short __cdecl  OpenFullOutTiger(FILE *in)
{
	int nc,ns,nw,nz,k_word,k_z,i;

	rewind(in);

 fread(&frmt_st.ScanResolution,sizeof(uint16_t),1,in);
 fread(&ful.NumCol,sizeof(uint16_t),1,in);
 fread(&NumZ,sizeof(uint16_t),1,in);
 fread(&NumW,sizeof(uint16_t),1,in);
 fread(&NumS,sizeof(uint16_t),1,in);


 fseek(in,4,SEEK_CUR);	// MonoSpaceAllPage, HeiStrAllPage: not used

 frmt_st.Twips = ((float)K_TwipsInInch)/frmt_st.ScanResolution;
// Twips = (float)((int)(Twips+0.5));
	if(!ful.NumCol)
		return FALSE;
	ful.NumStr.assign(ful.NumCol,0);
	ful.UserNumber.assign(ful.NumCol,0);
	ful.FragFlag.assign(ful.NumCol,0);
	frmt_st.RectFragm.assign(ful.NumCol,Rect16{});
 // *********** РАССЧИТАТЬ slope,SizeXGlob,SizeYGlob + OneColStat *********

	{
		int fl;                //---Calculate Common Size Section Zn---
  long lenZn,lenWord,lenStr,NumT=ful.NumCol;
  if(NumT+NumS+NumW)
		{
			lenZn=(NumT+NumS+NumW)*sizeof(PTR)+NumZ*sizeof(ZN);
			lenWord=(NumT+NumS)*sizeof(PTR)+NumW*sizeof(TITLE_WORD);
			lenStr=NumT*sizeof(PTR)+NumS*sizeof(TITLE_STR);
			if((fl=InitSubAlloc(2*(lenZn+lenWord+lenStr)+10000,&ful.SubZn)))
			{
				return FALSE;
			}
		}
	}

  if(ful.NumCol)
		{
			ful.Zn=(ZN****)Submalloc(ful.NumCol*sizeof(ZN***),&ful.SubZn);
			ful.TitleStr=(TITLE_STR**)Submalloc(ful.NumCol*sizeof(TITLE_STR*),&ful.SubZn);
			ful.TitleWord=(TITLE_WORD***)Submalloc(ful.NumCol*sizeof(TITLE_WORD**),&ful.SubZn);
			if(ful.Zn==NULL||ful.TitleStr==NULL||ful.TitleWord==NULL)
			{
				return FALSE;
			}
		}

 for(nc=0; nc < ful.NumCol; ++nc)
	{
  fread(&frmt_st.RectFragm[nc],1,sizeof(Rect16),in);
	 // *********** РАСЧЕТ КОЛОННОЙ СТАТИСТИКИ *************
  fread(&ful.NumStr[nc],sizeof(int16_t),1,in);
  fread(&ful.UserNumber[nc],sizeof(uint32_t),1,in);
  fread(&ful.FragFlag[nc],sizeof(uint32_t),1,in);

  ful.Zn[nc]=(ZN***)Submalloc((ful.NumStr[nc])*sizeof(ZN**),&ful.SubZn);
  ful.TitleStr[nc]=(TITLE_STR*)Submalloc((ful.NumStr[nc])*sizeof(TITLE_STR),&ful.SubZn);
  ful.TitleWord[nc]=(TITLE_WORD**)Submalloc((ful.NumStr[nc])*sizeof(TITLE_WORD*),&ful.SubZn);
  if(ful.Zn[nc]==NULL||ful.TitleStr[nc]==NULL||ful.TitleWord[nc]==NULL)
   return FALSE;
  --ful.NumStr[nc];

		for(ns=0; ns <= ful.NumStr[nc]; ++ns)
		{
			TITLE_STR *t = &ful.TitleStr[nc][ns];
			int16_t        tmp;

			t->Z_Code = 2;
			t->S_Attr = 0;

			//fread_m(&t->S_Rect,sizeof(SRECT),1,in);             // 4 base lines,?
			readSRECT(&t->S_Rect, in);
			//exchange : top,bottom - standard, left,right - extern
			tmp              = t->S_Rect.right;
			t->S_Rect.right  = t->S_Rect.bottom;
			t->S_Rect.bottom = tmp;
			//Реальные коор. строки!
			//fread_m(&t->S_Real_Rect,sizeof(SRECT),1,in);
			readSRECT(&t->S_Real_Rect, in);
			fread(&tmp,2,1,in);
			t->S_Gen.S_NumWord = tmp;               // NumWrd

			fread(&t->S_Flags,sizeof(t->S_Flags),1,in); //NEGA_STR

			t->S_Gen.HeadLine = 0; // zero HeadLine
			k_word            = ful.TitleStr[nc][ns].S_Gen.S_NumWord-1;
			ful.Zn[nc][ns]        = (ZN**)        Submalloc((k_word+1)*sizeof(ZN*),&ful.SubZn);
			ful.TitleWord[nc][ns] = (TITLE_WORD*) Submalloc((k_word+1)*sizeof(TITLE_WORD),&ful.SubZn);
			if(ful.Zn[nc][ns] == NULL || ful.TitleWord[nc][ns] == NULL)
				return FALSE;

 			for(nw=0; nw <= k_word; ++nw)
			{
				TITLE_WORD *tw=&ful.TitleWord[nc][ns][nw];

				tw->Z_Code=1;
				fread(&tmp, sizeof(int16_t), 1, in);
				tw->W_Gen.W_NumSym=tmp;// NumZn
				k_z=tw->W_Gen.W_NumSym-1;

				fread(&tmp, sizeof(int16_t), 1, in);
				tw->W_Gen.FontNumber=(uint16_t)tmp;

				fread(&tmp, sizeof(int16_t), 1, in);
				tw->W_Gen.FontSize=(uint16_t)tmp;

				if((ful.Zn[nc][ns][nw]=(ZN*)Submalloc((k_z+1)*sizeof(ZN),&ful.SubZn))==NULL)
					return FALSE;

				for(nz=0; nz <= k_z; ++nz)
				{
					ZN        *z  = &ful.Zn[nc][ns][nw][nz];
					TITLE_ZN  *tz = &z->Title;
					int16_t     num;
#pragma pack(1)
					//   struct RECT_TIGER {int top,left,bottom,right;} rect;
					struct ALT_TIGER1  {unsigned char let, prob;} alt1;
					struct ALT_TIGER2  {unsigned char language, spellnocarrying, FlagCapDrop, spell, base;} alt2;
#pragma pack()

					//fread_m(&tz->Z_Rect,sizeof(SRECT),1,in); // BOX
					readSRECT(&tz->Z_Rect, in);
					//fread_m(&tz->Z_RealRect,sizeof(SRECT),1,in); // Real BOX
					readSRECT(&tz->Z_RealRect, in);

					fread(&num, sizeof(int16_t), 1, in);  tz->Z_Num_Alt=(uchar)MIN(num,REC_MAX_VERS); //NumAlt
//					if(num > 1)
//						num = 1;

					tz->Z_Code     = 0;
					tz->Z_Id.col   = nc+1;
					tz->Z_Id.str   = ns+1;
					tz->Z_Id.comp  = nz+1;
					tz->Z_Id.word  = 0;
					for ( i = 0; i < num; i++ )
					{
						fread(&alt1,sizeof(struct ALT_TIGER1),1,in);
						if(i < REC_MAX_VERS)
						{
							ALT_ZN *Alt =&z->Alt[i];
							Alt->a_Code =alt1.let;
							Alt->a_Prob =alt1.prob;
							Alt->a_Dist=(float)(alt1.prob/256.);
						}
					}
					fread(&alt2,sizeof(struct ALT_TIGER2),1,in);
					for ( i=0; i<tz->Z_Num_Alt;i++)
					{
						ALT_ZN *Alt =&z->Alt[i];
						Alt->a_Base =alt2.base;
						Alt->a_language =alt2.language;
						Alt->a_SpellNoCarrying=alt2.spellnocarrying;
						Alt->a_FlagCupDrop=alt2.FlagCapDrop;
						Alt->a_Spell=alt2.spell;
					}
				}
			}
		}
	}
	--ful.NumCol;
 return TRUE;
}


//Free the character, word and line sections (one sub-allocation pool)
int FreeStructFull(void)
{
	DeleteSubAlloc(&ful.SubZn);
	return 0;
}
