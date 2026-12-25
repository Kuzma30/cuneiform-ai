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
 *                   P A G E   L A Y O U T                                  *
 *                                                                          *
 *              Written in 1991 by Yuri Panchul                             *
 *                                                                          *
 *              LTHYST.C - Working with hystogram                           *
 *                                                                          *
 ***************************************************************************/

# include <stdio.h>
# include <stdlib.h>
# include <string.h>

# include "c_memory.h"
# include "layout.h"

# include <vector>
# include "my_mem.h"
#include "lt_shared.h"

// The hystogram arrays: the storages own the memory, the pointers are
// the views the layout code indexes (NULL while nothing is allocated).
static std::vector<int> HystogramStorage, HystVertHeightesSumStorage,
    HystHorzHeightesSumStorage, HystInt1Storage, HystInt2Storage,
    HystTopsStorage, HystBottomsStorage;
int  *pHystogram           = NULL;
int  *pHystVertHeightesSum = NULL;
int  *pHystHorzHeightesSum = NULL;
int  *pHystInt1            = NULL;
int  *pHystInt2            = NULL;
int  *pHystTops            = NULL;
int  *pHystBottoms         = NULL;
int  nHystColumns          = 0;
int  nHystColumnWidth      = 0;

static int *HystogramArray (std::vector<int> &storage, int n)
{
    storage.assign (n, 0);
    return storage.data ();
}

Bool HystogramAllocateBody (void)
{
    BLOCK *p;
    int nBlockWidth;
    int nBlockHeight;
    int nMaxValue;

    HystogramFreeData ();
    nMaxValue = 0;

    for (p = blocks_st.pBlocksList; p != NULL; p = p -> pNext)
    {
        nBlockWidth  = p -> Rect.xRight  - p -> Rect.xLeft + 1;
        nBlockHeight = p -> Rect.yBottom - p -> Rect.yTop  + 1;

        if (nBlockWidth > nMaxValue)
            nMaxValue = nBlockWidth;

        if (nBlockHeight > nMaxValue)
            nMaxValue = nBlockHeight;
    }

    if (nMaxValue == 0)
        return (FALSE);

    nMaxValue++;
    // one more for pHystogram: it is used up to that index
    pHystogram           = HystogramArray (HystogramStorage, nMaxValue + 1);
    pHystVertHeightesSum = HystogramArray (HystVertHeightesSumStorage, nMaxValue);
    pHystHorzHeightesSum = HystogramArray (HystHorzHeightesSumStorage, nMaxValue);
    pHystInt1            = HystogramArray (HystInt1Storage, nMaxValue);
    pHystInt2            = HystogramArray (HystInt2Storage, nMaxValue);

    if (bOptionSpecialHorizontalCutting)
    {
        pHystTops    = HystogramArray (HystTopsStorage, nMaxValue);
        pHystBottoms = HystogramArray (HystBottomsStorage, nMaxValue);
    }

    return (TRUE);
}

void HystogramMakeIntegral (int *pInt, int *p, int nWidth)
{
    int nSum = 0;
    int i;

    for (i = 0; i < nWidth; i++)
    {
        nSum += p [i];
        pInt [i] = nSum;
    }
}

void HystogramFreeData (void)
{
    for (std::vector<int> *s : { &HystogramStorage, &HystVertHeightesSumStorage,
                                 &HystHorzHeightesSumStorage, &HystInt1Storage,
                                 &HystInt2Storage, &HystTopsStorage,
                                 &HystBottomsStorage })
        std::vector<int> ().swap (*s);

    pHystogram           = NULL;
    pHystVertHeightesSum = NULL;
    pHystHorzHeightesSum = NULL;
    pHystInt1            = NULL;
    pHystInt2            = NULL;
    pHystTops            = NULL;
    pHystBottoms         = NULL;
    nHystColumns         = 0;
    nHystColumnWidth     = 0;
}
