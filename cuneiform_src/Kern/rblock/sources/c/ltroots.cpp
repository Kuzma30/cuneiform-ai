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
# include <unistd.h>
/*# include <crtdbg.h>*/
#include <assert.h>

# include "c_memory.h"
# include "iolib.h"
# include "layout.h"
# include "my_mem.h"
#include "compat_defs.h"

#include <vector>
#include "lt_shared.h"
#include "roots.h"

// The roots: RootsStorage owns them, roots_st.pRoots/nRoots is the view the
// layout code works with.
thread_local static std::vector<ROOT> RootsStorage;
thread_local RootsState roots_st;
thread_local RootSpace root_sp;

void RootsResize (size_t n)
{
    RootsStorage.resize (n);
    roots_st.pRoots = RootsStorage.data ();
}


thread_local static int16_t  nOriginalRoots;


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
        root_sp.rRootSpace.xLeft   = 0;
        root_sp.rRootSpace.yTop    = 0;
        root_sp.rRootSpace.xRight  = -1;
        root_sp.rRootSpace.yBottom = -1;
    }
    else
    {
        root_sp.rRootSpace.xLeft   = roots_st.pRoots [0].xColumn;
        root_sp.rRootSpace.yTop    = roots_st.pRoots [0].yRow;
        root_sp.rRootSpace.xRight  = roots_st.pRoots [0].xColumn + roots_st.pRoots [0].nWidth  - 1;
        root_sp.rRootSpace.yBottom = roots_st.pRoots [0].yRow    + roots_st.pRoots [0].nHeight - 1;
    }

    for (pRoot = roots_st.pRoots; pRoot < roots_st.pAfterRoots; pRoot++)
    {
        pRoot -> bReached = FALSE;

        if (root_sp.rRootSpace.xLeft   > pRoot -> xColumn)
            root_sp.rRootSpace.xLeft   = pRoot -> xColumn;

        if (root_sp.rRootSpace.yTop    > pRoot -> yRow)
            root_sp.rRootSpace.yTop    = pRoot -> yRow;

        if (root_sp.rRootSpace.xRight  < pRoot -> xColumn + roots_st.pRoots -> nWidth  - 1)
            root_sp.rRootSpace.xRight  = pRoot -> xColumn + roots_st.pRoots -> nWidth  - 1;

        if (root_sp.rRootSpace.yBottom < pRoot -> yRow    + roots_st.pRoots -> nHeight - 1)
            root_sp.rRootSpace.yBottom = pRoot -> yRow    + roots_st.pRoots -> nHeight - 1;
    }

    root_sp.nRootSpaceWidth  = root_sp.rRootSpace.xRight  - root_sp.rRootSpace.xLeft + 1;
    root_sp.nRootSpaceHeight = root_sp.rRootSpace.yBottom - root_sp.rRootSpace.yTop  + 1;
/*
    printf ("[%d, %d]-[%d, %d] : w: %d h: %d\n",
            (int) rRootSpace.xLeft,
            (int) rRootSpace.yTop,
            (int) rRootSpace.xRight,
            (int) rRootSpace.yBottom,
            (int) nRootSpaceWidth,
            (int) nRootSpaceHeight);
    LT_Getch ();
*/

    root_sp.nPageHeight         = root_sp.nRootSpaceHeight;
    nSuitablePageHeight = root_sp.nRootSpaceHeight * 2;
    nPageOffset         = root_sp.nRootSpaceHeight / 2;
}

void RootStripsCalculate (void)
{
    ROOT *pRoot;
    int  yMin, yMax; // впоследствии -- это ординаты начала
                     // и конца массива проекций всех рутов (на вертикаль)
    int  iStrip;
    int  iStripBegin;
    int  iStripEnd;

    if (roots_st.nRoots == 0)
        ErrorInternal ("nRoots == 0");

    // вычисление минимальной и максимальной ординаты
    // коробок символов ("рутов").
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
    // то есть nRootStrips -- это ближайшее сверху
    // к (yMax - yMin) кратное 128; например, при совпадении
    // yMax и yMin это просто 128 и есть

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
        ErrorInternal ("nRootStripsStep == 0");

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
        ErrorInternal ("(pBegin == NULL) != (pEnd == NULL)");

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







void RootsFreeData (void)
{
    std::vector<ROOT> ().swap (RootsStorage);
    roots_st.pRoots = NULL;
    roots_st.pAfterRoots = NULL;
    roots_st.nRoots = 0;

    std::vector<ROOT_STRIP> ().swap (RootStrips);
    nRootStrips = 0;
}
