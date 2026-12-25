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
 *              LTMAIN.C - the main routine                                 *
 *                                                                          *
 ***************************************************************************/

# include <stdio.h>
# include <string.h>
# include <time.h>

# include "iolib.h"
# include "layout.h"
# include "extract.h"
# include "kernel.h"
# include "status.h"
#include "lt_shared.h"
#include "roots.h"



extern uint16_t run_options;

/*********************************/
//CPAGE_block hBlocksAfterFirstExtraction = NULL;

static Bool bOptionForceOneColumn      = FALSE;
Bool bOptionBusinessCardsLayout = FALSE;

Bool bOptionBlocksRemovingByPageMatrix       = TRUE;
Bool bOptionBlocksRemovingByDustDistribution = TRUE;
Bool bOptionSpecialHorizontalCutting         = TRUE;








void LT_FreeAllData (void)
{
    WSB_FreeData ();
    SmartBreakingFreeData ();
    HystogramFreeData ();
    SeparatorsFreeData ();
    BlocksFreeData ();
    PageMatrixFreeData ();
    CompsFreeData ();
    IntervalsFreeData ();
//    InclinesFreeData ();
    RootsFreeData ();


}


void PageLayoutPart1 (void)
{
int i;
i=0; i=i;


    if (roots_st.nRoots == 0)
        //ErrorInternal ("Page is empty");
		return;

    blocks_st.nNextBlockNumber = FIRST_REGULAR_BLOCK_NUMBER;


    CalculatePageParameters ();
    SeparatorsGet ();


    PageMatrixBuild ();


    // выделить в матрице страницы компоненты связности;
    // настроить в рутах поле nBlock на хранение этой
    // полезной информации; сами компоненты связности -- не хранятся.
    InitialBreakingProceed ();


//    InclinesAccount ();
    RotatePageToIdeal ();
//    InclinesFreeData ();
    RootStripsCalculate ();


    BlocksExtract ();
	//BlockAnalyse();
 /*    Pit 09-27-94 03:42pm
    new_picture(3,5,300,500);
    del_picture(0);
    new_picture(300,500,100,100);

    BlocksExtract ();

*/
    BlocksBreak ();


    BlocksAddVirtualSeparatorsBlocks ();


    BlocksRemoveFrameLikeRoots ();


    BlocksGlue ();


    BlocksBuildEmbeddingLists ();


    BlocksAbsorbDust ();


    PageMatrixExcludeSeparators (TRUE);


    BlocksRemoveEmptyBlocks ();


    BlocksAbsorbDust ();
    BlocksDisAbsorbBoundaryDust ();


    if (status_st.cut_page_left || status_st.cut_page_right)
    {
        BlocksCutPageEdges ();

    }

}


void PageStrings1 (void)
{
    int i;


    if (roots_st.nRoots == 0)
		ErrorEmptyPage();
//        ErrorInternal ("Page is empty");

    blocks_st.nNextBlockNumber = FIRST_REGULAR_BLOCK_NUMBER;


    CalculatePageParameters ();


//    InclinesAccount ();
    RotatePageToIdeal ();
//    InclinesFreeData ();
    RootStripsCalculate ();

    for (i = 0; i < roots_st.nRoots; i++)
        roots_st.pRoots [i].nBlock = FIRST_REGULAR_BLOCK_NUMBER;


    BlocksExtract ();
	//BlockAnalyse();

}


void LayoutPart1 (void)
{



    bOptionForceOneColumn      = ((run_options & FORCE_ONE_COLUMN) != 0);
    bOptionBusinessCardsLayout = ((run_options & BCRLOUT) != 0);

    bOptionBlocksRemovingByPageMatrix       = ! bOptionBusinessCardsLayout;
    bOptionBlocksRemovingByDustDistribution = ! bOptionBusinessCardsLayout;
    bOptionSpecialHorizontalCutting         = FALSE;

    if (bOptionForceOneColumn)
        PageStrings1 ();
    else
        PageLayoutPart1 ();

// маркируются ROOTы попадающие в ячейки таблиц
    //DDD SheetsCorrectRoots(); // Piter 08-17-95 07:29pm
    BlocksExtract ();
	//BlockAnalyse();

// ******** temporary ***************
    // Piter 08-28-95 05:58pm
    // Удаление фрагментов не входящих в таблицы
//{
//    BLOCK *p;
//    lrep:
//       for (p = pBlocksList; p != NULL; p = p -> pNext)
//  switch(p -> nUserNum)
//  {
//  case 0:
//        BlockRemove (p);
//        goto lrep;
//  }

//}//**************************************

}

/**********************************************/
/*
void PageLayout(void);

void main (int nArgc, char **pArgv)
{
    int  i;
    int nFilesDefined = 0;
    char *p;

    for (i = 1; i < nArgc; i++)
    {
        if (*pArgv[i] == '-')
        {
            for (p = pArgv[i] + 1; *p; p++)
                switch (*p)
                {
                    case 'h':
                        printf (szHelpText);
                        exit (0);
                    default:
                        fprintf (stderr, "Bad option: \"%s\"\n%s\n",
                                pArgv [i], szQuickHelpText);
                        exit (-1);
                        break;
                }
        }
        else
        {
            switch (nFilesDefined)
            {
                case 0:
                    strcpy (szRootsFilename, pArgv [i]);
                    nFilesDefined++;
                    break;

                default:
                    fprintf (stderr, "Unnecessary filename: \"%s\"\n%s\n",
                                pArgv [i], szQuickHelpText);
                    exit (-1);
            }
        }
    }

    RootsLoadFile (szRootsFilename);
    PageLayout ();
    exit (0);
}
*/
