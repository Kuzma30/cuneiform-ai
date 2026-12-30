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

/**********  Title  **********/
/*  Support    :  Alexander Mikhailov                                        */
/*  Last Edit  :  04.02.01                                                   */
/*  Source     :  'FT_Resid.CPP'                                             */
/*  Means      :  Common Functions of "SMetric"                              */
/*  Aim        :  Standard Dialogue with Other Libraries                     */
/*---------------------------------------------------------------------------*/
#define __SMetric__

#include <stdio.h>
#include <string.h>
/*#include <windows.h>*/
/*  interface our  */
#include "smetric.h"
/*  interface my   */
#include "un_err.h"
#include "skewtrip.h"
#include "compat_defs.h"
/*------------own objects----------------------------------------------------*/
thread_local static uint16_t      gwHeightRC = 0;      // Уникальный номер библиотеки в одном сеансе
thread_local static uint16_t      gwLowRC    = ER_ROUGH_NONE;      // Ошибки в работе библиотеки
thread_local static HANDLE      ghStorage  = NULL;   // Указатель на хранилище
/*------------own functions--------------------------------------------------*/
/*------------extern functions------------------------------------------------*/
Bool AM_InitComm (uint16_t wRltOwnCode);
void AM_DoneComm ();
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
SMetric_FUNC(Bool32) SMetric_Init (uint16_t wHeightCode, HANDLE hStorage)
{
	uchar err8;
	Bool ret;
	if (gwHeightRC!=0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_YET_INIT;
		gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	if (wHeightCode==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_BAD_UNICAL_NUMBER;
		gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	ret = AM_InitComm (wHeightCode);
	if (!ret)
	{
		err8 = (uchar)ER_ROUGH_NORMAL;
		gwLowRC = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_FUNC_DPUMA;
		gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	gwHeightRC = wHeightCode;
	gwLowRC = ER_ROUGH_NONE;
	ghStorage  = hStorage;
	return TRUE;
}
/*---------------------------------------------------------------------------*/
SMetric_FUNC(Bool32) SMetric_Done()
{
	uchar err8;
	if (gwHeightRC==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_NOT_INIT;
		gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	gwHeightRC = 0;
	gwLowRC = ER_ROUGH_NONE;
	ghStorage  = NULL;
	AM_DoneComm ();
	return TRUE;
}
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
SMetric_FUNC(Bool32) SMetric_SetImportData(uint32_t dwType, void *pData)
{
	uchar err8;
	if (gwHeightRC==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_NOT_INIT;
		gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	switch (dwType)
	{
/**		case SMetric_DTSMetric_RegimeOfVerifyLines :
			if (pData!=NULL)
				memcpy (&MainRegime, pData, sizeof (Regime_VerifyLines));
			else
				memset (&MainRegime, 0, sizeof (Regime_VerifyLines));
			break;**/
		case SMetric_ResolX:
			SMetric_SetResolX(reinterpret_cast<intptr_t>(pData));
			break;
		case SMetric_ResolY:
			SMetric_SetResolY(reinterpret_cast<intptr_t>(pData));
			break;
		case 1 :
		default :
			err8 = (uchar)ER_ROUGH_CALL_REFUSED;
			gwLowRC = (uint16_t)(err8<<8);
			err8 = (uchar)ER_DETAIL_BAD_PARAMETRS;
			gwLowRC |= (uint16_t)err8;
		return FALSE;
	}
	return TRUE;
}
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
