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


/****************************************************************************
 *                                                                          *
 *              S T R I N G S   E X T R A C T I O N                         *
 *                                                                          *
 *              Written in 1991 by Yuri Panchul                             *
 *                                                                          *
 *              SEBREAK.C - horizontal breaking of glued components         *
 *                                                                          *
 ***************************************************************************/

# include <stdlib.h>

# include	"extract.h"
# include	"func.h"
# include	"struct.h"
#include    "ccom.h"
#include	"evn.h"
#include	"newfunc.h"
#include	"new_c.h" // exthCCOM
#include "roots.h"
#include "cf_strings.h"
# define EXTENDED_RASTER_MAX_WIDTH  RASTER_MAX_WIDTH
# define EXTENDED_RASTER_MAX_HEIGHT (RASTER_MAX_HEIGHT * 2)

// EVN_CLocomp is c_locomp with left clamped to >= 0 (evn32/src/evn.cpp)
#define c_locomp(a, b, c, d, e)        EVN_CLocomp((a), (b), (c), (d), (e))

thread_local static uchar *pRaster;
thread_local static int   nRasterWidth;
thread_local static int   nRasterHeight;
thread_local static int   nRasterByteWidth;

thread_local static int   aRasterHystogram [EXTENDED_RASTER_MAX_HEIGHT];
thread_local static int   yRasterUpBreakLimit;
thread_local static int   yRasterDownBreakLimit;
thread_local static int   yRasterBreakLine;

thread_local static int   nOldRoots;
thread_local static ROOT  *pOldAfterRoots;

extern  CCOM_comp *get_CCOM_comp(PROOT r);
extern  puchar make_raster_CCOM(CCOM_comp *cmp);
extern  puchar make_extended_raster_CCOM(CCOM_comp *cmp);

void RotatePageToReal (void);// Piter

thread_local static int nQuantityOfOnes [256] =
{
    0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    1, 2, 2, 3, 2, 3, 3, 4, 2, 3, 3, 4, 3, 4, 4, 5,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    2, 3, 3, 4, 3, 4, 4, 5, 3, 4, 4, 5, 4, 5, 5, 6,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    3, 4, 4, 5, 4, 5, 5, 6, 4, 5, 5, 6, 5, 6, 6, 7,
    4, 5, 5, 6, 5, 6, 6, 7, 5, 6, 6, 7, 6, 7, 7, 8
};

void FormOneRootString (int iRoot)
{
    StringNewDescriptor ();
    StringAddLetter1 (iRoot);
    roots_st.pRoots [iRoot].bType |= ROOT_USED;

    StringCalculateParameters (&strings_st.String);
    strings_st.String.uFlags  |= SF_SPECIAL;


    StringAddToList ();
}

Bool IsInterStringsComponent (ROOT *pRoot)
{
    int yTop    = pRoot -> yRow;
    int yBottom = pRoot -> yRow + pRoot -> nHeight - 1;
    STRING *pString;
    int nHighestOwnStringTall = 0; /* To avoid warning under Mac */
    int nCrossings = 0;

    for (pString = strings_st.pStringsList; pString != NULL; pString = pString -> pNext)
    {
        ROOT *pFirstRoot = & roots_st.pRoots [pString -> pLettersList [0]];

        if (! (yBottom < pString -> yTop || yTop > pString -> yBottom) &&
               (pRoot == pFirstRoot ||
                pRoot -> xColumn + pRoot -> nWidth - 1 <=
                      pFirstRoot -> xColumn + pFirstRoot -> nWidth - 1))
        {
            nCrossings++;

            if (nCrossings == 1 ||
                pString -> yMiddleBottom - pString -> yMiddleTop + 1
                    > nHighestOwnStringTall)
            {
                nHighestOwnStringTall =
                    pString -> yMiddleBottom - pString -> yMiddleTop + 1;
            }
        }
    }

    if (nCrossings == 1 &&
        pRoot -> nHeight > nHighestOwnStringTall * 5 / 2)
    {
        return (TRUE);
    }

    if (nCrossings > 1 &&
        (pRoot -> bType & ROOT_RECOGNIZED) != 0 &&
        pRoot -> nHeight > nHighestOwnStringTall * 2)
    {
        return (TRUE);
    }

    return (FALSE);
}

Bool IsGluedComponent (STRING *pString, ROOT *pRoot)
{
    STRING *pUp, *pDown;
    int yUpLine;
    int yDownLine;

    for (pUp = pString -> pUp;
             pUp != NULL && (pUp -> uFlags & SF_SPECIAL);
                 pUp = pUp -> pUp)
    {
    }

    for (pDown = pString -> pDown;
             pDown != NULL && (pDown -> uFlags & SF_SPECIAL);
                 pDown = pDown -> pDown)
    {
    }

    if (pUp != NULL)
    {
        yUpLine = (pUp -> yMiddleTop + pUp -> yMiddleBottom) / 2;
    }

    if (pDown != NULL)
    {
        yDownLine = (pDown -> yMiddleTop + pDown -> yMiddleBottom) / 2;
    }

    if (pUp != NULL &&
        pRoot -> yRow <= yUpLine
            &&
        ! (pUp -> xRight < pRoot -> xColumn - 2 * pRoot -> nWidth  /* SWEE1 */
           || pRoot -> xColumn + 3 * pRoot -> nWidth < pUp -> xLeft))
    {
        yRasterUpBreakLimit   = pUp     -> yMiddleBottom - pRoot -> yRow;
        yRasterDownBreakLimit = pString -> yMiddleTop    - pRoot -> yRow;
    }
    else if (pDown != NULL &&
             pRoot -> yRow + pRoot -> nHeight - 1 >= yDownLine
                 &&                                         /* SWEE1 */
             ! (pDown -> xRight < pRoot -> xColumn - 2 * pRoot -> nWidth
                || pRoot -> xColumn + 3 * pRoot -> nWidth < pDown -> xLeft))
    {
        yRasterUpBreakLimit   = pString -> yMiddleBottom - pRoot -> yRow;
        yRasterDownBreakLimit = pDown   -> yMiddleTop    - pRoot -> yRow;
    }
    else
    {
        return (FALSE);
    }

    return (TRUE);
}

void RasterHystogramBuild (void)
{
    int y, o, i;

    memset (aRasterHystogram, 0, sizeof (aRasterHystogram));

    for (y = 0, o = 0; y < nRasterHeight; y++, o += nRasterByteWidth)
    {
        for (i = 0; i < nRasterByteWidth; i++)
            aRasterHystogram [y] += nQuantityOfOnes [pRaster [o + i]];
    }
}

Bool GluedLettersProcess (ROOT *pRoot)
{
    int oBreakLine, oAfterBreakLine;
    MN  *mn;
    CCOM_comp *pComp;
    ROOT *pPreviousAfterRoots = roots_st.pAfterRoots;
	ROOT *pTmpRoot;
    int16_t  yRealRow, xRealColumn;
	int nMN = 0;

    if (pRoot -> nWidth  > EXTENDED_RASTER_MAX_WIDTH ||
        pRoot -> nHeight > EXTENDED_RASTER_MAX_HEIGHT)
    {
        return (FALSE);
    }

    REAL_XY (pRoot -> xColumn, pRoot -> yRow);

    yRealRow    = pRoot -> yRow;
    xRealColumn = pRoot -> xColumn;

    nRasterWidth     = pRoot -> nWidth;
    nRasterHeight    = pRoot -> nHeight;
    nRasterByteWidth = (nRasterWidth + 7) / 8;

    pComp = get_CCOM_comp (pRoot);

    if (pComp -> scale == 0)
    {
               pRaster = make_raster_CCOM( pComp);

    }
    else
    {
        pRaster = make_extended_raster_CCOM( pComp );
    }

    IDEAL_XY (pRoot -> xColumn, pRoot -> yRow);

    RasterHystogramBuild ();

    yRasterBreakLine = (yRasterUpBreakLimit + yRasterDownBreakLimit) / 2;

    // the line cut has to be a row of the raster: when the limits are not
    // found it could be above it, and the memset below wrote before the
    // buffer (over progress_fn)
    if (yRasterBreakLine < 0 || yRasterBreakLine >= nRasterHeight ||
        yRasterBreakLine > RASTER_MAX_HEIGHT ||
        nRasterHeight - yRasterBreakLine > RASTER_MAX_HEIGHT)
    {
        return (FALSE);
    }


    oBreakLine      = yRasterBreakLine * nRasterByteWidth;
    oAfterBreakLine = (yRasterBreakLine + 1) * nRasterByteWidth;

    memset (pRaster + oBreakLine, 0, oAfterBreakLine - oBreakLine);
    mn = c_locomp (pRaster, nRasterByteWidth, nRasterHeight,
                   yRealRow     /* pRoot -> yRow    */,
                   xRealColumn  /* pRoot -> xColumn */);

    if (mn == NULL)
    {
        return (FALSE);
    }

	for (pTmpRoot = blk_st.pCurrentBlock -> pRoots;
	(pTmpRoot -> u1.pNext != NULL)&&(pTmpRoot != NULL);
	pTmpRoot = pTmpRoot -> u1.pNext)
	{
	}


    for (; mn != NULL; mn = mn -> mnnext)
    {
        if( save_MN (mn) )
            {
		    CalculatePageParameters ();// Piter
		    RootStripsCalculate ();// Piter

			nMN++;
			IDEAL_XY ((roots_st.pAfterRoots - 1)->xColumn, (roots_st.pAfterRoots - 1)->yRow);
            (roots_st.pAfterRoots - 1)-> nBlock = blk_st.nCurrentBlock;

           }
    }

	CCOM_Delete(exthCCOM, (CCOM_comp*)(pRoot->pComp));

	if (blk_st.pCurrentBlock -> pRoots == pRoot)
	{
		blk_st.pCurrentBlock -> pRoots = pRoot-> u1.pNext;
	}

	for (pTmpRoot = blk_st.pCurrentBlock -> pRoots;
	     (pTmpRoot -> u1.pNext != NULL)&&(pTmpRoot != NULL);
		 pTmpRoot = pTmpRoot -> u1.pNext)
	{
			 if(pTmpRoot->u1.pNext == pTmpRoot)
			 {
				 pTmpRoot->u1.pNext = pTmpRoot->u1.pNext->u1.pNext;
			 }
	}


	pPreviousAfterRoots = roots_st.pAfterRoots - nMN;// Piter

    {
        ROOT *p;

        for (p = pPreviousAfterRoots; p < roots_st.pAfterRoots; p++)
        {
            IDEAL_XY (p -> xColumn, p -> yRow);
            p -> bType |= ROOT_HORZ_BREAKED;
        }
    }


    return (TRUE);
}


void StringsProcessSpecials (void)
{
    STRING *pString;
    ROOT        *pRoot;
    int         i, j;
    int         nDeleted;
    Bool        bSpecialsFounded = FALSE;

    nOldRoots      = roots_st.nRoots;
    pOldAfterRoots = roots_st.pAfterRoots;

    for (pString = strings_st.pStringsUpList; pString != NULL; pString = pString -> pDown)
    {
		if (blk_st.pCurrentBlock->nUserNum == IS_IN_TABLE)
		{
			continue;
		}

        if (pString -> nSpecialsLetters == 0 ||
            (pString -> uFlags & SF_SPECIAL))
        {
            continue;
        }

        bSpecialsFounded = TRUE;

        i = 0;
        j = 0;
        nDeleted = 0;

        pRoot = &roots_st.pRoots [pString -> pLettersList [i]];

        if (  (pRoot -> bType & ROOT_SPECIAL_LETTER) &&
            ! (pRoot -> bType & ROOT_SPECIAL_DUST)   &&
            IsInterStringsComponent (pRoot))
        {
            pRoot -> bType &= ~ROOT_SPECIAL_LETTER;
            FormOneRootString (pString -> pLettersList [i]);
            i++;
            nDeleted++;
        }

        for (; i < pString -> nLetters; i++)
        {
            pRoot = &roots_st.pRoots [pString -> pLettersList [i]];

            if (pRoot -> bType & ROOT_SPECIAL_DUST)
            {
                nDeleted++;
                pRoot -> bType &= ~(ROOT_SPECIAL_DUST | ROOT_USED);
                continue;
            }

            if ((pRoot -> bType & ROOT_SPECIAL_LETTER) &&
                IsGluedComponent (pString, pRoot))
            {
                GluedLettersProcess (pRoot);
                nDeleted++;
                continue;
            }

            pRoot -> bType &= ~ROOT_SPECIAL_LETTER;
            pString -> pLettersList [j++] = pString -> pLettersList [i];
        }

        pString -> nLetters    -= nDeleted;

        if (nDeleted != 0)
            pString -> uFlags |= SF_NEED_UPDATE;
    }

    if (bSpecialsFounded)
    {
        StringsListUpdate ();
    }
}
