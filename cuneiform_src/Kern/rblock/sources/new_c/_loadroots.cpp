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


/*
# include "iolib.h"
# include "layout.h"
# include "extract.h"
# include "kernel.h"
# include "status.h"
# include "ccom.h"
# include "cpage.h" //Rom 08-02-99
# include "newfunc.h"
# include "exc.h"
# include "excdefs.h"
# include "polyblock.h"
# include "ctp.h" //Rom 08-02-99
# include "pic&table.h"
# include "rpic.h"
*/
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
int my_upper;
int my_left;
int my_bottom;
int my_right;
char tmp_str[200];
static uint32_t nComps;
static CCOM_handle exthCCOM;

// Picture candidates of the page (while the roots are read) and the boxes
// of the big letters RPIC found.
static std::vector<CCOM_comp> Pics;
static std::vector<RPIC_Comp_Rect> BigLetters;

// The page matrix cells; CellsPage is the view (NULL when freed).
static std::vector<uchar> CellsPageStorage;
static uchar *CellsPage = NULL;

void CellsPageFree (void)
{
	std::vector<uchar> ().swap (CellsPageStorage);
	CellsPage = NULL;
}
Bool32 NPFArbitr(CCOM_comp*,CCOM_comp*,Bool32);
int NPFGetBD(void);
#define NEGA   1<<14
#define VERTICA 1<<13
#define FROMDOWN 1<<12



# undef __LOAD_ROOTS_C__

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


	return TRUE;
}


Bool32 DeleteFromPics(uint32_t position)
{
	Pics.erase (Pics.begin () + position);
	return TRUE;
}


////////////////////////////////////////////////////////////////////////////////
Bool32 IsNotGoodComp (PAGEINFO	pInfo, CCOM_comp *comp)
{

	if ((comp->upper < pInfo.Height*0.1)||
		(comp->left < pInfo.Width*0.1)||
		(comp->upper + comp->h > pInfo.Height*0.9)||
		(comp->left + comp->w > pInfo.Width*0.9))
	{
		if ( (comp->h/comp->w > 6) || (comp->w/comp->h > 6)) return TRUE;
		//if (comp->scale < 2) return TRUE;
		if ((comp->h > pInfo.Height*0.95) || (comp->w > pInfo.Width*0.95)) return TRUE;
		if (comp->h*comp->w > pInfo.Height*pInfo.Width*0.6) return TRUE;
	}
	else
	{
		if ( (comp->h/comp->w > 10) || (comp->w/comp->h > 10)) return TRUE;
	}

	return FALSE;
}
////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////
Bool32 MyFiltrateIn (int32_t upper, int32_t left, int32_t w, int32_t h)
{
	if( (upper<=my_upper) ||
		(left<=my_left) ||
		(upper+h>=my_bottom) ||
		(left+w>=my_right) )
	{
		return FALSE;
	}

	return TRUE;
};
////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////
Bool32 PicturesSecondStage(CCOM_handle hCCOM,CPAGE_page hCPAGE)
{
	/************** final union all crossed and included pictures ******************/

	CCOM_comp common;
	POLY_	block;
	CPAGE_block h = NULL;

	uint32_t i,j;
	CCOM_comp pic;
	CCOM_comp * comp;
	uint16_t pLocalHystogram[MaxHeightOfLetter];
	uint32_t nLocalComps;
	uint32_t MaxLocal, nMaxLocal;
	uint32_t Result1, Result2;
    PAGEINFO info = {0};//Almi
	int PageWidth;//Almi

//NPF makros:
   int BOUND_DEFECT = NPFGetBD();


	/********/
	for(i=0; i<Pics.size (); i++)
	{
		Pics[i].nl = 0;
		pic = Pics[i];
		my_upper  = pic.upper;
		my_left   = pic.left;
		my_bottom = pic.upper + pic.h;
		my_right  = pic.left + pic.w;


		//Additional parameter - local distribution of heights
		//in case of local fragment with different (from main) height
		nLocalComps = 0;
		for(j=0;j<MaxHeightOfLetter;j++)
		{
			pLocalHystogram[j] = 0;
		}

		comp = CCOM_GetFirst(hCCOM, &MyFiltrateIn);
		while(comp)
		{
			if( (comp->h < MaxHeightOfLetter) && (comp->h > MinHeightOfLetter) )
			{
				pLocalHystogram[comp->h]++;
				nLocalComps++;
			}
			comp = CCOM_GetNext(comp, &MyFiltrateIn);
		}

		if (nLocalComps!=0)
		{
			MaxLocal = pLocalHystogram[0];
			for(j=0;j<MaxHeightOfLetter;j++)
			{
				if(pLocalHystogram [j] > MaxLocal)
				{
					MaxLocal = pLocalHystogram [j];
					nMaxLocal = j;
				}
			}

			Result1 = 0;
			Result2 = 0;
			sprintf(tmp_str, " %i Result1 (must be 0)\n", Result1);
			sprintf(tmp_str, " %i Result2 (must be 0)\n", Result2);
			sprintf(tmp_str, " %i (nComps)\n", nComps);

			comp = CCOM_GetFirst(hCCOM, &MyFiltrateIn);
			while(comp)
			{
				//sprintf(tmp_str, " %i  (comp)\n", comp);
				//LDPUMA_FPuts(hFile,tmp_str);
				if( (comp->h < MaxHeightOfLetter) && (comp->h > MinHeightOfLetter) )
				{

					sprintf(tmp_str, " %i  (comp->h)\n", comp->h);
					sprintf(tmp_str, " %i  (pBlockHystogram[comp->h])\n", pBlockHystogram[comp->h]);


					//Result1 += OVERALL*pBlockHystogram[comp->h];
					Result1 += pBlockHystogram[comp->h]/20+
						pBlockHystogram[comp->h-1]/20+pBlockHystogram[comp->h+1]/20;
					if(comp->h - nMaxLocal < DIFFERENCE1)
					{
						//Result2 += LOCAL*pLocalHystogram[comp->h];
						Result2 += pLocalHystogram[comp->h]+pLocalHystogram[comp->h-1]+pLocalHystogram[comp->h+1];
					}
				}
				comp = CCOM_GetNext(comp, &MyFiltrateIn);
			}

			//Result1 = Result1/nComps;
			//Result1 = Result1/10;
			Result1 = Result1/20;
			//Result2 = Result2/nLocalComps;
			//Result2 = Result2/20;
			Result2 = Result2/40;

			sprintf(tmp_str , " Picture %i (i)\n", i);
			sprintf(tmp_str, " %i (Result1)\n", Result1);
			sprintf(tmp_str, " %i (Result2)\n", Result2);

			if(Result1 + Result2 > CONDITION1)
			{
				DeleteFromPics(i);
				i--;
				continue;
			}
		}
	}

	/***********/
	/* Добавляем картинки, выделенные на первом шаге и производим
	   финальное объединение */
	/***********/
	for(h = CPAGE_GetBlockFirst(hCPAGE,TYPE_IMAGE);
	h!=NULL;
//	h = CPAGE_GetBlockNext(hCPAGE,h,TYPE_IMAGE)	Paul 02-04-2002
	)
	{
		CPAGE_block hNext = CPAGE_GetBlockNext(hCPAGE,h,TYPE_IMAGE);	 // Paul 02-04-2002
		CPAGE_GetBlockData(hCPAGE,h,TYPE_IMAGE, &block, sizeof(block));
		CPAGE_DeleteBlock(hCPAGE, h);
		h = hNext;												 // Paul 02-04-2002

		Pics.emplace_back ();
		comp = &Pics.back ();
		comp->upper = block.com.Vertex[0].y;
		comp->left  = block.com.Vertex[0].x;
		comp->w     = block.com.Vertex[1].x - block.com.Vertex[0].x;
		comp->h     = block.com.Vertex[2].y - block.com.Vertex[1].y;
		/* У comp нету поля флагов, поэтому используем nl */
		comp->nl	= block.com.Flags;
        if (block.orient == TYPE_DOWNUP) comp->nl |= FROMDOWN;

	}
	/***********/

	for (i=0; i<Pics.size (); i++)
	{
		for (j=0; j<Pics.size (); j++)
		{
			if(i==j)
				continue;
			if ( (Pics[i].upper  < Pics[j].upper+BOUND_DEFECT)&&
				 (Pics[i].left   < Pics[j].left+BOUND_DEFECT)&&
				 (Pics[i].left   + Pics[i].w+BOUND_DEFECT > Pics[j].left + Pics[j].w)&&
				 (Pics[i].upper  + Pics[i].h+BOUND_DEFECT > Pics[j].upper + Pics[j].h) )
			{
				if(NPFArbitr(&(Pics[j]),&(Pics[i]),0))
				{
				 DeleteFromPics (i);
				 j=0;
				}
				else
				{
				 //NPF find error
				 if(i>j)
					 i--;
				 //end NPF
				 DeleteFromPics (j);
				 j--;
				}
			}
			if(i==Pics.size ())
				break;
		}
	}


	for (i=0; i<Pics.size (); i++)
	{
		for (j=0; j<Pics.size (); j++)
		{
			if (i==j) continue;
			if ( (Pics[i].upper - VER_BOUND_SIZE < Pics[j].upper + Pics[j].h)&&
				 (Pics[i].left  - HOR_BOUND_SIZE < Pics[j].left  + Pics[j].w)&&
				 (Pics[i].left  + Pics[i].w + HOR_BOUND_SIZE > Pics[j].left)&&
				 (Pics[i].upper + Pics[i].h + VER_BOUND_SIZE > Pics[j].upper) )
			{
			   if(!(NPFArbitr(&(Pics[j]),&(Pics[i]),1))) {
				common = Pics[i];
				if (Pics[i].upper >= Pics[j].upper)
					common.upper = Pics[j].upper;
				if (Pics[i].left >= Pics[j].left)
					common.left = Pics[j].left;
				if (Pics[i].upper + Pics[i].h < Pics[j].upper + Pics[j].h)
					common.h = Pics[j].upper + Pics[j].h - Pics[i].upper;
				if (Pics[i].left  + Pics[i].w < Pics[j].left + Pics[j].w)
					common.w = Pics[j].left + Pics[j].w - Pics[i].left;
				common.h += Pics[i].upper - common.upper;
				common.w += Pics[i].left  - common.left;
				Pics[i] = common;
				DeleteFromPics (j);
				j=0;
				i=0;
			   }
			}
		}
	}

	/***********************************************************************************/


//	LastCheck( hCCOM, hCPAGE);

	sprintf(tmp_str, "  <4 Р %d %d %d \n", Pics.size (),0 ,0);

//Almi 12.07.00
    GetPageInfo(hCPAGE, &info);
    switch (info.Angle)
	{
		case 90 :
		case 270 :
			PageWidth = info.Height;
			break;
		default :
			PageWidth = info.Width;
	}
//End of Almi
	for(i=0;i<Pics.size () && bSearchPicture ;i++)
	{
		block.com.type = TYPE_TEXT;//Текст, Картинка, Таблица;
		block.com.number = 0;//порядковый номер
		block.com.Color = 0;
		block.com.count = 4;
		block.com.Flags = Pics[i].nl;
		block.com.Vertex[0].x = Pics[i].left;
		block.com.Vertex[0].y = Pics[i].upper;
		block.com.Vertex[1].x = Pics[i].left + Pics[i].w;
		block.com.Vertex[1].y = Pics[i].upper;
		block.com.Vertex[2].x = Pics[i].left + Pics[i].w;
		block.com.Vertex[2].y = Pics[i].upper + Pics[i].h;
		block.com.Vertex[3].x = Pics[i].left;
		block.com.Vertex[3].y = Pics[i].upper + Pics[i].h;
		block.alphabet = 0;
		if(Pics[i].nl&NEGA)
		{
			block.negative=TYPE_NEGATIVE;
			if(Pics[i].nl&VERTICA)
			{
                if (Pics[i].nl&FROMDOWN) block.orient = TYPE_DOWNUP;
                else block.orient = TYPE_UPDOWN;
            }
			else
				block.orient=TYPE_LEFTRIGHT;
		}
		else
		{
			block.negative=TYPE_POSITIVE;
		}

		sprintf(tmp_str, "  <4 О 1 %4d %4d %4d %4d %d \n",
			Pics[i].left, Pics[i].upper, Pics[i].left + Pics[i].w, Pics[i].upper, Pics[i].h);


	  CPAGE_CreateBlock(hCPAGE, TYPE_IMAGE,0,0,&block,sizeof(POLY_));
	}



	return TRUE;
}

Bool32 FillBigLetters (CCOM_handle hCCOM,CPAGE_page hCPAGE)
{
	CPAGE_type BlockType;
	CPAGE_block pBlock;
	RPIC_Comp_Rect CompRect; // типичный Rect16

	BlockType = CPAGE_GetInternalType("pic's to letters boxes");

	BigLetters.clear ();
	pBlock = CPAGE_GetBlockFirst(hCPAGE, BlockType);
	while(pBlock)
	{
		CPAGE_GetBlockData(hCPAGE, pBlock, BlockType, &CompRect, sizeof(CompRect));
		BigLetters.push_back (CompRect);

		pBlock = CPAGE_GetBlockNext(hCPAGE, pBlock, BlockType);
	}

	return TRUE;
}


Bool32 FillPicsInTables (CCOM_handle hCCOM,CPAGE_page hCPAGE)
{
	POLY_	block;
	CPAGE_block h = NULL;

	CCOM_comp * comp;

	for(h = CPAGE_GetBlockFirst(hCPAGE,POSSIBLE_PICTURES);
	h!=NULL;
	)
	{
		CPAGE_block hNext = CPAGE_GetBlockNext(hCPAGE,h,POSSIBLE_PICTURES);	 // Paul 02-04-2002
		CPAGE_GetBlockData(hCPAGE,h,POSSIBLE_PICTURES, &block, sizeof(block));
		CPAGE_DeleteBlock(hCPAGE, h);
		h = hNext;												 // Paul 02-04-2002

		Pics.emplace_back ();
		comp = &Pics.back ();
		comp->upper = block.com.Vertex[0].y;
		comp->left  = block.com.Vertex[0].x;
		comp->w     = block.com.Vertex[1].x - block.com.Vertex[0].x;
		comp->h     = block.com.Vertex[2].y - block.com.Vertex[1].y;
	}

	return TRUE;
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

Bool32 ReadRoots(CCOM_handle hCCOM, Bool32 BLOCKS)
{
	CCOM_comp * comp = NULL;
	CPAGE_page		pPage;
	PAGEINFO	pInfo;
	uint32_t i;

	exthCCOM = hCCOM;
    RootsFreeData ();
	roots_st.nRoots = 0;

	if (BLOCKS)
	{
		std::vector<CCOM_comp> ().swap (Pics);
	}

	pPage = CPAGE_GetHandlePage(CPAGE_GetCurrentPage( ));
	CPAGE_GetPageData( pPage, PT_PAGEINFO, (void*)&pInfo, sizeof(pInfo));

	FillBigLetters(hCCOM, pPage); // ну, hCCOM здесь ни при чем..
                             //и вообще непонятно, что он делает в этом вызове
	FillPicsInTables(hCCOM, pPage);



	if (BLOCKS)
	{
		CellsPageStorage.assign (PAGE_MATRIX_SIZE, PMC_NULL);
		CellsPage = CellsPageStorage.data ();
	}
	//**************************************

	for(i=0;i<MaxHeightOfLetter;i++)
	{
		pBlockHystogram[i] = 0; //uint16_t[]
	}


	comp = CCOM_GetFirst(hCCOM,NULL);
    while (comp)
    {
		i++;
		//if(bSearchPicture && !LDPUMA_Skip(hDebugCancelGreatComp) && comp->scale > 1)
		//if((comp->scale > 1)&&(comp->type!=CCOM_CH_LETTER))
		if((comp->h > MinHeightOfLetter) && (comp->h < MaxHeightOfLetter))
		{
			nComps++;
			pBlockHystogram[comp->h]++; // т.е., строим гистограмму высот
		}                             // компонент hCCOM


		if((comp->scale > 1)&&IsNotBigLetter(comp))
		{
			if (BLOCKS)  //Если мы находимся на этапе выделения фрагментов
			{
				//if(!SearchPicturesSecond(hCCOM,  BLOCKS, comp)) goto lNextComp;
				if(!IsNotGoodComp(pInfo, comp))
				{
					Pics.push_back (*comp); // составляем перечень картинок
				}
			}
			goto lNextComp;
		}

        AddRoot(comp, TRUE)
			;
	lNextComp:
			comp = CCOM_GetNext(comp,NULL);
    }


	//*********** Rom 08-02-99 *************
	if (BLOCKS)
	{
		sprintf(tmp_str, "  <4 П После снятия линий %d компонент \n", nComps);
		sprintf(tmp_str, "  <4 Р %d \n", i);

		PicturesSecondStage(hCCOM, pPage); // объединить все картинки (теоретически)

		DeleteRootsFromPictures();
	}

	std::vector<RPIC_Comp_Rect> ().swap (BigLetters);

	if (BLOCKS)
	{
		std::vector<CCOM_comp> ().swap (Pics);
	}
	//**************************************


    return (TRUE);

}

Bool AddRoot(CCOM_comp * comp, Bool32 FirstTime)
{
ROOT   RootRecord = {0};

        _ASSERT(comp);


		//***************Rom********************

		if ( (comp->h/comp->w > 20) || (comp->w/comp->h > 20))
			return FALSE;// Piter

		//**************************************

		//***************Rom********************

		//if ( ((comp->h <= 2) && (comp->w <= 3)) || ((comp->h <= 3) && (comp->w <= 2)) )
		//if ( (comp->h <= 3) && (comp->w <= 3) )
		if ( comp->h*comp->w < 6 )
			return FALSE;// Piter

		//**************************************

        RootRecord.bReached   = FALSE;
		RootRecord.pComp = comp;

		RootRecord.yRow = comp->upper;
        RootRecord.xColumn = comp->left;
		RootRecord.u1.pNext = NULL;
        RootRecord.nHeight = comp->h;
        RootRecord.nWidth = comp->w;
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



//STEPA_AM's code:
Bool32 NPFArbitr(CCOM_comp* in,CCOM_comp* big,Bool32 flag)
{


 switch(flag)
 {
  case 0:
	  if((in->nl)&NEGA)
	  {
		if((in->nl)&VERTICA)
		  return TRUE;
		else
		{
		  if(in->h<(big->h)/2)
			  return FALSE;
		  else
			  return TRUE;
		}
	  }
	  else
		  return FALSE;
	  break;
  case 1:
	  if( ((in->nl)&NEGA)||((big->nl)&NEGA) )
	  {
		  return TRUE;
	  }
	  else
		  return FALSE;
	  break;
 }
 return FALSE;
}

int NPFGetBD()
{
	return 10;
}
