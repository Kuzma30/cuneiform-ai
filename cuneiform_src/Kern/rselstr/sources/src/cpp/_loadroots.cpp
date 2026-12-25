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

# include <string.h>
/*# include <crtdbg.h>*/
#include <assert.h>
#include "compat_defs.h"



# include "new_c.h"

#include <vector>
#include "roots.h"

static Handle resFile_comp;
static Handle logFile_comp;
static Handle resFile_pict;
static Handle logFile_pict;
static Handle resFile_blocks;
static Handle logFile_blocks;
static uint16_t pBlockHystogram[MaxHeightOfLetter];
static uint32_t nComps;
CCOM_handle exthCCOM;

# undef __LOAD_ROOTS_C__

extern Rect16 oldRoot;


static FILE* f_cut_str=NULL;
static FILE* f_cut_comp=NULL;

#define POSSIBLE_PICTURES CPAGE_GetInternalType("possible pictures")


Bool32 Open_Res_Log( void )
{

	logFile_comp   = NULL;
	resFile_comp   = NULL;
	logFile_pict   = NULL;
	resFile_pict   = NULL;
	logFile_blocks = NULL;
	resFile_blocks = NULL;








	return TRUE;
}

Bool32 Close_Res_Log( void )
{

	if (logFile_comp!=NULL)
	{
		logFile_comp=NULL;
	}
	if (resFile_comp!=NULL)
	{
		resFile_comp=NULL;
	}
	if (logFile_pict!=NULL)
	{
		logFile_pict=NULL;
	}
	if (resFile_pict!=NULL)
	{
		resFile_pict=NULL;
	}
	if (logFile_blocks!=NULL)
	{
		logFile_blocks=NULL;
	}
	if (resFile_blocks!=NULL)
	{
		resFile_blocks=NULL;
	}

	if(f_cut_str)
		fclose(f_cut_str);


	if(f_cut_comp)
		fclose(f_cut_comp);




	return TRUE;
}


// Boxes of the big letters RPIC found ("pic's to letters boxes" blocks),
// kept while the roots are read.
static std::vector<RPIC_Comp_Rect> BigLetters;

static void FillBigLetters (CPAGE_page hCPAGE)
{
	CPAGE_type BlockType;
	CPAGE_block pBlock;
	RPIC_Comp_Rect CompRect;

	BlockType = CPAGE_GetInternalType("pic's to letters boxes");

	BigLetters.clear();
	for (pBlock = CPAGE_GetBlockFirst(hCPAGE, BlockType); pBlock;
	     pBlock = CPAGE_GetBlockNext(hCPAGE, pBlock, BlockType))
	{
		CPAGE_GetBlockData(hCPAGE, pBlock, BlockType, &CompRect, sizeof(CompRect));
		BigLetters.push_back(CompRect);
	}
}

// The possible pictures inside tables are of no use for the strings:
// drop those blocks.
static void DropPicsInTables (CPAGE_page hCPAGE)
{
	CPAGE_block h;

	while ((h = CPAGE_GetBlockFirst(hCPAGE, POSSIBLE_PICTURES)) != NULL)
		CPAGE_DeleteBlock(hCPAGE, h);
}


Bool32 IsNotBigLetter (CCOM_comp *comp)
{
	if(comp->scale > 3) return TRUE;
	for (const RPIC_Comp_Rect &big : BigLetters)
	{
		if( (comp->upper >= big.upper)&&
			(comp->left >= big.left)&&
			(comp->upper + comp->h <= big.upper + big.h)&&
			(comp->left + comp->w <= big.left + big.w))
		{
			return FALSE;
		}
	}

	return TRUE;
}


/************************************************************************/

Bool32 ReadRoots(CCOM_handle hCCOM)
{
	CCOM_comp * comp = NULL;
	CPAGE_page		pPage;
	PAGEINFO	pInfo;
	uint32_t i;
	int max_h=50;

	exthCCOM = hCCOM;
    RootsFreeData ();
	roots_st.nRoots = 0;


	pPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage( ));
	CPAGE_GetPageData( pPage, PT_PAGEINFO, (void*)&pInfo, sizeof(pInfo));

	max_h=(max_h*(pInfo.DPIY+1))/300;
	FillBigLetters(pPage);
	DropPicsInTables(pPage);




	//**************************************

	for(i=0;i<MaxHeightOfLetter;i++)
	{
		pBlockHystogram[i] = 0;
	}


	comp = CCOM_GetFirst(hCCOM,NULL);
	int h;
    while (comp)
    {
		h=comp->h;
		if((h > MinHeightOfLetter) && (h < MaxHeightOfLetter))
		{
			nComps++;
			pBlockHystogram[h]++;
		}


		if(comp->scale>1)
		{
			if(comp->scale>2||h>max_h)
			{
			 if(IsNotBigLetter(comp))
				 goto lNextComp;
			}
		}

        AddRoot(comp, TRUE)
			;
	lNextComp:
			comp = CCOM_GetNext(comp,NULL);
    }


	//*********** Rom 08-02-99 *************

	std::vector<RPIC_Comp_Rect>().swap(BigLetters);


	//**************************************


    return (TRUE);

}

Bool AddRoot(CCOM_comp * comp, Bool32 FirstTime)
{
ROOT   RootRecord = {0};
int h=comp->h;
int w=comp->w;

        _ASSERT(comp);


		//***************Rom********************

		if ( (h/w > 20) || (w/h > 20))
			return FALSE;// Piter

		//**************************************

		//***************Rom********************
		if ( h*w < 6 )
			return FALSE;// Piter

		//**************************************

        RootRecord.bReached   = FALSE;
		RootRecord.pComp = comp;

		RootRecord.yRow = comp->upper;
        RootRecord.xColumn = comp->left;
		RootRecord.u1.pNext = NULL;
        RootRecord.nHeight = h;
        RootRecord.nWidth = w;
        RootRecord.nBlock = 0;
		RootRecord.nUserNum = 0;

		RootRecord.bType = ROOT_DUST|ROOT_RECOGNIZED ;
		if(comp->type & CCOM_CH_LETTER)
			RootRecord.bType = ROOT_DUST | ROOT_LETTER | ROOT_RECOGNIZED;
		if(comp->type & (CCOM_CH_DUST | CCOM_CH_PUNCT ))
			RootRecord.bType = ROOT_DUST;
		if(comp->type & CCOM_CH_DUST && (comp->w+7)/8*comp->h<2 )
			RootRecord.bType = 0 ;
		if(comp->type & CCOM_CH_GREAT )
			RootRecord.bType = 0;

        if (roots_st.nRoots % ROOTS_QUANTUM == 0 && FirstTime)
        {
            RootsResize ((size_t) (roots_st.nRoots / ROOTS_QUANTUM + 10) * ROOTS_QUANTUM);

        }

        roots_st.nRoots++;

        if (roots_st.pRoots == NULL)
        {
            ErrorNoEnoughMemory ("in LTROOTS.C, AddRoot");
            roots_st.nRoots = 0;
            return FALSE;
        }

        roots_st.pRoots [roots_st.nRoots - 1] = RootRecord;


		if(roots_st.nRoots>1&&FirstTime)
			roots_st.pRoots [roots_st.nRoots - 2].u1.pNext = roots_st.pRoots + roots_st.nRoots - 1;

return TRUE;
}
