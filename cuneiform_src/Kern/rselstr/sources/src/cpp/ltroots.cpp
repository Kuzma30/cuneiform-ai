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
 *              Written in 1991 by Yuri Panchul                             *
 *                                                                          *
 *              LTROOTS.C - working with roots file                         *
 *                                                                          *
 ***************************************************************************/

# include <fcntl.h>
# include <stdio.h>
/*# include <crtdbg.h>*/
#include <assert.h>

# include "c_memory.h"
# include "iolib.h"
# include "layout.h"
# include "my_mem.h"

#include "compat_defs.h"

#include <vector>
#include "roots.h"

// The roots: RootsStorage owns them, roots_st.pRoots/nRoots is the view the
// layout code works with.
thread_local static std::vector<ROOT> RootsStorage;
thread_local RootsState roots_st;

void RootsResize (size_t n)
{
    RootsStorage.resize (n);
    roots_st.pRoots = RootsStorage.data ();
}


thread_local static int16_t  nOriginalRoots;

// Segment data of the roots saved over the layout pass.
thread_local static std::vector<ROOT_EXT> RootExts;
thread_local static bool bRootExtsSaved = false;

thread_local static int nRootSpaceWidth;
thread_local static int nRootSpaceHeight;
thread_local static RECTANGLE rRootSpace;

thread_local static int   nPageHeight;
thread_local static int   nSuitablePageHeight;
thread_local static int   nPageOffset;

thread_local static std::vector<ROOT_STRIP> RootStrips;
thread_local static int nRootStrips = 0;

thread_local static int nRootStripsStep;
thread_local static int nRootStripsOffset;


void CalculatePageParameters (void)
{
    ROOT *pRoot;

    roots_st.pAfterRoots = roots_st.pRoots + roots_st.nRoots;

    nOriginalRoots      = roots_st.nRoots;
    roots_st.pAfterOriginalRoots = roots_st.pAfterRoots;

    if (roots_st.nRoots == 0)
    {
        rRootSpace.xLeft   = 0;
        rRootSpace.yTop    = 0;
        rRootSpace.xRight  = -1;
        rRootSpace.yBottom = -1;
    }
    else
    {
        rRootSpace.xLeft   = roots_st.pRoots [0].xColumn;
        rRootSpace.yTop    = roots_st.pRoots [0].yRow;
        rRootSpace.xRight  = roots_st.pRoots [0].xColumn + roots_st.pRoots [0].nWidth  - 1;
        rRootSpace.yBottom = roots_st.pRoots [0].yRow    + roots_st.pRoots [0].nHeight - 1;
    }

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        pRoot -> bReached = FALSE;

        if (rRootSpace.xLeft   > pRoot -> xColumn)
            rRootSpace.xLeft   = pRoot -> xColumn;

        if (rRootSpace.yTop    > pRoot -> yRow)
            rRootSpace.yTop    = pRoot -> yRow;

        if (rRootSpace.xRight  < pRoot -> xColumn + roots_st.pRoots -> nWidth  - 1)
            rRootSpace.xRight  = pRoot -> xColumn + roots_st.pRoots -> nWidth  - 1;

        if (rRootSpace.yBottom < pRoot -> yRow    + roots_st.pRoots -> nHeight - 1)
            rRootSpace.yBottom = pRoot -> yRow    + roots_st.pRoots -> nHeight - 1;
    }

    nRootSpaceWidth  = rRootSpace.xRight  - rRootSpace.xLeft + 1;
    nRootSpaceHeight = rRootSpace.yBottom - rRootSpace.yTop  + 1;

    nPageHeight         = nRootSpaceHeight;
    nSuitablePageHeight = nRootSpaceHeight * 2;
    nPageOffset         = nRootSpaceHeight / 2;
}

void RootStripsCalculate (void)
{
    ROOT *pRoot;
    int  yMin, yMax;
    int  iStrip;
    int  iStripBegin;
    int  iStripEnd;

    if (roots_st.nRoots == 0)
        ErrorInternal ((char *)"nRoots == 0");

    yMin = roots_st.pRoots [0].yRow;
    yMax = roots_st.pRoots [0].yRow + roots_st.pRoots [0].nHeight - 1;

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        if (pRoot -> yRow < yMin)
            yMin = pRoot -> yRow;

        if (pRoot -> yRow + pRoot -> nHeight - 1 > yMax)
            yMax = pRoot -> yRow + pRoot -> nHeight - 1;
    }

    nRootStripsOffset = yMin;
    nRootStripsStep   = 128;
    nRootStrips       = (yMax - yMin
                         + (nRootStripsStep - 1))
                        / nRootStripsStep
                        + 1;
    RootStrips.assign (nRootStrips, ROOT_STRIP ());

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        iStripBegin = (pRoot -> yRow
                       - nRootStripsOffset)
                      / nRootStripsStep;

        iStripEnd   = (pRoot -> yRow + pRoot -> nHeight - 1
                       - nRootStripsOffset)
                      / nRootStripsStep;
		_ASSERT(nRootStrips>iStripEnd); // Piter
		_ASSERT(nRootStrips>iStripBegin);// Piter
        for (iStrip = iStripBegin; iStrip <= iStripEnd; iStrip++)
        {
            if (RootStrips [iStrip].pBegin == NULL ||
                pRoot < RootStrips [iStrip].pBegin)
            {
                RootStrips [iStrip].pBegin = pRoot;
            }

            if (RootStrips [iStrip].pEnd == NULL ||
                pRoot > RootStrips [iStrip].pEnd)
            {
                RootStrips [iStrip].pEnd   = pRoot;
            }
        }
    }
}

void RootStripsGetLoopParameters
(
    int yTop,
    int yBottom,
    ROOT **ppBegin,
    ROOT **ppAfter
)
{
    int  iStripBegin;
    int  iStripEnd;
    ROOT *pBegin;
    ROOT *pEnd;
    int  iStrip;

    if (nRootStripsStep == 0)
        ErrorInternal ((char *)"nRootStripsStep == 0");

    iStripBegin = (yTop
                   - nRootStripsOffset)
                  / nRootStripsStep;

    iStripEnd   = (yBottom
                   - nRootStripsOffset)
                  / nRootStripsStep;

    if (iStripBegin <  0)           iStripBegin = 0;
    if (iStripEnd   <  0)           iStripEnd   = 0;
    if (iStripBegin >= nRootStrips) iStripBegin = nRootStrips - 1;
    if (iStripEnd   >= nRootStrips) iStripEnd   = nRootStrips - 1;

    if (iStripBegin > iStripEnd)
        EXCHANGE_INTS (iStripBegin, iStripEnd);

    pBegin = NULL;
    pEnd   = NULL;

    for (iStrip = iStripBegin; iStrip <= iStripEnd; iStrip++)
    {
        if (RootStrips [iStrip].pBegin == NULL)
            continue;

        if (pBegin == NULL)
        {
            pBegin = RootStrips [iStrip].pBegin;
            pEnd   = RootStrips [iStrip].pEnd;
        }
        else
        {
            if (RootStrips [iStrip].pBegin < pBegin)
                pBegin = RootStrips [iStrip].pBegin;

            if (RootStrips [iStrip].pEnd   > pEnd)
                pEnd   = RootStrips [iStrip].pEnd;
        }
    }

    if ((pBegin == NULL) != (pEnd == NULL))
        ErrorInternal ((char *)"(pBegin == NULL) != (pEnd == NULL)");

    if (pBegin == NULL)
    {
        *ppBegin = NULL;
        *ppAfter = NULL;
    }
    else
    {
        *ppBegin = pBegin;
        *ppAfter = pEnd + 1;
    }
}

void RootsRemoveFromRulers (void)
{
    ROOT *p;
    int  x, y;
    extern void del_root (int16_t row, int16_t col, int16_t h, int16_t w);

    for (p = roots_st.pRoots; p < roots_st.pAfterRoots; p++)
    {
        if (p -> nBlock == REMOVED_BLOCK_NUMBER)
        {
            x = p -> xColumn;
            y = p -> yRow;

            REAL_XY (x, y);
        }
    }
}

void RootsSaveNonLayoutData (void)
{
    if (bRootExtsSaved)
        ErrorInternal ((char *)"RootsSaveNonLayoutData: already saved");

    RootExts.resize (roots_st.nRoots);
    bRootExtsSaved = true;

    for (uint32_t i = 0; i < roots_st.nRoots; i++)
    {
        RootExts [i].wSegmentPtr = roots_st.pRoots [i].u1.u2.wSegmentPtr;
        RootExts [i].wLength     = roots_st.pRoots [i].u1.u2.wLength;
    }
}

void RootsRestoreNonLayoutData_ForDustAndRemoved (void)
{
    if (!bRootExtsSaved)
        ErrorInternal ((char *)"RootsRestoreNonLayoutData: not saved");

    for (size_t i = 0; i < RootExts.size (); i++)
    {
        if (roots_st.pRoots [i].nBlock == DUST_BLOCK_NUMBER ||
            roots_st.pRoots [i].nBlock == REMOVED_BLOCK_NUMBER)
        {
            roots_st.pRoots [i].u1.u2.wSegmentPtr = RootExts [i].wSegmentPtr;
            roots_st.pRoots [i].u1.u2.wLength     = RootExts [i].wLength;
        }
    }
}

void RootsRestoreNonLayoutData (void)
{
    if (!bRootExtsSaved)
        ErrorInternal ((char *)"RootsRestoreNonLayoutData: not saved");

    for (size_t i = 0; i < RootExts.size (); i++)
    {
        roots_st.pRoots [i].u1.u2.wSegmentPtr = RootExts [i].wSegmentPtr;
        roots_st.pRoots [i].u1.u2.wLength     = RootExts [i].wLength;
    }

    std::vector<ROOT_EXT> ().swap (RootExts);
    bRootExtsSaved = false;
}

void RootsFreeData (void)
{
    std::vector<ROOT> ().swap (RootsStorage);
    roots_st.pRoots = NULL;
    roots_st.pAfterRoots = NULL;
    roots_st.nRoots = 0;

    std::vector<ROOT_EXT> ().swap (RootExts);
    bRootExtsSaved = false;

    std::vector<ROOT_STRIP> ().swap (RootStrips);
    nRootStrips = 0;
}

