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

/**********  Заголовок  **********/
/*  Автор      :  Александр Михайлов                                          */
/*  Редакция   :  06.09.00                                                    */
/*  Файл       :  'VL_Resid.CPP'                                              */
/*  Содержание :  Общие функции библиотеки "RVERLINE"                         */
/*  Назначение :  Стандартный диалог с другими библиотеками                   */
/*----------------------------------------------------------------------------*/

#include <stdio.h>
#include <string.h>
/*#include <windows.h>*/
/*  interface our  */
#include "rverline.h"
/*  interface my   */
#include "am_err.h"
#include "am_comm.h"
#include "vl_rule.h"
#include "compat_defs.h"
/*------------own objects-----------------------------------------------------*/
/* These two would be static, but they are accessed in vl_kern.cpp. */
thread_local uint16_t      gwHeightRC_rver = 0;      // Уникальный номер библиотеки в одном сеансе
thread_local uint16_t      gwLowRC_rver    = ER_ROUGH_NONE;      // Ошибки в работе библиотеки
thread_local static HANDLE      ghStorage  = NULL;   // Указатель на хранилище
thread_local static Handle RltVertix_VL; // корневая вершина отладки для верификации линий
/*------------extern functions------------------------------------------------*/
/*------------own functions---------------------------------------------------*/
void   SetReturnCode_rverline (uint16_t rc);
Bool WasInitRVERLINE ();
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
RVERLINE_FUNC(Bool32) RVERLINE_Init (uint16_t wHeightCode, HANDLE hStorage)
{
	uchar err8;
	Bool ret;
	if (gwHeightRC_rver!=0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_YET_INIT;
		gwLowRC_rver |= (uint16_t)err8;
		return FALSE;
	}
	if (wHeightCode==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_BAD_UNICAL_NUMBER;
		gwLowRC_rver |= (uint16_t)err8;
		return FALSE;
	}
	ret = AM_InitComm (wHeightCode);
	if (!ret)
	{
		err8 = (uchar)ER_ROUGH_NORMAL;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_FUNC_DPUMA;
		gwLowRC_rver |= (uint16_t)err8;
		return FALSE;
	}
	/*  регистрация корневых вершин отладки  */
	/*  построение деревьев корневых вершин отладки  */
	AM_MakeTreeRules_VerifLines (RltVertix_VL);
	/*  отметить важнейшие переменные  */
	ret = TRUE;
	if (!ret)
		return FALSE;
	gwHeightRC_rver = wHeightCode;
	gwLowRC_rver = ER_ROUGH_NONE;
	ghStorage  = hStorage;
	return TRUE;
}
/*----------------------------------------------------------------------------*/
RVERLINE_FUNC(Bool32) RVERLINE_Done()
{
	uchar err8;
	if (gwHeightRC_rver==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_NOT_INIT;
		gwLowRC_rver |= (uint16_t)err8;
		return FALSE;
	}
	gwHeightRC_rver = 0;
	gwLowRC_rver = ER_ROUGH_NONE;
	ghStorage  = NULL;
	CloseAllRes ();
	AM_DoneComm ();
	return TRUE;
}
/*----------------------------------------------------------------------------*/
RVERLINE_FUNC(uint32_t) RVERLINE_GetReturnCode()
{
	uchar  err8;
	uint32_t err32;
	if (gwHeightRC_rver==0)
	{
		err32 = (uint32_t)(0);
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_NOT_INIT;
		gwLowRC_rver |= (uint16_t)err8;
		err32 |= (uint32_t)gwLowRC_rver;
		return err32;
	}
	if (gwLowRC_rver==ER_ROUGH_NONE)
		return (uint32_t)(0);
	return (uint32_t)(gwHeightRC_rver<<16)|(gwLowRC_rver);
}
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
void SetReturnCode_rverline(uint16_t rc)
{
	gwLowRC_rver = rc;
}
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
Bool WasInitRVERLINE ()
{
	uchar err8;
	if (gwHeightRC_rver==0)
	{
		err8 = (uchar)ER_ROUGH_CALL_REFUSED;
		gwLowRC_rver = (uint16_t)(err8<<8);
		err8 = (uchar)ER_DETAIL_WAS_NOT_INIT;
		gwLowRC_rver |= (uint16_t)err8;
		return FALSE;
	}
	return TRUE;
}
/*----------------------------------------------------------------------------*/
