/*
Copyright (c) 1993-2008, Cognitive Technologies
All rights reserved.

пЮГПЕЬЮЕРЯЪ ОНБРНПМНЕ ПЮЯОПНЯРПЮМЕМХЕ Х ХЯОНКЭГНБЮМХЕ ЙЮЙ Б БХДЕ ХЯУНДМНЦН ЙНДЮ,
РЮЙ Х Б ДБНХВМНИ ТНПЛЕ, Я ХГЛЕМЕМХЪЛХ ХКХ АЕГ, ОПХ ЯНАКЧДЕМХХ ЯКЕДСЧЫХУ СЯКНБХИ:

      * оПХ ОНБРНПМНЛ ПЮЯОПНЯРПЮМЕМХХ ХЯУНДМНЦН ЙНДЮ ДНКФМШ НЯРЮБЮРЭЯЪ СЙЮГЮММНЕ
        БШЬЕ СБЕДНЛКЕМХЕ НА ЮБРНПЯЙНЛ ОПЮБЕ, ЩРНР ЯОХЯНЙ СЯКНБХИ Х ОНЯКЕДСЧЫХИ
        НРЙЮГ НР ЦЮПЮМРХИ.
      * оПХ ОНБРНПМНЛ ПЮЯОПНЯРПЮМЕМХХ ДБНХВМНЦН ЙНДЮ Б ДНЙСЛЕМРЮЖХХ Х/ХКХ Б
        ДПСЦХУ ЛЮРЕПХЮКЮУ, ОНЯРЮБКЪЕЛШУ ОПХ ПЮЯОПНЯРПЮМЕМХХ, ДНКФМШ ЯНУПЮМЪРЭЯЪ
        СЙЮГЮММЮЪ БШЬЕ ХМТНПЛЮЖХЪ НА ЮБРНПЯЙНЛ ОПЮБЕ, ЩРНР ЯОХЯНЙ СЯКНБХИ Х
        ОНЯКЕДСЧЫХИ НРЙЮГ НР ЦЮПЮМРХИ.
      * мХ МЮГБЮМХЕ Cognitive Technologies, МХ ХЛЕМЮ ЕЕ ЯНРПСДМХЙНБ МЕ ЛНЦСР
        АШРЭ ХЯОНКЭГНБЮМШ Б ЙЮВЕЯРБЕ ЯПЕДЯРБЮ ОНДДЕПФЙХ Х/ХКХ ОПНДБХФЕМХЪ
        ОПНДСЙРНБ, НЯМНБЮММШУ МЮ ЩРНЛ он, АЕГ ОПЕДБЮПХРЕКЭМНЦН ОХЯЭЛЕММНЦН
        ПЮГПЕЬЕМХЪ.

щрю опнцпюллю опеднярюбкемю бкюдекэжюлх юбрнпяйху опюб х/хкх дпсцхлх кхжюлх "йюй
нмю еярэ" аег йюйнцн-кхан бхдю цюпюмрхи, бшпюфеммшу ъбмн хкх ондпюгслебюелшу,
бйкчвюъ цюпюмрхх йнллепвеяйни жеммнярх х опхцндмнярх дкъ йнмйпермни жекх, мн ме
нцпюмхвхбюъяэ хлх. мх бкюдекеж юбрнпяйху опюб х мх ндмн дпсцне кхжн, йнрнпне
лнфер хглемърэ х/хкх онбрнпмн пюяопнярпюмърэ опнцпюллс, мх б йнел яксвюе ме
мея╗р нрберярбеммнярх, бйкчвюъ кчаше наыхе, яксвюимше, яоежхюкэмше хкх
онякеднбюбьхе сашрйх, ябъгюммше я хяонкэгнбюмхел хкх онмеяеммше бякедярбхе
мебнглнфмнярх хяонкэгнбюмхъ опнцпюллш (бйкчвюъ онрепх дюммшу, хкх дюммше,
ярюбьхе мецндмшлх, хкх сашрйх х/хкх онрепх днунднб, онмеяеммше хг-гю деиярбхи
рперэху кхж х/хкх нрйюгю опнцпюллш пюанрюрэ янблеярмн я дпсцхлх опнцпюллюлх,
мн ме нцпюмхвхбюъяэ щрхлх яксвюълх), мн ме нцпюмхвхбюъяэ хлх, дюфе еякх рюйни
бкюдекеж хкх дпсцне кхжн ашкх хгбеыемш н бнглнфмнярх рюйху сашрйнб х онрепэ.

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

/*
  шшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшш
  шш                                                              шш
  шш     Copyright (C) 1990 Cognitive Technology Corporation.     шш
  шш	 All rights reserved. This program is proprietary and     шш
  шш     a trade secret of Cognitive Technology Corporation.      шш
  шш                                                              шш
  шшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшшш
*/

/****************************************************************************
 *                                                                          *
 *              S T R I N G S   E X T R A C T I O N                         *
 *                                                                          *
 *              Written in 1991 by Yuri Panchul                             *
 *                                                                          *
 *              SESTRING.C - working with string data                       *
 *                                                                          *
 *              07/27/92 - insert checking nSpecialsLetters == nLetters     *
 *                         into StringCalculateParameters                   *
 *                                                                          *
 ***************************************************************************/

# include <stdlib.h>
# include "extract.h"
# include "func.h"
# include "my_mem.h"
# include "newfunc.h"

# include "cstr.h"

#include "minmax.h"
#include "roots.h"
#include "cf_strings.h"
#include "layout.h"



Bool32 StringsUpdatedByBukvica()
{
	STRING* p;
	int nString;

	for (nString = 0, p = strings_st.pStringsUpList; p != NULL; p = p -> pDown, nString++)
    {
		if((p->nLetters == 1)&&((&roots_st.pRoots [p -> pLettersList [0]])->nHeight >64))
		{
			int data = 0;
			CCOM_USER_BLOCK uBlock;

			uBlock.code = CCOM_UB_CAPDROPLN;
			uBlock.data = (uchar*)&data;

			if((p->pUp!=NULL)||(p->pDown!=NULL))
			{
				if(p->pUp == NULL)
				{
					*(int*)uBlock.data = nString+1;
				}
				else
				{
					if(p->pDown == NULL)
					{
						*(int*)uBlock.data = nString-1;
					}
					else
					{
						if(abs(p->pUp->yTop - p->yTop)<=abs(p->pDown->yTop - p->yTop))
						{
							*(int*)uBlock.data = nString-1;
						}
						else
						{
							*(int*)uBlock.data = nString+1;
						}
					}
				}
				p->uFlags += CSTR_STR_CapDrop;
			}

			uBlock.size = sizeof(data);
			CCOM_SetUserBlock((CCOM_comp*)(roots_st.pRoots [p -> pLettersList [0]]).pComp, &uBlock);

		}
	}

	return TRUE;
}

// The averages and the bounds of the line, by its letters which are not special
static void StringCalculateAverages (STRING *pString)
{
    int i;
    ROOT *pRoot;
    int  nSumHeight;
    int  ySumTop;
    int  nSumTopDispersion;
    int  nSumBottomDispersion;

    nSumHeight = 0;
    ySumTop    = 0;

    for (i = 0; i < pString -> nLetters; i++)
    {
        pRoot = roots_st.pRoots + pString -> pLettersList [i];

        if (pRoot -> bType & (ROOT_SPECIAL_LETTER | ROOT_SPECIAL_DUST))
            continue;

        nSumHeight     += pRoot -> nHeight;
        ySumTop        += pRoot -> yRow;
    }

    pString -> nMiddleHeight = nSumHeight
                / (pString -> nLetters - pString -> nSpecialsLetters);
    pString -> yMiddleTop    = ySumTop
                / (pString -> nLetters - pString -> nSpecialsLetters);
    pString -> yMiddleBottom = (ySumTop + nSumHeight)
                / (pString -> nLetters - pString -> nSpecialsLetters);
    pString -> yMiddleLine   =
        (pString -> yMiddleTop + pString -> yMiddleBottom) / 2;

    nSumTopDispersion    = 0;
    nSumBottomDispersion = 0;

    for (i = 0; i < pString -> nLetters; i++)
    {
        pRoot = roots_st.pRoots + pString -> pLettersList [i];

        if (pRoot -> bType & (ROOT_SPECIAL_LETTER | ROOT_SPECIAL_DUST))
            continue;

        nSumTopDispersion +=
            (pRoot -> yRow - pString -> yMiddleTop) *
            (pRoot -> yRow - pString -> yMiddleTop);

        nSumBottomDispersion +=
            (pRoot -> yRow + pRoot -> nHeight - pString -> yMiddleBottom) *
            (pRoot -> yRow + pRoot -> nHeight - pString -> yMiddleBottom);
    }

    pString -> nTopDispersion =
        (int) long_sqrt ((int32_t) (nSumTopDispersion
                      / (pString -> nLetters - pString -> nSpecialsLetters)));

    pString -> nBottomDispersion =
        (int) long_sqrt ((int32_t) (nSumBottomDispersion
                      / (pString -> nLetters - pString -> nSpecialsLetters)));

    pString -> yMin = pString -> yMiddleTop
                      - MAX (2 * pString -> nTopDispersion,
                             3 * pString -> nMiddleHeight / 4);

    pString -> yMax = pString -> yMiddleBottom
                      + MAX (2 * pString -> nBottomDispersion,
                             3 * pString -> nMiddleHeight / 4);
}

// Marks the letters which are out of the line, returns whether there are new ones
static Bool StringMarkSpecialLetters (STRING *pString)
{
    int i;
    ROOT *pRoot;
    Bool bSpecialFound;

    bSpecialFound = FALSE;

    for (i = 0; i < pString -> nLetters; i++)
    {
        pRoot = roots_st.pRoots + pString -> pLettersList [i];

        if (pRoot -> bType & (ROOT_SPECIAL_LETTER | ROOT_SPECIAL_DUST))
            continue;

        if (pRoot -> yRow                        > pString -> yMiddleLine ||
            pRoot -> yRow + pRoot -> nHeight - 1 < pString -> yMiddleLine)
        {
            pRoot -> bType |= ROOT_SPECIAL_DUST;
            bSpecialFound = TRUE;
            pString -> nSpecialsLetters++;
        }
        else if (pRoot -> yRow                        < pString -> yMin ||
                 pRoot -> yRow + pRoot -> nHeight - 1 > pString -> yMax)
        {
            pRoot -> bType |= ROOT_SPECIAL_LETTER;
            bSpecialFound = TRUE;
            pString -> nSpecialsLetters++;
        }

    }

    return bSpecialFound;
}

void StringCalculateParameters (STRING *pString)
{
    int i;
    ROOT *pRoot;

    pString -> language = blk_st.pCurrentBlock -> language; // Pit 02-??-94

    if (pString -> nLetters == 0)
    {
        pString -> nMiddleHeight     = 0;
        pString -> yMiddleTop        = 0;
        pString -> yMiddleBottom     = 0;
        pString -> nTopDispersion    = 0;
        pString -> nBottomDispersion = 0;
        pString -> yMin              = 0;
        pString -> yMax              = 0;
        return;
    }

    pString -> nSpecialsLetters = 0;

    for (;;)
    {
        StringCalculateAverages (pString);

        if (! StringMarkSpecialLetters (pString))
            return;

        if (pString -> nSpecialsLetters == pString -> nLetters)
        {
            for (i = 0; i < pString -> nLetters; i++)
            {
                pRoot = roots_st.pRoots + pString -> pLettersList [i];

                if (pRoot -> bType & ROOT_SPECIAL_LETTER)
                {
                    pRoot -> bType &= ~(ROOT_SPECIAL_LETTER | ROOT_SPECIAL_DUST);
                    pString -> nSpecialsLetters--;
                }
            }
        }

        if (pString -> nSpecialsLetters == pString -> nLetters)
            return; // Piter 22.02.00
    }
}

void StringsFill (void)
{
    ROOT *pRoot;
    int  iMax;
    int  i;
    int  y;
    Bool    CorrectHist=FALSE;

    for (;;)
    {

        iMax = 0;

        for (i = 0; i < blk_st.pCurrentBlock -> nHystColumns; i++)
        {
            if (blk_st.pCurrentBlock -> pHystogram [i]
                   > blk_st.pCurrentBlock -> pHystogram [iMax])
            {
                iMax = i;
            }
        }

        if (blk_st.pCurrentBlock -> pHystogram [iMax] == 0)
            break;

        y = blk_st.pCurrentBlock -> Rect.yTop + iMax;

        StringNewDescriptor ();

        for (CorrectHist=FALSE,pRoot = blk_st.pCurrentBlock -> pRoots;
                 pRoot != NULL;
                     pRoot = pRoot -> u1.pNext)
        {
            if (pRoot -> bType & ROOT_USED)
                continue;

 			if (IS_LAYOUT_DUST (*pRoot))
                continue;

            if (pRoot -> yRow <= y &&
                pRoot -> yRow + pRoot -> nHeight > y)
            {

                StringAddLetter1 (pRoot - roots_st.pRoots);
                pRoot -> bType |= ROOT_USED;

                BlockHystogramDiscountRoot (blk_st.pCurrentBlock, pRoot);
                CorrectHist=TRUE;
            }
        }
        if( !CorrectHist ) // Oleg & Pit : ГЮЖХЙКХБЮМХЕ UPIC31
            break;
        StringCalculateParameters (&strings_st.String);

        StringSortLetters (&strings_st.String);
        StringAddToList ();

        roots_st.nCurrentFillingRoots += strings_st.String.nLetters;
        progress_set_percent (roots_st.nCurrentFillingRoots * 100 / roots_st.nRoots);
    }
}

void StringsListEdit (void)
{
    STRING *p, *q;

    p = strings_st.pStringsList;
    while (p != NULL)
    {
        if (p -> nUserNum != IS_IN_TABLE  &&
            p -> nRecognized  == 0        &&
            p -> yBottom - p -> yTop + 1 < blk_st.pCurrentBlock -> nAverageHeight)
        {
            if (p == strings_st.pStringsList)
            {
                StringRemove (p);
                p = strings_st.pStringsList;
                continue;
            }

            if (p == strings_st.pStringsListEnd)
            {
                StringRemove (p);
                break;
            }

            p = p -> pPrev;
            StringRemove (p -> pNext);
        }

        // the wider the line gets the more it can include: from its next one again
        q = p -> pNext;
        while (q != NULL)
        {
            if (StringIncludes (p, q))
            {
                if (q -> xLeft < p -> xLeft)
                    p -> xLeft = q -> xLeft;

                if (q -> xRight > p -> xRight)	// (compared q with itself)
                    p -> xRight = q -> xRight;
                StringRemove (q);
                q = p -> pNext;
            }
            else
                q = q -> pNext;
        }

        p = p -> pNext;
    }
}
thread_local 
static int nStripHeight;
thread_local static int nDustUpper, nDustLower;
thread_local static int nDustLeft, nDustRight;
thread_local static int nDustGap;

static Bool PassForDust (STRING *pString, ROOT *pRootsBegin, ROOT *pRootsAfter)
{
    Bool bStripWasExpanded = FALSE;
    ROOT *pRoot;

    for (pRoot = pRootsBegin; pRoot < pRootsAfter; pRoot++)
    {
        if (pRoot -> nBlock != blk_st.nCurrentBlock &&
            pRoot -> nBlock != 0)
        {
            continue;
        }

        if ((pRoot -> bType & ROOT_USED)                      ||
            (pRoot -> bType & ROOT_SPECIAL_LETTER)            ||
            pRoot -> yRow                        > nDustLower ||
            pRoot -> yRow + pRoot -> nHeight - 1 < nDustUpper)
        {
            continue;
        }

        if (pRoot -> xColumn < nDustLeft)
        {
            if (nDustLeft - (pRoot -> xColumn + pRoot -> nWidth)
                    >= nDustGap)
            {
                continue;
            }

            nDustLeft         = pRoot -> xColumn;
            bStripWasExpanded = TRUE;
        }

        if (pRoot -> xColumn + pRoot -> nWidth - 1 > nDustRight)
        {
            if (pRoot -> xColumn - nDustRight >= nDustGap)
            {
                continue;
            }

            nDustRight        = pRoot -> xColumn + pRoot -> nWidth - 1;
            bStripWasExpanded = TRUE;
        }

        pRoot -> bType |= ROOT_USED;
        StringAddDust2 (pString, pRoot - roots_st.pRoots);
    }

    return (bStripWasExpanded);
}

void StringDustAccount (STRING *pString)
{
    int i;
    ROOT *pLocalRootsBegin, *pLocalRootsAfter;
    Bool bExpanded1, bExpanded2;

    nStripHeight = pString -> yBottom - pString -> yTop + 1;
    nDustUpper   = pString -> yTop - nStripHeight / 2;
    nDustLower   = pString -> yBottom + nStripHeight / 2;
    nDustLeft    = pString -> xLeft;
    nDustRight   = pString -> xRight;
    nDustGap     = nDustLower - nDustUpper + 1;

    RootStripsGetLoopParameters
    (
        nDustUpper,
        nDustLower,
        &pLocalRootsBegin,
        &pLocalRootsAfter
    );

    if (pLocalRootsBegin == NULL)
        return;

    do
    {
        bExpanded1 = PassForDust (pString, pLocalRootsBegin, pLocalRootsAfter);
        bExpanded2 = PassForDust (pString, roots_st.pAfterOriginalRoots, roots_st.pAfterRoots);
    }
    while (bExpanded1 || bExpanded2);

    for (i = 0; i < pString -> nDust; i++)
        roots_st.pRoots [pString -> pDustList [i]].bType &= ~ROOT_USED;

    StringSortDust (pString);
}

void StringsDustAccount (void)
{
    STRING *pString;

    for (pString = strings_st.pStringsList; pString != NULL; pString = pString -> pNext)
    {
/*  STDD19 !!!
        if (! (pString -> uFlags & SF_SPECIAL))
            StringDustAccount (pString);
*/
        StringDustAccount (pString);
    }
}

Bool StringIsTrash (STRING *pString)
{
    int nBigDust;
    int nBigDustHeight;
    int i;
    ROOT *pRoot;

    if (pString -> nDust < pString -> nLetters)
        return (FALSE);

    nBigDust       = 0;
    nBigDustHeight = pString -> nMiddleHeight / 2;

    for (i = 0; i < pString -> nDust; i++)
    {
        pRoot = & roots_st.pRoots [pString -> pDustList [i]];

        if (pRoot -> nHeight >= nBigDustHeight                          &&
            pRoot -> xColumn                       <= pString -> xRight &&
            pRoot -> xColumn + pRoot -> nWidth - 1 >= pString -> xLeft)
        {
            nBigDust++;
        }
    }
                                                       /* STDG20 */
    return (pString -> nLetters < 30 && nBigDust > pString -> nLetters ||
                                        nBigDust > 2 * pString -> nLetters);
}

void StringsRemoveTrash (void)
{
    STRING *pString;
    STRING *pNext;

    pString = strings_st.pStringsList;

    while (pString != NULL)
    {
        pNext = pString -> pNext;

        if (StringIsTrash (pString))
            StringRemove (pString);

        pString = pNext;
    }
}

void StringsForming (void)
{

    StringPrepare ();
    StringsFill ();

    if (lt_par.bOptionBusinessCardsLayout)
    {
        StringFree ();
        StringsBreakOnVertical ();
        StringPrepare ();

    }


    StringsListEdit ();


    StringsProcessSpecials ();


    StringsDustAccount ();


    StringFree ();

    if (! lt_par.bOptionBusinessCardsLayout)
    {
        StringsBreakOnVertical ();

    }

    StringsRemoveTrash ();


	StringsUpdatedByBukvica();
    StringsListOutput ();
}
