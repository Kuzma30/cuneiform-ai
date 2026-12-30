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
 *              LTBLOCKS.C - Blocks forming                                 *
 *                                                                          *
 ***************************************************************************/

# include <stdlib.h>
# include <string.h>

# include "c_memory.h"
# include "cpage.h"
# include "layout.h"
# include "my_mem.h"
# include "cline.h"

//#include "lns.h"
//#include "rline.h"

#include "minmax.h"

#include <vector>
#include "lt_shared.h"

// Resize an owning vector and return its data, like realloc.
template <class T> static inline T *vb_resize (std::vector<T> &v, size_t n)
{
    v.resize (n);
    return v.data ();
}


thread_local static std::vector<SEPARATOR> pSeps_storage;

Bool32 DeleteSeps (int n)
{
	int32_t i;

	for (i = n; i < lt_data.nSeps-1; i++)
	{
		lt_data.pSeps[i] = lt_data.pSeps[i+1];
	}
	lt_data.nSeps--;

	return TRUE;
}

void SeparatorsGet (void)
{
#define ABS1 10
#define ABS2 40

	//int nl;
	PAGEINFO			  pInfo;
//	LineInfo			  lInfo;
//	LinesTotalInfo        lti;
//	CPAGE_block                pBlock;
	CPAGE_page                pPage;
//	uint32_t				  HorType;
//	uint32_t				  VerType;
	uint32_t				  ResolutionCoeff;
	uint32_t i,j;

	CPAGE_page hPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage( ));
	CPAGE_block hBlock;
//	Point16 p_start, p_end;
	uint32_t key;
	uint32_t color;

	int32_t nPics;
	POLY_  *pPics;
	std::vector<POLY_> pPics_storage;
//	extern Handle hUseCLine;
	CLINE_line hline;


	pPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage( ));
	CPAGE_GetPageData( pPage, PT_PAGEINFO, (void*)&pInfo, sizeof(pInfo));
	ResolutionCoeff = pInfo.DPIY/2;

    SeparatorsFreeData ();


//	 if(!LDPUMA_Skip(hUseCLine))
//	 {
	  hline = CLINE_GetFirstLine(lt_data.HCLINE);
	  if(!hline)
		 return;
      while(hline)
	  {
	   CPDLine cpdata=CLINE_GetLineData(hline);
       if(!cpdata)
          hline=CLINE_GetNextLine(hline);
       else
	   {
        lt_data.nSeps++;
		lt_data.pSeps = vb_resize (pSeps_storage, lt_data.nSeps);

		lt_data.pSeps [lt_data.nSeps-1].xBegin = cpdata->Line.Beg_X;
        lt_data.pSeps [lt_data.nSeps-1].yBegin = cpdata->Line.Beg_Y;
        lt_data.pSeps [lt_data.nSeps-1].xEnd   = cpdata->Line.End_X;
        lt_data.pSeps [lt_data.nSeps-1].yEnd   = cpdata->Line.End_Y;
        lt_data.pSeps [lt_data.nSeps-1].nWidth = cpdata->Line.Wid10/10;
		if(cpdata->Dir==LD_Horiz)
     		lt_data.pSeps [lt_data.nSeps-1].Type   = SEP_HORZ;
		else
            lt_data.pSeps [lt_data.nSeps-1].Type   = SEP_VERT;
		hline=CLINE_GetNextLine(hline);
	   }
	  }
//	 }
/*	 else
	 {
	  pBlock = CPAGE_GetBlockFirst ( pPage, RLINE_BLOCK_TYPE );
	  if(pBlock == NULL) return;
	  CPAGE_GetBlockData( pPage, pBlock, RLINE_BLOCK_TYPE, &lti, sizeof(LinesTotalInfo));
	  HorType = (uint32_t)lti.Hor.Lns;
	  VerType = (uint32_t)lti.Ver.Lns;


	  pBlock = CPAGE_GetBlockFirst ( pPage, HorType );
	  while ( pBlock )
	  {
		CPAGE_GetBlockData( pPage, pBlock, HorType, &lInfo, sizeof(LineInfo));
		nSeps++;
		pSeps = realloc (pSeps, nSeps*sizeof(SEPARATOR));

		pSeps [nSeps-1].xBegin = lInfo.A.x;
        pSeps [nSeps-1].yBegin = lInfo.A.y;
        pSeps [nSeps-1].xEnd   = lInfo.B.x;
        pSeps [nSeps-1].yEnd   = lInfo.B.y;
        pSeps [nSeps-1].nWidth = lInfo.Thickness;
		pSeps [nSeps-1].Type   = SEP_HORZ;
		pBlock = CPAGE_GetBlockNext( pPage, pBlock, HorType );
	  }



	  pBlock = CPAGE_GetBlockFirst ( pPage, VerType );
	  while ( pBlock )
	  {
		CPAGE_GetBlockData( pPage, pBlock, VerType, &lInfo, sizeof(LineInfo));
		nSeps++;
		pSeps = realloc (pSeps, nSeps*sizeof(SEPARATOR));

		pSeps [nSeps-1].xBegin = lInfo.A.x;
        pSeps [nSeps-1].yBegin = lInfo.A.y;
        pSeps [nSeps-1].xEnd   = lInfo.B.x;
        pSeps [nSeps-1].yEnd   = lInfo.B.y;
        pSeps [nSeps-1].nWidth = lInfo.Thickness;
		pSeps [nSeps-1].Type   = SEP_VERT;
		pBlock = CPAGE_GetBlockNext( pPage, pBlock, VerType );
	  }
	 }
*/
	color = 200;
	key = 111;

	/* Deleting short separators */
	for(i = 0; i < lt_data.nSeps; i++)
	{
		if(lt_data.pSeps [i].Type == SEP_VERT)
		{
			if(lt_data.pSeps[i].yEnd - lt_data.pSeps[i].yBegin < ResolutionCoeff)
			{
				DeleteSeps(i);
				i--;
			}
		}
		else
		{
			if(lt_data.pSeps[i].xEnd - lt_data.pSeps[i].xBegin < ResolutionCoeff)
			{
				DeleteSeps(i);
				i--;
			}
		}
	}

	//LDPUMA_WaitUserInput(NULL, NULL);
	//LDPUMA_DeleteLines(NULL, key);

	/* Deleting separators from pictures */
	nPics = 0;
	pPics = NULL;

# define PICS_QUANTUM			128

	for(hBlock = CPAGE_GetBlockFirst(hPage,TYPE_IMAGE);
	hBlock!=NULL;
	hBlock = CPAGE_GetBlockNext(hPage,hBlock,TYPE_IMAGE))
	{
		if (nPics % PICS_QUANTUM == 0)
		{
			pPics = vb_resize (pPics_storage, (nPics / PICS_QUANTUM + 1)
				* PICS_QUANTUM);
		}
		CPAGE_GetBlockData(hPage,hBlock,TYPE_IMAGE, &pPics[nPics++], sizeof(POLY_));
	}

	for (i = 0; i < nPics; i++)
	{
		for (j = 0; j < lt_data.nSeps; j++)
		{
			if( (lt_data.pSeps[j].xBegin > pPics[i].com.Vertex[0].x-10)	&&
				(lt_data.pSeps[j].yBegin > pPics[i].com.Vertex[0].y-10)	&&
				(lt_data.pSeps[j].xEnd   < pPics[i].com.Vertex[1].x+10)	&&
				(lt_data.pSeps[j].yEnd   < pPics[i].com.Vertex[2].y+10))
			{
				DeleteSeps(j);
				j--;
			}
		}
	}

	if (pPics != NULL)
	{
		std::vector<POLY_> ().swap (pPics_storage);
		pPics = NULL;
	}
	nPics = 0;


	/* Удаление близколежащих сепараторов */
	for (i = 0; i < lt_data.nSeps; i++)
	{
		for (j = 0; j < lt_data.nSeps; j++)
		{
			if(lt_data.pSeps [i].Type == SEP_VERT && lt_data.pSeps [j].Type == SEP_VERT)
			{
				if((uint32_t)(abs(lt_data.pSeps[i].xBegin - lt_data.pSeps[j].xEnd  ) < ResolutionCoeff/2) &&
				   (uint32_t)(abs(lt_data.pSeps[i].xEnd   - lt_data.pSeps[j].xBegin) < ResolutionCoeff/2) &&
				   (lt_data.pSeps[i].yBegin < lt_data.pSeps[j].yBegin)	           &&
				   (lt_data.pSeps[i].yEnd   > lt_data.pSeps[j].yEnd))
				{
					DeleteSeps(j);
					j--;
				}
			}
		}
	}


	/* Объединение сепараторов */
	for (i = 0; i < lt_data.nSeps; i++)
	{
		for (j = 0; j < lt_data.nSeps; j++)
		{
			if(lt_data.pSeps [i].Type == SEP_VERT && lt_data.pSeps [j].Type == SEP_VERT)
			{
				if((abs(lt_data.pSeps[i].xBegin - lt_data.pSeps[j].xEnd) < ABS1) &&
				   (lt_data.pSeps[i].yBegin > lt_data.pSeps[j].yEnd)			 &&
				   (uint32_t)(lt_data.pSeps[i].yBegin - lt_data.pSeps[j].yEnd) < ResolutionCoeff/2)
				{
					lt_data.pSeps[i].xBegin = MIN(lt_data.pSeps[i].xBegin, lt_data.pSeps[j].xBegin);
					lt_data.pSeps[i].xEnd = MAX(lt_data.pSeps[i].xEnd, lt_data.pSeps[j].xEnd);
					lt_data.pSeps[i].yBegin = lt_data.pSeps[j].yBegin;
					DeleteSeps(j);
					j--;
				}
			}

			if(lt_data.pSeps [i].Type == SEP_HORZ && lt_data.pSeps [j].Type == SEP_HORZ)
			{
				if((abs(lt_data.pSeps[i].yBegin - lt_data.pSeps[j].yEnd) < ABS1) &&
				   (lt_data.pSeps[i].xBegin > lt_data.pSeps[j].xEnd)			 &&
				   (lt_data.pSeps[i].xBegin - lt_data.pSeps[j].xEnd) < ABS2)
				{
					lt_data.pSeps[i].yBegin = MIN(lt_data.pSeps[i].yBegin, lt_data.pSeps[j].yBegin);
					lt_data.pSeps[i].yEnd = MAX(lt_data.pSeps[i].yEnd, lt_data.pSeps[j].yEnd);
					lt_data.pSeps[i].xBegin = lt_data.pSeps[j].xBegin;
					DeleteSeps(j);
					j--;
				}
			}
		}
	}


	/*
	for(i = 0; i < nSeps; i++)
	{
		color = 200;
		key = 111;
		p_start.x = pSeps[i].xBegin;
		p_start.y = pSeps[i].yBegin;
		p_end.x   = pSeps[i].xEnd;
		p_end.y   = pSeps[i].yEnd;

		LDPUMA_DrawLine(NULL, &p_start, &p_end, 0, color, 4, key);
	}
	*/

		//LDPUMA_WaitUserInput(NULL, NULL);

}



void BlocksAddVirtualSeparatorsBlocks (void)
{
    BLOCK *p;
    int i;
    int BlockType;

    for (i = 0; i < lt_data.nSeps; i++)
    {
        if (lt_data.pSeps [i].uFlags & SEPF_IS_PART)
            continue;

        switch (lt_data.pSeps [i].Type)
        {
            case SEP_HORZ:  BlockType = BLOCK_HORZ_SEPARATOR;  break;
            case SEP_VERT:  BlockType = BLOCK_VERT_SEPARATOR;  break;
            case SEP_RECT:  BlockType = BLOCK_RECT_SEPARATOR;  break;
            default:        continue;
        }

        p                 = BlocksAddDescriptor ();
        p -> nNumber      = ++blocks_st.nNextBlockNumber;
        p -> Type         = BlockType;
        p -> Rect.xLeft   = lt_data.pSeps [i].xBegin;
        p -> Rect.yTop    = lt_data.pSeps [i].yBegin;
        p -> Rect.xRight  = lt_data.pSeps [i].xEnd;
        p -> Rect.yBottom = lt_data.pSeps [i].yEnd;
    }
}

void SeparatorsFreeData (void)
{
    if (lt_data.pSeps != NULL)
        std::vector<SEPARATOR> ().swap (pSeps_storage);

    lt_data.pSeps = NULL;
    lt_data.nSeps = 0;
}
