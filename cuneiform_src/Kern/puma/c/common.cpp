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

#include <stdio.h>
#include <string.h>

#include "mpuma.h"
#include "ccom.h"
#include "cstr.h"

thread_local static uint32_t g_flgUpdate = 0;
thread_local static PRGTIME g_PrgTime;

void ClearAll( void )
{
	PAGEINFO           PInfo = {0};
//
// Сохраним последенне состояние и очистим контейнер
//
	if(puma_pg.hEdPage)
	{
		CED_DeletePage(puma_pg.hEdPage);
		puma_pg.hEdPage = NULL;
	}

	if(puma_pg.hCPAGE)
		GetPageInfo(puma_pg.hCPAGE,&PInfo);

    CSTR_DeleteAll();
	CPAGE_DeleteAll(); puma_pg.hCPAGE = CreateEmptyPage();

	strcpy((char*)PInfo.szImageName, PUMA_IMAGE_USER);
	PInfo.Incline2048 = 0;
	PInfo.Angle = 0;
	PInfo.Images=IMAGE_USER;
	SetPageInfo(puma_pg.hCPAGE,PInfo);

	CCOM_DeleteAll();  puma_pg.hCCOM = NULL;
	CIMAGE_DeleteImage((puchar)PUMA_IMAGE_BINARIZE );
	CIMAGE_DeleteImage((puchar)PUMA_IMAGE_DELLINE	);
//  Повернутое изображение ( PUMA_IMAGE_ROTATE) удалять нельзя, как и исходное,
//  поскольку оно отображается в интерфейсе. Его нужно удалять
//  либо при получении нового довернутого изображения, либо при
//  закрытии файла
	CIMAGE_DeleteImage((puchar)PUMA_IMAGE_TURN		);
	/*
	if(hCPAGE && CPAGE_GetCountBlock(hCPAGE))
	{
		CPAGE_BackUp(hCPAGE);
		CPAGE_block hBlock = CPAGE_GetBlockFirst(hCPAGE,0);
		while(hBlock)
		{
			CPAGE_DeleteBlock(hCPAGE,hBlock);
			hBlock = CPAGE_GetBlockNext(hCPAGE,hBlock,0);
		}
	}
	*/
}
///////////////////////////////////////////////////////
// Функции прогресс индикатора
Bool32 rexcProgressStep  (uint32_t step)
{
	return ProgressStep(2,NULL,step);
}
///////////////////////////////////////////////////////
Bool32  ExtractComponents( Bool32 bIsRotate, CCOM_handle * prev_ccom, puchar name)
{
	Bool32 rc = TRUE;
	ExcControl      exc = {0};

    if(prev_ccom)
    {
        *prev_ccom = puma_pg.hCCOM ? puma_pg.hCCOM: NULL;
        puma_pg.hCCOM=NULL;
    }
    else
    {
        CCOM_DeleteContainer(puma_pg.hCCOM);
        puma_pg.hCCOM=NULL;
    }

	if(!REXC_SetImportData(REXC_ProgressStep, (void*)rexcProgressStep))
	{
		SetReturnCode_puma(REXC_GetReturnCode());
		return FALSE;
	}

	// будет распознавания эвентами
	exc.Control  = Ex_ExtraComp|/*Ex_EvnRecog|*/Ex_Picture;
    //exc.Control |= Ex_NetRecog;

	//Andrey: orientation is obtained from new library RNORM
    //exc.Control |= ( bIsRotate ? Ex_Orient : 0 );
    if( puma_opt.nPictures )
        exc.Control |= Ex_PictureLarge;
/*
	if(rc && !REXC_SetEVNProperties(exc, GetModulePath(),(uchar)gnLanguage) )
	{ // инициализировать распознавание по эвентам и задать алфавит
		SetReturnCode_puma(REXC_GetReturnCode());
		rc = FALSE;
	}
	else
*/
	{
		uchar w8 = (uchar)puma_opt.bDotMatrix;
			REXC_SetImportData(REXC_Word8_Matrix,&w8);

		w8 = (uchar)puma_opt.bFax100;
			REXC_SetImportData(REXC_Word8_Fax1x2,&w8);
	}
/*
	if(rc && !REXCExtraDIB( exc, lpdata,0,0,0,0) ) // поиск компонент в DIB-e
*/
    CIMAGEIMAGECALLBACK clbk;
    if(rc && !CIMAGE_GetCallbackImage(name, &clbk))
    {
		SetReturnCode_puma(CIMAGE_GetReturnCode());
        rc = FALSE;
    }
    if( rc && !REXCExtracomp3CB(exc, // поиск компонент by 3CallBacks
        (TImageOpen)clbk.CIMAGE_ImageOpen,
        (TImageClose)clbk.CIMAGE_ImageClose,
        (TImageRead)clbk.CIMAGE_ImageRead)
        )
		{
		SetReturnCode_puma(REXC_GetReturnCode());
		rc = FALSE;
		}

	if(rc)
	{
		puma_pg.hCCOM = REXCGetContainer();
		if(puma_pg.hCCOM==0)
		{
			SetReturnCode_puma(REXC_GetReturnCode());
			rc = FALSE;
		}

	}
	if(rc)
	{
		puma_pg.hCCOM = REXCGetContainer();
		if(puma_pg.hCCOM==0)
		{
			SetReturnCode_puma(REXC_GetReturnCode());
			rc = FALSE;
		}
	}
	if(rc)
		SetUpdate(FLG_UPDATE_NO,FLG_UPDATE_CCOM);
	return rc ;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
// Будет перенесено в RSource.dll
/////////////////////////////////////////////////////////////////////////////////////////////////////
// будет перенесено в RSource.dll
/////////////////////////////////////////////////////////////////////////////////////////////////////
// будет перенесено в RSource.dll
// авторство принадлежит AlMi
/////////////////////////////////////////////////////////////////////////////////////////////////////
// будет перенесено в RSource.dll

void SetOptionsToFRMT()
{
	RFRMT_SetImportData(RFRMT_Bool32_Bold,&puma_opt.bBold);
	RFRMT_SetImportData(RFRMT_Bool32_Italic,&puma_opt.bItalic);
	RFRMT_SetImportData(RFRMT_Bool32_Size,&puma_opt.bSize);
	RFRMT_SetImportData(RFRMT_Word32_Format,&puma_opt.nFormat);
	RFRMT_SetImportData(RFRMT_char_SerifName,puma_opt.pSerifName);
	RFRMT_SetImportData(RFRMT_char_SansSerifName,puma_opt.pSansSerifName);
	RFRMT_SetImportData(RFRMT_char_CourierName,puma_opt.pCourierName);
	RFRMT_SetImportData(RFRMT_Word8_UnRecogSymbol,&puma_opt.nUnrecogChar);
	RFRMT_SetImportData(RFRMT_Word32_Language,&puma_opt.nLanguage);
}

////////////////////////////////////////////////////////////
void ProgressStart()
{
	if(progress_fn.Start)
		progress_fn.Start();
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
void ProgressFinish()
{
	if(progress_fn.Finish)
		progress_fn.Finish();
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 ProgressStep(uint32_t step,char*name,uint32_t percent)
{
	Bool32 rc = TRUE;
	thread_local static uint32_t old = 0;

	g_PrgTime.dwStep = step;
	g_PrgTime.name = name ? name : g_PrgTime.name;

	uint32_t perc = g_PrgTime.dwBeg + percent*(g_PrgTime.dwEnd - g_PrgTime.dwBeg)/100;
	rc = TRUE;
//	_ASSERT(perc>=old);
	if(progress_fn.Step)
		rc &= progress_fn.Step(step,g_PrgTime.name,perc);

	old = perc;
	return rc;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 ProgressStepLayout(uint32_t step,uint32_t percent)
{
	return ProgressStep(step, GetResourceString(IDS_PRG_OPEN), percent);
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 ProgressStepLines(uint32_t step,uint32_t percent)
{
	return ProgressStep(step, GetResourceString(IDS_REMOVELINE), percent);
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 ProgressStepTables(uint32_t step,uint32_t percent)
{
	return ProgressStep(step, GetResourceString(IDS_REMOVELINE), percent);
}
//////////////////////////////////////////////////////
Bool32 ProgressStepSearchTables(uint32_t step,uint32_t percent)
{
	return ProgressStep(step, GetResourceString(IDS_SEARCHTABLE), percent);
}
//////////////////////////////////////////////////////
Bool32 ProgressStepAutoLayout(uint32_t step,uint32_t percent)
{
	return ProgressStep(step, GetResourceString(IDS_AUTOLAYOUT), percent);
}

thread_local static uint32_t bInitPrgTime = 0;
void ResetPRGTIME()
{
	bInitPrgTime = 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32  DonePRGTIME()
{
	Bool32 rc = FALSE;
	if(	bInitPrgTime )
		bInitPrgTime--;
	if(!bInitPrgTime)
		rc = TRUE;
return rc;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32  InitPRGTIME()
{
	Bool32 rc = FALSE;
	if(!bInitPrgTime)
	{
		g_PrgTime.dwBeg  = 0;
		g_PrgTime.dwEnd  = 100;
		g_PrgTime.dwStep = 0;
		g_PrgTime.name   = "";
		rc = TRUE;
	}
	bInitPrgTime++;
	return rc;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
PRGTIME	 StorePRGTIME(uint32_t beg, uint32_t end)
{
	PRGTIME rc = g_PrgTime;

	uint32_t newBeg = g_PrgTime.dwBeg + (g_PrgTime.dwEnd - g_PrgTime.dwBeg)*beg/100;
	uint32_t newEnd = g_PrgTime.dwBeg + (g_PrgTime.dwEnd - g_PrgTime.dwBeg)*end/100;

	g_PrgTime.dwBeg = newBeg;
	g_PrgTime.dwEnd = newEnd;

return rc;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
void RestorePRGTIME(PRGTIME	prev)
{
	g_PrgTime  = prev;
}
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 IsUpdate(uint32_t flg)
{
	return (g_flgUpdate & flg) > 0;
}

void   SetUpdate(uint32_t flgAdd,uint32_t flgRemove)
{
	g_flgUpdate = (g_flgUpdate | flgAdd) & ~flgRemove;
}
