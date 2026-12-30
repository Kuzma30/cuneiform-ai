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
 *              SESTRING.C - working with string data                       *
 *                                                                          *
 ***************************************************************************/

# include <stdio.h>
# include <stdlib.h>
# include <string.h>

# include "c_memory.h"
# include "extract.h"
# include "my_mem.h"

# include <vector>
#include "roots.h"
#include "cf_strings.h"
#include "layout.h"



// The string being formed.  Its letter and dust lists are views: of the
// buffers below after StringPrepare, or (while a string is split) of the
// lists of an existing string; String never owns them.
thread_local StringLists strings_st;
thread_local static std::vector<int> StringLettersBuffer, StringDustBuffer;

// A string of the list owns its letter and dust lists; the STRING part
// keeps pointing at them.
struct StringNode : STRING
{
    std::vector<int> letters, dust;
};

static StringNode *Node (STRING *p)
{
    return static_cast<StringNode *> (p);
}

void StringPrepare (void)
{
    StringLettersBuffer.assign (roots_st.nRoots, 0);
    StringDustBuffer.assign (roots_st.nRoots, 0);
    strings_st.String.pLettersList = StringLettersBuffer.data ();
    strings_st.String.pDustList    = StringDustBuffer.data ();
}

void StringFree (void)
{
    std::vector<int> ().swap (StringLettersBuffer);
    std::vector<int> ().swap (StringDustBuffer);
    strings_st.String.pLettersList = NULL;
    strings_st.String.pDustList    = NULL;
}

void StringNewDescriptor (void)
{
    strings_st.String.uFlags           = SF_NULL;
    strings_st.String.nLetters         = 0;
    strings_st.String.nDust            = 0;
    strings_st.String.nRecognized      = 0;
    strings_st.String.nSpecialsLetters = 0;
}

Bool StringIncludes (STRING *p, STRING *q)
{
    int    i;
    ROOT * pRoot;
    int    nLettersSquare;
    int    nStringSquare;
    Bool   bNotIncludes;

    if ((p -> uFlags & SF_SPECIAL)     ||
        (q -> uFlags & SF_SPECIAL)     ||
        p -> yMin > q -> yMiddleTop    ||
        p -> yMax < q -> yMiddleBottom
       )
    {
        return FALSE;
    }

    nLettersSquare = 0;

    for (i = 0; i < q -> nLetters; i++)
    {
        pRoot           = & roots_st.pRoots [q -> pLettersList [i]];
        nLettersSquare += pRoot -> nWidth * pRoot -> nHeight;
    }

    nStringSquare = (q -> xRight - q -> xLeft + 1)
                    * (q -> yBottom - q -> yTop + 1);

    if (lt_par.bOptionBusinessCardsLayout)
    {
           bNotIncludes =
            (
                (q -> uFlags & SF_VERTCUT) &&
                q -> nLetters > 0  &&
                nLettersSquare   >= nStringSquare / 3
            )
            ||
            (
              q -> nLetters >= 5  &&
              q -> nRecognized >= q -> nLetters / 2  &&
              nLettersSquare   >= nStringSquare / 3
            );
    }
    else
    {
        bNotIncludes =
            q -> nLetters    >= 5                  &&
            q -> nRecognized >= q -> nLetters / 2  &&
            q -> yMiddleTop  >  p -> yMiddleBottom &&
            nLettersSquare   >= nStringSquare / 2;
    }

    if (bNotIncludes)
    {
        return (FALSE);
    }
    else
    {
        return (TRUE);
    }
}

void StringRemove (STRING *p)
{
    int i;

    for (i = 0; i < p -> nLetters; i++)
        roots_st.pRoots [p -> pLettersList [i]].bType &= ~ROOT_USED;

    if (p == strings_st.pStringsList)
        strings_st.pStringsList = strings_st.pStringsList -> pNext;

    if (p == strings_st.pStringsListEnd)
        strings_st.pStringsListEnd = strings_st.pStringsListEnd -> pPrev;

    if (p -> pPrev != NULL) p -> pPrev -> pNext = p -> pNext;
    if (p -> pNext != NULL) p -> pNext -> pPrev = p -> pPrev;

    if (p == strings_st.pStringsUpList)
        strings_st.pStringsUpList = strings_st.pStringsUpList -> pDown;

    if (p == strings_st.pStringsDownList)
        strings_st.pStringsDownList = strings_st.pStringsDownList -> pUp;

    if (p -> pUp   != NULL) p -> pUp   -> pDown = p -> pDown;
    if (p -> pDown != NULL) p -> pDown -> pUp   = p -> pUp;

    delete Node (p);
}

void StringAccountRectangle1 (int iRoot)
{
    ROOT *pRoot = &roots_st.pRoots [iRoot];

    if (! (strings_st.String.uFlags & SF_RECT_ACCOUNTED))
    {
        strings_st.String.xLeft   = pRoot -> xColumn;
        strings_st.String.yTop    = pRoot -> yRow;
        strings_st.String.xRight  = pRoot -> xColumn + pRoot -> nWidth - 1;
        strings_st.String.yBottom = pRoot -> yRow + pRoot -> nHeight - 1;
        strings_st.String.uFlags  |= SF_RECT_ACCOUNTED;
    }
    else
    {
        if (strings_st.String.xLeft > pRoot -> xColumn)
            strings_st.String.xLeft   = pRoot -> xColumn;

        if (strings_st.String.yTop  > pRoot -> yRow)
            strings_st.String.yTop    = pRoot -> yRow;

        if (strings_st.String.xRight < pRoot -> xColumn + pRoot -> nWidth - 1)
            strings_st.String.xRight  = pRoot -> xColumn + pRoot -> nWidth - 1;

        if (strings_st.String.yBottom < pRoot -> yRow + pRoot -> nHeight - 1)
            strings_st.String.yBottom = pRoot -> yRow + pRoot -> nHeight - 1;
    }
}

void StringAccountRectangle2 (STRING *pString, int iRoot)
{
    ROOT *pRoot = &roots_st.pRoots [iRoot];

    if (! (pString -> uFlags & SF_RECT_ACCOUNTED))
    {
        pString -> xLeft   = pRoot -> xColumn;
        pString -> yTop    = pRoot -> yRow;
        pString -> xRight  = pRoot -> xColumn + pRoot -> nWidth - 1;
        pString -> yBottom = pRoot -> yRow + pRoot -> nHeight - 1;
        pString -> uFlags  |= SF_RECT_ACCOUNTED;
    }
    else
    {
        if (pString -> xLeft > pRoot -> xColumn)
            pString -> xLeft   = pRoot -> xColumn;

        if (pString -> yTop  > pRoot -> yRow)
            pString -> yTop    = pRoot -> yRow;

        if (pString -> xRight < pRoot -> xColumn + pRoot -> nWidth - 1)
            pString -> xRight  = pRoot -> xColumn + pRoot -> nWidth - 1;

        if (pString -> yBottom < pRoot -> yRow + pRoot -> nHeight - 1)
            pString -> yBottom = pRoot -> yRow + pRoot -> nHeight - 1;
    }
}

void StringCountRecog (STRING *q)
{
    int i, j;
    q->nRecognized = 0;
    for (i = 0; i < q -> nLetters; i++)
    {
        j = q -> pLettersList [i];
        if (roots_st.pRoots [j].bType & ROOT_LETTER)
          q->nRecognized++;
    }
}

void StringAddLetter1 (int iRoot)
{
    strings_st.String.pLettersList [strings_st.String.nLetters++] = iRoot;

    if (roots_st.pRoots [iRoot].bType & ROOT_LETTER)
        strings_st.String.nRecognized++;

    StringAccountRectangle1 (iRoot);
}

void StringAddDust2 (STRING *pString, int iRoot)
{
    StringNode *n = Node (pString);

    n -> dust.push_back (iRoot);
    n -> pDustList = n -> dust.data ();
    n -> nDust++;
}

STRING *StringAddToList (void)
{
    STRING *pNew;
    STRING *p;

    StringNode *pNode = new StringNode;
    static_cast<STRING &> (*pNode) = strings_st.String;
    pNode -> letters.assign (strings_st.String.pLettersList, strings_st.String.pLettersList + strings_st.String.nLetters);
    pNode -> dust.assign (strings_st.String.pDustList, strings_st.String.pDustList + strings_st.String.nDust);
    pNode -> pLettersList = pNode -> letters.empty () ? NULL : pNode -> letters.data ();
    pNode -> pDustList    = pNode -> dust.empty () ? NULL : pNode -> dust.data ();
    pNew = pNode;

    if (strings_st.pStringsList == NULL)
    {
        strings_st.pStringsList    = pNew;
        strings_st.pStringsListEnd = pNew;
        pNew -> pNext   = NULL;
        pNew -> pPrev   = NULL;
    }
    else
    {
        strings_st.pStringsListEnd -> pNext = pNew;
        pNew -> pNext            = NULL;
        pNew -> pPrev            = strings_st.pStringsListEnd;
        strings_st.pStringsListEnd          = pNew;
    }

    if (strings_st.pStringsUpList == NULL)
    {
        strings_st.pStringsUpList = strings_st.pStringsDownList = pNew;
        pNew -> pUp    = NULL;
        pNew -> pDown  = NULL;
    }
    else if (! (strings_st.pStringsUpList -> uFlags & SF_NEED_DELETE) &&
             (strings_st.pStringsUpList -> yMiddleTop > pNew -> yMiddleBottom ||
              strings_st.pStringsUpList -> yMiddleBottom > pNew -> yMiddleTop &&
              strings_st.pStringsUpList -> xLeft > pNew -> xLeft))
    {
        pNew -> pUp           = NULL;
        pNew -> pDown         = strings_st.pStringsUpList;
        strings_st.pStringsUpList -> pUp = pNew;
        strings_st.pStringsUpList        = pNew;
    }
    else
    {
        for (p = strings_st.pStringsUpList; p -> pDown != NULL; p = p -> pDown)
        {
            if (p -> pDown -> uFlags & SF_NEED_DELETE)
                continue;

            if (pNew -> yMiddleBottom <= p -> pDown -> yMiddleTop ||
                pNew -> yMiddleTop    <= p -> pDown -> yMiddleBottom &&
                pNew -> xLeft         <= p -> pDown -> xLeft)
            {
                break;
            }
        }

        if (p -> pDown == NULL)
        {
            pNew -> pUp               = strings_st.pStringsDownList;
            pNew -> pDown             = NULL;
            strings_st.pStringsDownList -> pDown = pNew;
            strings_st.pStringsDownList          = pNew;
        }
        else
        {
            pNew -> pUp          = p;
            pNew -> pDown        = p -> pDown;
            p    -> pDown -> pUp = pNew;
            p    -> pDown        = pNew;
        }
    }

    return (pNew);
}

static int StringListCompProc (const void *p1, const void *p2)
{
    return (roots_st.pRoots [*((int*)(p1))].xColumn - roots_st.pRoots [*((int*)(p2))].xColumn);
}

void StringSortLetters (STRING *pString)
{
    q_sort ((char *) pString -> pLettersList,
           pString -> nLetters,
           sizeof (int),
           StringListCompProc);
}

void StringSortDust (STRING *pString)
{
    q_sort ((char *) pString -> pDustList,
           pString -> nDust,
           sizeof (int),
           StringListCompProc);
}

void StringOutput (void)
{
    extern void file_string(STRING * n);
    strings_st.String.nBlock = blk_st.nCurrentBlock;
    strings_st.String.nUserNum = blk_st.pCurrentBlock->nUserNum;// Piter 08-17-95 06:41pm
    strings_st.String.yBottom++;
    strings_st.String.xRight++;

    file_string(&strings_st.String);
}

void StringsListOutput (void)
{

    while (strings_st.pStringsUpList != NULL)
    {
        memcpy (&strings_st.String, strings_st.pStringsUpList, sizeof (strings_st.String));
        StringOutput ();
        StringRemove (strings_st.pStringsUpList);
    }

    StringsFreeMemory ();
}

void StringUpdate (STRING *pString)
{
    int i;

    pString -> uFlags &= ~(SF_RECT_ACCOUNTED | SF_REPRESENTATION_ACCOUNTED);

    for (i = 0; i < pString -> nLetters; i++)
    {
        roots_st.pRoots [pString -> pLettersList [i]].bType &= ~ROOT_SPECIAL_LETTER;
        roots_st.pRoots [pString -> pLettersList [i]].bType |= ROOT_USED;
        StringAccountRectangle2 (pString, pString -> pLettersList [i]);
    }

    StringSortLetters (pString);
    StringSortDust    (pString);
    StringCalculateParameters (pString);
    pString -> uFlags &= ~SF_NEED_UPDATE;
}

void StringsListUpdate (void)
{
    STRING *pString, *pNext;


    for (pString = strings_st.pStringsList; pString != NULL; pString = pNext)
    {
        pNext = pString -> pNext;

        if (pString -> uFlags & SF_NEED_DELETE)
            StringRemove (pString);
    }


    for (pString = strings_st.pStringsList; pString != NULL; pString = pString -> pNext)
    {
        if (pString -> uFlags & SF_NEED_UPDATE)
            StringUpdate (pString);
    }

}

void StringsFreeMemory (void)
{
    STRING *pTemp;

    while (strings_st.pStringsList != NULL)
    {
        pTemp = strings_st.pStringsList;
        strings_st.pStringsList = strings_st.pStringsList -> pNext;

        delete Node (pTemp);
    }

    strings_st.pStringsList     = NULL;
    strings_st.pStringsListEnd  = NULL;
    strings_st.pStringsUpList   = NULL;
    strings_st.pStringsDownList = NULL;
    StringFree ();
}
