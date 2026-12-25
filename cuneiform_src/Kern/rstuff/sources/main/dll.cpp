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

/**********  Заголовок  *******************************************************/
/*  Автор,                                                                    */
/*  комментарии                                                               */
/*  и далнейшая                                                               */
/*  правка     :  Алексей Коноплев                                            */
/*  Редакция   :  08.06.00                                                    */
/*  Файл       :  'dll.cpp'                                                   */
/*  Содержание :  Интерфейс библиотеки                                        */
/*  Назначение :                                                              */
/*----------------------------------------------------------------------------*/

/*#include <windows.h>*/
#include "resource.h"
#include "rstuff.h"
#include "rsfunc.h"
#include "rsmemory.h"
#include "pumadef.h"
#include "smetric.h"

#include "rline.h"

#define __RSTUFF_CPP__
#include "rsglobaldata.h"
#undef __RSTUFF_CPP__

#include "compat_defs.h"
//////////////////////////////////////////////////////////////////GLOBAL VARIABLES
struct tagRC16
{
	uint16_t        gwLowRC;
	uint16_t        gwHeightRC;
};
union  RCode
{
	tagRC16           RC16;
	uint32_t            gwRC;
};

static RCode  RC = {0};
static uint16_t wHighErrCode=0;

#define RESULT 2

Bool32 gbRSLT = FALSE;

/////////////////////////////////////////////////////////////////////////////////////////
static Handle            ghInst =  NULL;
//Handle hUseCLine;

Handle hWndTurn=NULL;

int KVO=1;
int move;

#undef APIENRTY
#define APIENTRY

extern uchar* Buffer;
extern uchar* WorkMem;
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_Init(uint16_t wHeightCode,Handle hStorage)
{

    Bool32 rc = TRUE;

	wHighErrCode = wHeightCode;

//	Buffer=NULL;
//	Buffer=(uchar*)RSTUFFAlloc(BufferSize*sizeof(uchar));
//	if(!Buffer)
//		return FALSE;
//	WorkMem=(uchar*)RSTUFFAlloc(WorkMemSize*sizeof(uchar));
//	if(!WorkMem)
//		return FALSE;

	gLTInfo = (LinesTotalInfo*)RSTUFFAlloc(sizeof(LinesTotalInfo));

   	if(!SMetric_Init (wHeightCode, hStorage))
	{
		return FALSE;
	}

/*    if (!SLINEDOT_Init(PUMA_MODULE_SLINEDOT, hStorage))
    {
        //        SetReturnCode_rstuff(SLINEDOT_GetReturnCode());
        return FALSE;
    }*/

    rc = RLINE_Init(PUMA_MODULE_RLINE, hStorage);

    if(!rc)
    {
//        SetReturnCode_rstuff(RLINE_GetReturnCode());
        return FALSE;
	}

    if (rc == RESULT)
        gbRSLT = TRUE;

	DebugInit();

	return rc;
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32)RSTUFF_Done()
{
	if ( gLTInfo )
		RSTUFFFree(gLTInfo);
//	if ( Buffer )
//		RSTUFFFree(Buffer);
//	if ( WorkMem )
//		RSTUFFFree(WorkMem);

	if (!SMetric_Done())
	{
		return FALSE;
	}

/*    if (!SLINEDOT_Done())
    {
        return FALSE;
	}*/



	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32)RSTUFF_Reset()
{
	SetReturnCode_rstuff((uint16_t)0);
	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(uint32_t) RSTUFF_GetReturnCode()
{
	return RC.gwRC;
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(char *) RSTUFF_GetReturnString(uint32_t dwError)
{
	uint16_t rc = (uint16_t)(dwError & 0xFFFF);
	static char szBuffer[512];

	if( dwError >> 16 != RC.RC16.gwHeightRC)
		RC.RC16.gwLowRC = IDS_RSTUFF_ERR_NOTIMPLEMENT;

	if( rc >= IDS_RSTUFF_ERR_NO )
		LoadString((HINSTANCE)ghInst,rc,(char *)szBuffer,sizeof(szBuffer));
	else
		return NULL;

	return szBuffer;
}
//////////////////////////////////////////////////////////////////////////////////
//
#define CASE_FUNCTION(a)	case RSTUFF_FN_##a:	*(FNRSTUFF##a *)pData = RSTUFF_##a; break
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_SetImportData(uint32_t dwType, void * pData)
{
	Bool rc = FALSE;
	RC.gwRC = 0;

	switch(dwType)
	{
	case RSTUFF_FN_SetProgresspoints:
		rc = SetCBProgressPoints( pData );
		break;
//	case RSTUFF_FN_SetProgressStart:
//		pProgressStart = pData;
//		rc = TRUE;
//		break;
//	case RSTUFF_FN_SetProgressStep:
//		pProgressStep = pData;
//		rc = TRUE;
//		break;
//	case RSTUFF_FN_SetProgressFinish:
//		pProgressFinish = pData;
//		rc = TRUE;
//		break;
//	case RSTUFF_FN_SetInitPRGTIME:
//		pInitPRGTIME = pData;
//		rc = TRUE;
//		break;
	default:
		SetReturnCode_rstuff((uint16_t)IDS_RSTUFF_ERR_NOTIMPLEMENT);
		rc = FALSE;
	}

	return rc;
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSBinarise( void )
{
	SetReturnCode_rstuff((uint16_t)0);

	return Binarise();
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSNormalise( PRSPreProcessImage Image,void* vBuff,int Size,void* vWork,int SizeWork )
{
	SetReturnCode_rstuff((uint16_t)0);
	SetMainBuff(vBuff,Size);
	SetWorkBuff(vWork,SizeWork);
	Bool32 rc=Normalise( Image );
	ReSetMem();
	return rc;

}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSNormVerify( PRSPreProcessImage Image )
{
	SetReturnCode_rstuff((uint16_t)0);

	return VerifyN( Image );
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSNormRemoveLines( PRSPreProcessImage Image )
{
	SetReturnCode_rstuff((uint16_t)0);

	return KillLinesN( Image );
}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSLayout( PRSPreProcessImage Image )
{
	SetReturnCode_rstuff((uint16_t)0);

	return Layout(Image);
}
//////////////////////////////////////////////////////////////////////////////////
//
void SetReturnCode_rstuff(uint16_t rc)
{
	if (rc==0)
		RC.gwRC=0;
	else
	{
		RC.RC16.gwLowRC = rc;
		RC.RC16.gwHeightRC = wHighErrCode;
	}
}
//////////////////////////////////////////////////////////////////////////////////
//
void SetReturnCode_rstuff(uint32_t rc)
{
	RC.gwRC=rc;
//	uint16_t low = (uint16_t)(rc &  0xFFFF);
//	uint16_t hei = (uint16_t)(rc >> 16);
//	if(low > 0 && low != IDS_RSTUFF_ERR_NO)
//		LDPUMA_Console("%s\n",GetModulesString(gwRC));
//
//	if(gwRC == nDebugReturnCode &&
//		nDebugReturnCode)
//			LDPUMA_Stop();
}

void DebugInit (void)
{
	hWndTurn=NULL;











//	LDPUMA_Registry(&InsideKill,"Удаление линий Алика" ,MainDebug);
//	LDPUMA_RegistryHelp(InsideKill,"Разрешить удаление линий Алика",FALSE);


//    LDPUMA_RegVariable(OrtMove,"Сдвиг",&move,"int");

//	LDPUMA_Registry (&hUseCLine,"Работа с контейнером линий",NULL);

/*-Andrey: moved to RNORM
//-----------------------
	LDPUMA_Registry(&hDebugAutoTemplate,"Автоматическое ограничение области распознавания.",hMainTime);
	LDPUMA_RegistryHelp(hDebugAutoTemplate,"Автоматическое ограничение области распознавания.",FALSE);
	LDPUMA_Registry(&hAutoTemplate1,"Подробнее.",hDebugAutoTemplate);
	LDPUMA_Registry(&hAutoTemplateWrite,"Отписать в файл.",hDebugAutoTemplate);
	LDPUMA_RegistryHelp(hAutoTemplateWrite,"Отписать в файл.",FALSE);
	LDPUMA_Registry(&hAutoTemplateBC,"Большие компоненты.",hDebugAutoTemplate);
	LDPUMA_RegistryHelp(hAutoTemplateBC,"Большие компоненты.",FALSE);
	LDPUMA_Registry(&hAutoTemplateBCShow,"Прорисовка больших компонент.",hDebugAutoTemplate);
	LDPUMA_RegistryHelp(hAutoTemplateBCShow,"Прорисовка больших компонент.",FALSE);
	LDPUMA_Registry(&hAutoTemplateMar,"Поля.",hDebugAutoTemplate);
	LDPUMA_RegistryHelp(hAutoTemplateMar,"Поля.",FALSE);
-*/

}
//////////////////////////////////////////////////////////////////////////////////
//
RSTUFF_FUNC(Bool32) RSTUFF_RSSetSpecPrj( uchar NoSpecPrj)
{
	db_spec_prj = NoSpecPrj;

	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////

//end of file
