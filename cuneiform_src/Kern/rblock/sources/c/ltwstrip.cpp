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
 *                                                                          *
 *                   P A G E   L A Y O U T                                  *
 *                                                                          *
 *              S T R I N G S   E X T R A C T I O N                         *
 *                                                                          *
 *              Written in 1991 by Yuri Panchul                             *
 *                                                                          *
 *              LTWSTRIP.C - white strips breaking                          *
 *                                                                          *
 ***************************************************************************/

# include <stdio.h>
# include <string.h>
# include "lterrors.h"
# include "layout.h"
# include "func.h"
# include "my_mem.h"
#include "minmax.h"

#include <vector>
#include "lt_shared.h"
#include "roots.h"

// Resize an owning vector and return its data, like realloc.
template <class T> static inline T *vb_resize (std::vector<T> &v, size_t n)
{
    v.resize (n);
    return v.data ();
}



thread_local static int  * pWSB_Hyst1       = NULL;
thread_local static std::vector<int> pWSB_Hyst1_storage;
thread_local static int  * pWSB_Hyst2       = NULL;
thread_local static std::vector<int> pWSB_Hyst2_storage;
thread_local static int    nWSB_HystColumns = 0;
thread_local static int    xWSB_HystOffset  = 0;

thread_local static WSB_POINT * pWSB_Points = NULL;
thread_local static std::vector<WSB_POINT> pWSB_Points_storage;
thread_local static int         nWSB_Points = 0;

void WSB_BuildHystograms (void)
{
    int   xMin, xMax;
    ROOT *pRoot;
    int   iBegin, iEnd;
    int   iColumn;
    int   nSum1, nSum2;

    WSB_FreeData ();

    if (roots_st.nRoots == 0)
        return;

    xMin = roots_st.pRoots [0].xColumn;
    xMax = roots_st.pRoots [0].xColumn + roots_st.pRoots [0].nWidth - 1;

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        if (IS_LAYOUT_DUST (*pRoot))
            continue;

        if (xMin > pRoot -> xColumn)
            xMin = pRoot -> xColumn;

        if (xMax < pRoot -> xColumn + pRoot -> nWidth - 1)
            xMax = pRoot -> xColumn + pRoot -> nWidth - 1;
    }

    nWSB_HystColumns = xMax - xMin + 1;
    xWSB_HystOffset  = xMin;

    pWSB_Hyst1 = vb_resize (pWSB_Hyst1_storage, nWSB_HystColumns + 1);

    pWSB_Hyst2 = vb_resize (pWSB_Hyst2_storage, nWSB_HystColumns + 1);

    memset (pWSB_Hyst1, 0, (nWSB_HystColumns + 1) * sizeof (int));
    memset (pWSB_Hyst2, 0, (nWSB_HystColumns + 1) * sizeof (int));

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        if (IS_LAYOUT_DUST (*pRoot))
            continue;

        iBegin = pRoot -> xColumn - xWSB_HystOffset;
        iEnd   = pRoot -> xColumn + pRoot -> nWidth - 1 - xWSB_HystOffset;

        pWSB_Hyst1 [iBegin]   ++;
        pWSB_Hyst1 [iEnd + 1] --;
        pWSB_Hyst2 [iBegin]   += pRoot -> nHeight;
        pWSB_Hyst2 [iEnd + 1] -= pRoot -> nHeight;
    }

    nSum1 = 0;
    nSum2 = 0;

    for (iColumn = 0; iColumn < nWSB_HystColumns; iColumn++)
    {
        nSum1 += pWSB_Hyst1 [iColumn];
        pWSB_Hyst1 [iColumn] = nSum1;
        nSum2 += pWSB_Hyst2 [iColumn];
        pWSB_Hyst2 [iColumn] = nSum2;
    }
}

void WSB_AddPoint (WSB_POINT Point)
{
    if (nWSB_Points % WSB_POINTS_POOL_ALLOCATION_QUANTUM == 0)
    {
        pWSB_Points = vb_resize (pWSB_Points_storage, nWSB_Points + WSB_POINTS_POOL_ALLOCATION_QUANTUM);
    }

    pWSB_Points [nWSB_Points++] = Point;
}

# define WSB_MAX_PAGE_HEIGHT()    1000
# define WSB_HEIGHT_THRESH()      (root_sp.nPageHeight / 20)
# define WSB_WIDTH_THRESH()       20
# define WSB_PEAK_HEIGHT_THRESH() (root_sp.nPageHeight / 3)
# define WSB_STEP_BACK()          64
# define WSB_STEP_FORWARD()       64

void WSB_BuildPoints (void)
{
    int       x, xx;
    WSB_POINT Point;
    Bool      bPeakFromLeft;
    int       nLeftPeak;
    int       nRightPeak;
    BLOCK   * pBlock;

    if (root_sp.nPageHeight < WSB_MAX_PAGE_HEIGHT())
        return;

    if (pWSB_Hyst1 == NULL || pWSB_Hyst2 == NULL)
        WSB_BuildHystograms ();

    for (x = 0; x < nWSB_HystColumns; x++)
    {
        if (pWSB_Hyst2 [x] > WSB_HEIGHT_THRESH ())
            continue;

        Point.xBegin = x;

        while (x < nWSB_HystColumns && pWSB_Hyst2 [x] <= WSB_HEIGHT_THRESH ())
        {
            x++;
        }

        Point.xEnd = x - 1;

        if (Point.xEnd - Point.xBegin + 1 < WSB_WIDTH_THRESH ())
            continue;

        if (Point.xEnd >= nWSB_HystColumns ||
            Point.xBegin <= 0)
        {
            continue;
        }

        nLeftPeak = 0;

        for (xx = Point.xBegin - 1;
                 xx >= 0 && xx > Point.xBegin - WSB_STEP_FORWARD ();
                     xx--)
        {
            if (nLeftPeak < pWSB_Hyst2 [xx])
                nLeftPeak = pWSB_Hyst2 [xx];
        }

        nRightPeak = 0;

        for (xx = Point.xEnd + 1;
                 xx < nWSB_HystColumns && xx < Point.xEnd + WSB_STEP_FORWARD ();
                     xx++)
        {
            if (nRightPeak < pWSB_Hyst2 [xx])
                nRightPeak = pWSB_Hyst2 [xx];
        }

        if (nRightPeak >= WSB_PEAK_HEIGHT_THRESH ())
        {
            bPeakFromLeft = FALSE;
        }
        else if (nLeftPeak >= WSB_PEAK_HEIGHT_THRESH ())
        {
            bPeakFromLeft = TRUE;
        }
        else
        {
            continue;
        }

        Point.yMin     = pWSB_Hyst2 [Point.xEnd];
        Point.yMax     = pWSB_Hyst2 [Point.xEnd];
        Point.yAverage = 0;

        for (xx = Point.xBegin; xx <= Point.xEnd; xx++)
        {
            if (Point.yMin > pWSB_Hyst2 [xx])
                Point.yMin = pWSB_Hyst2 [xx];

            if (Point.yMax < pWSB_Hyst2 [xx])
                Point.yMax = pWSB_Hyst2 [xx];

            Point.yAverage += pWSB_Hyst2 [xx] * pWSB_Hyst2 [xx];
        }

        Point.yAverage = (int) long_sqrt
            ((int32_t) Point.yAverage / (Point.xEnd - Point.xBegin + 1));

        if (bPeakFromLeft)
        {
            for (xx = Point.xBegin;
                    xx <= Point.xEnd && pWSB_Hyst2 [xx] > Point.yAverage;
                        xx++)
            {
            }

            for (;
                    xx < Point.xEnd                        &&
                    xx < Point.xBegin + WSB_STEP_BACK ()   &&
                    pWSB_Hyst2 [xx + 1] <= pWSB_Hyst2 [xx];
                        xx++)
            {
            }
        }
        else
        {
            for (xx = Point.xEnd;
                    xx >= Point.xBegin && pWSB_Hyst2 [xx] > Point.yAverage;
                        xx--)
            {
            }

            for (;
                    xx > Point.xBegin                      &&
                    xx > Point.xEnd - WSB_STEP_BACK ()     &&
                    pWSB_Hyst2 [xx - 1] <= pWSB_Hyst2 [xx];
                        xx--)
            {
            }
        }

        Point.xMain = xx;

        for (pBlock = blocks_st.pBlocksList; pBlock != NULL; pBlock = pBlock -> pNext)
        {
            if (pBlock -> Type != BLOCK_TEXT)
                continue;

            if (pBlock -> Rect.xLeft  < Point.xMain + xWSB_HystOffset &&
                pBlock -> Rect.xRight > Point.xMain + xWSB_HystOffset)
            {
                break;
            }
        }

        if (pBlock == NULL)
            continue;

        WSB_AddPoint (Point);
    }

}

Bool WSB_BreakBlock (BLOCK * p, WSB_POINT Point)
{
    BLOCK *q, *r;
    ROOT  *pRoot;

    int   iColumn;
    int   iLeftColumn, iRightColumn;
    int   nHystSum;

    int   iBreakingColumn;
    int   xBreakingLine;
    int   iLSpaceEnd, iRSpaceEnd;
    Bool  bLineCorrected;

    if (p -> uFlags & BF_WHITE_STRIPS_BREAKING_APPLIED)
        return FALSE;

    if (p -> pHorzHystogram == NULL)
        ErrorInternal ("pHorzHystogram not builded in WSB_BreakBlock");

    /*
     *  Hystograms building
     */

    hyst_st.nHystColumns = p -> Rect.xRight - p -> Rect.xLeft + 1;
    memset (hyst_st.pHystogram, 0, hyst_st.nHystColumns * sizeof (int));

    for (pRoot = p -> pRoots; pRoot != NULL; pRoot = pRoot -> u1.pNext)
    {
        iLeftColumn  = pRoot -> xColumn                       - p -> Rect.xLeft;
        iRightColumn = pRoot -> xColumn + pRoot -> nWidth - 1 - p -> Rect.xLeft;

        hyst_st.pHystogram [iLeftColumn]      += pRoot -> nHeight;
        hyst_st.pHystogram [iRightColumn + 1] -= pRoot -> nHeight;
    }

    nHystSum = 0;

    for (iColumn = 0; iColumn < hyst_st.nHystColumns; iColumn++)
    {
        nHystSum += hyst_st.pHystogram [iColumn];
        hyst_st.pHystogram [iColumn] = nHystSum;
    }

    xBreakingLine   = Point.xMain + xWSB_HystOffset;
    iBreakingColumn = xBreakingLine - p -> Rect.xLeft;

    if (iBreakingColumn < 0 || iBreakingColumn >= hyst_st.nHystColumns)
        goto NO_BREAK;	// the breaking point is not over the block

    /*
     *  Correction of breaking line
     */

    bLineCorrected = FALSE;

    if (hyst_st.pHystogram [iBreakingColumn] != 0)
    {
        int iColumn;

        // the nearest empty column within a third of a line height, to the
        // left, else to the right (none past the histogram's ends)
        for (iColumn = iBreakingColumn - 1;
                iColumn >= 0 &&
                iColumn > iBreakingColumn - p -> nAverageHeight / 3 &&
                hyst_st.pHystogram [iColumn] != 0;
                    iColumn--)
        {
        }

        if (iColumn < 0 || hyst_st.pHystogram [iColumn] != 0)
        {
            for (iColumn = iBreakingColumn + 1;
                    iColumn < hyst_st.nHystColumns &&
                    iColumn < iBreakingColumn + p -> nAverageHeight / 3 &&
                    hyst_st.pHystogram [iColumn] != 0;
                        iColumn++)
            {
            }
        }

        if (iColumn >= 0 && iColumn < hyst_st.nHystColumns &&
            hyst_st.pHystogram [iColumn] == 0)
        {
            xBreakingLine   = iColumn + p -> Rect.xLeft;
            iBreakingColumn = iColumn;
            bLineCorrected  = TRUE;
        }
    }


    /*
     *  Discrimination
     */

    if (hyst_st.pHystogram [iBreakingColumn] != 0)
        goto NO_BREAK;

    for (iLSpaceEnd = iBreakingColumn - 1;
             iLSpaceEnd > 0 && hyst_st.pHystogram [iLSpaceEnd] == 0;
                 iLSpaceEnd--)
    {
    }

    for (iRSpaceEnd = iBreakingColumn + 1;
             iRSpaceEnd < hyst_st.nHystColumns && hyst_st.pHystogram [iRSpaceEnd] == 0;	// the block's histogram (nWSB_HystColumns is the page's)
                 iRSpaceEnd++)
    {
    }

    if (iRSpaceEnd - iLSpaceEnd - 1 < MAX (p -> nAverageHeight, 1))
        goto NO_BREAK;

    /*
     *  Breaking
     */

    if (! BlockBreakOnVertical (p, &q, &r, xBreakingLine, 0))
        goto NO_BREAK;

    q -> uFlags |= BF_WHITE_STRIPS_BREAKING_APPLIED;
    r -> uFlags |= BF_WHITE_STRIPS_BREAKING_APPLIED;
    q -> uFlags |= BF_NOT_GLUE_BLOCK;
    r -> uFlags |= BF_NOT_GLUE_BLOCK;
    return TRUE;

  NO_BREAK:
    p -> uFlags |= BF_WHITE_STRIPS_BREAKING_APPLIED;
    return FALSE;
}

Bool WSB_CutUpperLine (BLOCK * p, WSB_POINT Point)
{
    int ixColumn;
    int yAverageHystHeight;
    int iBlockBreakingColumn;
    int xBlockBreakingLine;

    ROOT * pRoot;
    ROOT * pBestRoot;
    int    nRootDistance;
    int    nBestRootDistance = 0; /* To avoid warning on MPW C/C++ */

    int xLeftBlockMin,   xRightBlockMin;
    int xLeftCorrected,  xRightCorrected;

    int iyColumn;

    int yUpperCutLine,   yLowerCutLine;
    int yFirstLineToCut, ySecondLineToCut;

    if (p -> pHorzHystogram == NULL)
        ErrorInternal ("pHorzHystogram not builded in WSB_BreakBlock");

    /*
     *  Precondition : Hystogram, builded by
     *     Bool WSB_BreakBlock (BLOCK * p, WSB_POINT Point)
     */

    /*
     *  1. Block discrimination heuristics
     */

    if (p -> Rect.yBottom - p -> Rect.yTop + 1 < p -> nAverageHeight * 6)
        return FALSE;

    /*
     *  2. Calculation corrected white strip for block
     */

    /**
     **  2.1. Average block hystogram height
     **/

    {
        int64_t nSquaresSum = 0;	// the sum of squares passes 2^31 on a big page

        for (ixColumn = 0; ixColumn < hyst_st.nHystColumns; ixColumn++)
            nSquaresSum += (int64_t) hyst_st.pHystogram [ixColumn] * hyst_st.pHystogram [ixColumn];

        yAverageHystHeight =
            (int) long_sqrt ((uint32_t) (nSquaresSum / hyst_st.nHystColumns));
    }

    /**
     **  2.2. Find interval of block hystogram minimum
     **/

    iBlockBreakingColumn = Point.xMain + xWSB_HystOffset - p -> Rect.xLeft;
    xBlockBreakingLine   = Point.xMain + xWSB_HystOffset;

    if (hyst_st.pHystogram [iBlockBreakingColumn] > yAverageHystHeight / 3)
        return FALSE;

    for (ixColumn = iBlockBreakingColumn - 1;
             ixColumn >= 0                                              &&
             ixColumn >= iBlockBreakingColumn - p -> nAverageHeight * 2 &&
             hyst_st.pHystogram [ixColumn] <= yAverageHystHeight / 3;
                 ixColumn--)
    {
    }

    xLeftBlockMin = ixColumn + 1 + p -> Rect.xLeft;

    for (ixColumn = iBlockBreakingColumn + 1;
             ixColumn < hyst_st.nHystColumns                                    &&
             ixColumn <= iBlockBreakingColumn + p -> nAverageHeight * 2 &&
             hyst_st.pHystogram [ixColumn] <= yAverageHystHeight / 3;
                 ixColumn++)
    {
    }

    xRightBlockMin = ixColumn - 1 + p -> Rect.xLeft;

    /**
     **  2.3. Find intersection of page and block minimum intervals
     **/

    xLeftCorrected  = MAX (Point.xBegin + xWSB_HystOffset, xLeftBlockMin);
    xRightCorrected = MIN (Point.xEnd   + xWSB_HystOffset, xRightBlockMin);

    /**
     **  2.4. Discrimination corrected white strip
     **/

    if (xRightCorrected - xLeftCorrected + 1 < p -> nAverageHeight)
        return (FALSE);

    /*
     *  3. Find best root in the corrected white strip for block
     */

    pBestRoot = NULL;

    for (pRoot = p -> pRoots; pRoot != NULL; pRoot = pRoot -> u1.pNext)
    {
        if (pRoot -> xColumn                       >= xRightCorrected &&
            pRoot -> xColumn + pRoot -> nWidth - 1 <= xLeftCorrected)
        {
            continue;
        }

        if (IS_LAYOUT_DUST (*pRoot))
            continue;

        if (pRoot -> nHeight < p -> nAverageHeight / 2)
            continue;

        if (pRoot -> xColumn > xBlockBreakingLine)
        {
            nRootDistance = pRoot -> xColumn - xBlockBreakingLine;
        }
        else if (pRoot -> xColumn + pRoot -> nWidth - 1 < xBlockBreakingLine)
        {
            nRootDistance = xBlockBreakingLine
                            - (pRoot -> xColumn + pRoot -> nWidth - 1);
        }
        else
        {
            nRootDistance = 0;
        }

        if (pBestRoot == NULL                      ||
            nRootDistance < nBestRootDistance      ||
            nRootDistance == nBestRootDistance &&
                pRoot -> nWidth > pBestRoot -> nWidth)
        {
            pBestRoot         = pRoot;
            nBestRootDistance = nRootDistance;
        }
    }

    if (pBestRoot == NULL)
        return (FALSE);

    /*
     *  4. Find line horizontal strip for founded root
     */

    iyColumn = pBestRoot -> yRow - p -> Rect.yTop - 1;

    while (iyColumn >= 0 && p -> pHorzHystogram [iyColumn] != 0)
        iyColumn--;

    yUpperCutLine = iyColumn + p -> Rect.yTop;

    iyColumn = pBestRoot -> yRow + pBestRoot -> nHeight - 1
               - p -> Rect.yTop + 1;

    while (iyColumn < p -> Rect.yBottom - p -> Rect.yTop + 1 &&
           p -> pHorzHystogram [iyColumn] != 0)
    {
        iyColumn++;
    }

    yLowerCutLine = iyColumn + p -> Rect.yTop;

    /*
     *  5. Discriminate line horizontal strip
     */

    if (yLowerCutLine - yUpperCutLine < p -> nAverageHeight    ||
        yLowerCutLine - yUpperCutLine > p -> nAverageHeight * 3)
    {
        return (FALSE);
    }

    /*
     *  6. Select lines to cut and Cut!
     */

    if (yUpperCutLine <= p -> Rect.yTop &&
        yLowerCutLine >= p -> Rect.yBottom)
    {
        return (FALSE);
    }


    if (yUpperCutLine <= p -> Rect.yTop)
        return (BlockBreakOnHorizontal (p, NULL, NULL, yLowerCutLine));

    if (yLowerCutLine >= p -> Rect.yBottom)
        return (BlockBreakOnHorizontal (p, NULL, NULL, yUpperCutLine));

    if (yUpperCutLine - p -> Rect.yTop
            < p -> Rect.yBottom - yLowerCutLine)
    {
        yFirstLineToCut  = yLowerCutLine;
        ySecondLineToCut = yUpperCutLine;
    }
    else
    {
        yFirstLineToCut  = yUpperCutLine;
        ySecondLineToCut = yLowerCutLine;
    }

    if      (BlockBreakOnHorizontal (p, NULL, NULL, yFirstLineToCut))
        return (TRUE);
    else if (BlockBreakOnHorizontal (p, NULL, NULL, ySecondLineToCut))
        return (TRUE);
    else
        return (FALSE);
}

void WhiteStripsBreaking (void)
{
    BLOCK   * pBlock;
    int       iPoint;
    WSB_POINT Point;

    WSB_BuildHystograms ();
    WSB_BuildPoints ();

    if (nWSB_Points == 0)
    {
        WSB_FreeData ();
        return;
    }

    for (iPoint = 0; iPoint < nWSB_Points; iPoint++)
    {
        for (pBlock = blocks_st.pBlocksList; pBlock != NULL; pBlock = pBlock -> pNext)
            pBlock -> uFlags &= ~BF_WHITE_STRIPS_BREAKING_APPLIED;

        Point = pWSB_Points [iPoint];

      AGAIN:
        for (pBlock = blocks_st.pBlocksList; pBlock != NULL; pBlock = pBlock -> pNext)
        {
            if (pBlock -> Type != BLOCK_TEXT)
                continue;

            if (pBlock -> uFlags & BF_WHITE_STRIPS_BREAKING_APPLIED)
                continue;

            if (pBlock -> Rect.xLeft  >= Point.xMain + xWSB_HystOffset ||
                pBlock -> Rect.xRight <= Point.xMain + xWSB_HystOffset)
            {
                continue;
            }

            if (WSB_BreakBlock (pBlock, Point))
                goto AGAIN;

            if (WSB_CutUpperLine (pBlock, Point))
                goto AGAIN;
        }
    }

    WSB_FreeData ();
}

void WSB_FreeData (void)
{
    if (pWSB_Hyst1 != NULL)
        std::vector<int> ().swap (pWSB_Hyst1_storage);

    if (pWSB_Hyst2 != NULL)
        std::vector<int> ().swap (pWSB_Hyst2_storage);

    pWSB_Hyst1       = NULL;
    pWSB_Hyst2       = NULL;
    nWSB_HystColumns = 0;
    xWSB_HystOffset  = 0;

    if (pWSB_Points != NULL)
        std::vector<WSB_POINT> ().swap (pWSB_Points_storage);

    pWSB_Points      = NULL;
    nWSB_Points      = 0;
}
