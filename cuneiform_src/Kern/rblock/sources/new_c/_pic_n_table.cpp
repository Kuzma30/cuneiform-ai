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

# include "new_c.h"
#include "minmax.h"
#include "roots.h"

/************** External declaration ***********************/
//extern uchar *CellsPage;
//extern RPIC_Comp_Rect * pBigLetters;
//extern int nBigLetters;

//extern Handle logFile_comp;


//extern CCOM_comp *pComps;
//extern int nComps;

//int my_upper, my_left, my_bottom, my_right;
/***********************************************************/




Bool32 MyFiltrateOr (int32_t upper, int32_t left, int32_t w, int32_t h)
{
	if((upper<filter_rc.upper)&&(left<filter_rc.left)&&
	    (upper+h>filter_rc.bottom)&&(left+w>filter_rc.right)) return FALSE;
	if((upper>=filter_rc.bottom)||(left>=filter_rc.right)||
	    (upper+h<=filter_rc.upper)||(left+w<=filter_rc.left)) return FALSE;
	/*
	if(upper<my_bottom) return TRUE;
	if(left<my_right) return TRUE;
	if(upper+h>my_upper) return TRUE;
	if(left+w>my_left) return TRUE;
	*/

	return TRUE;
};


void DeleteRoot(ROOT * lpRoot)
{
	//ROOT* pRoot;
	int32_t nn;

	//for (pRoot = lpRoot; pRoot < pRoots + nRoots; pRoot++)
	//{
		//memcpy(pRoot,pRoot+1, sizeof(ROOT));
	//pRoot =
		nn = (lpRoot - roots_st.pRoots)/sizeof(ROOT);
		nn = roots_st.nRoots - nn-100;
		//nn = nn/2;
		nn = (roots_st.pRoots+roots_st.nRoots)-lpRoot-1;
		memmove(lpRoot,lpRoot+1, nn*sizeof(ROOT));
	//}

	roots_st.nRoots --;
}

Bool32 DeleteRootsFromPictures (void)
{
	CPAGE_page		pPage;
	CPAGE_block h = NULL;
	POLY_ block;
//	int i;
//	CCOM_comp comp;
	ROOT * pRoot;

	pPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage( ));

	for(h = CPAGE_GetBlockFirst(pPage,TYPE_IMAGE);
	h!=NULL;
	h = CPAGE_GetBlockNext(pPage,h,TYPE_IMAGE))
	{
		CPAGE_GetBlockData(pPage,h,TYPE_IMAGE, &block, sizeof(block));
		for (pRoot = roots_st.pRoots; pRoot < roots_st.pRoots + roots_st.nRoots; pRoot++)
		{
			filter_rc.left   =  block.com.Vertex[0].x;
			filter_rc.right  =  block.com.Vertex[1].x;
			filter_rc.upper  =  block.com.Vertex[1].y;
			filter_rc.bottom =  block.com.Vertex[2].y;
			//if(MyFiltrateIn(pRoot -> yRow, pRoot -> xColumn, pRoot -> nWidth, pRoot -> nHeight ))
			if(MyFiltrateOr(pRoot -> yRow, pRoot -> xColumn, pRoot -> nWidth, pRoot -> nHeight ))
			{
				DeleteRoot(pRoot);
				pRoot--;
			}
		}
	}

	return TRUE;
}

