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

#ifndef __CLINE_H
#define __CLINE_H

#include "clinedefs.h"
#include "globus.h"

#ifdef __CLINE__
#define CLINE_FUNC  FUN_EXPO__
#else
#define CLINE_FUNC  FUN_IMPO__
#endif


CLINE_FUNC Bool CLINE_Init(int HeightCode, Handle parent);
CLINE_FUNC Bool CLINE_Done();
CLINE_FUNC int  CLINE_GetReturnCode();
CLINE_FUNC char * CLINE_GetReturnString(int error);
CLINE_FUNC Bool CLINE_SetImportData(int, void*);
/////////////////////////////////////////////////////////////

typedef enum {
	CLINE_FNCLINE_Reset = 1,
	CLINE_FNCLINE_CreateContainer,
	CLINE_FNCLINE_DeleteContainer,
	CLINE_FNCLINE_GetFirstContainer,
	CLINE_FNCLINE_GetNextContainer,
	CLINE_FNCLINE_GetMainContainer,
	CLINE_FNCLINE_CleanContainer,
	CLINE_FNCLINE_GetLineCount,
	CLINE_FNCLINE_GetFirstLine,
	CLINE_FNCLINE_GetNextLine,
	CLINE_FNCLINE_AddNewLine,
	CLINE_FNCLINE_DelLine,
	CLINE_FNCLINE_DelAllLines,
	CLINE_FNCLINE_GetLineData,
	CLINE_FNCLINE_SetLineData,
	CLINE_FNCLINE_GetEventCount,
	CLINE_FNCLINE_GetFirstEvent,
	CLINE_FNCLINE_GetNextEvent,
	CLINE_FNCLINE_AddNewEvent,
	CLINE_FNCLINE_DelEvent,
	CLINE_FNCLINE_DelAllEvents,
	CLINE_FNCLINE_GetEventData,
	CLINE_FNCLINE_SetEventData,
	CLINE_FNCLINE_GetCutPointCount,
	CLINE_FNCLINE_GetFirstCutPoint,
	CLINE_FNCLINE_GetNextCutPoint,
	CLINE_FNCLINE_AddNewCutPoint,
	CLINE_FNCLINE_DelCutPoint,
	CLINE_FNCLINE_DelAllCutPoints,
	CLINE_FNCLINE_GetCutPointData,
	CLINE_FNCLINE_SetCutPointData,
	CLINE_FNCLINE_GetCompCount,
	CLINE_FNCLINE_GetFirstComp,
	CLINE_FNCLINE_GetNextComp,
	CLINE_FNCLINE_AddNewComp,
	CLINE_FNCLINE_DelComp,
	CLINE_FNCLINE_DelAllComps,
	CLINE_FNCLINE_GetCompData,
	CLINE_FNCLINE_SetCompData,
	CLINE_FNCLINE_GetEventInvCount,
	CLINE_FNCLINE_GetFirstEventInv,
	CLINE_FNCLINE_GetNextEventInv,
	CLINE_FNCLINE_AddNewEventInv,
	CLINE_FNCLINE_DelEventInv,
	CLINE_FNCLINE_DelAllEventInvs,
	CLINE_FNCLINE_GetEventInvData,
	CLINE_FNCLINE_SetEventInvData,
	CLINE_FNCLINE_GetCutPointInvCount,
	CLINE_FNCLINE_GetFirstCutPointInv,
	CLINE_FNCLINE_GetNextCutPointInv,
	CLINE_FNCLINE_AddNewCutPointInv,
	CLINE_FNCLINE_DelCutPointInv,
	CLINE_FNCLINE_DelAllCutPointInvs,
	CLINE_FNCLINE_GetCutPointInvData,
	CLINE_FNCLINE_SetCutPointInvData,
	CLINE_FNCLINE_CopyData
} CLINE_EXPORT_ENTRIES;

/*  Описание функций  */
#define DEC_FUN(a,b,c) typedef a (*FN##b)c; CLINE_FUNC a b c;

DEC_FUN(void, CLINE_Reset, (void))
DEC_FUN(CLINE_container, CLINE_CreateContainer, (Bool Main))
DEC_FUN(void, CLINE_DeleteContainer, (CLINE_container container))
DEC_FUN(CLINE_container, CLINE_GetFirstContainer, (void))
DEC_FUN(CLINE_container, CLINE_GetNextContainer, (CLINE_container container))
DEC_FUN(CLINE_container, CLINE_GetMainContainer, (void))
DEC_FUN(void, CLINE_CleanContainer, (CLINE_container container))
DEC_FUN(int, CLINE_GetLineCount, (CLINE_container container))
DEC_FUN(CLINE_line, CLINE_GetFirstLine, (CLINE_container container))
DEC_FUN(CLINE_line, CLINE_GetNextLine, (CLINE_line line_prev))
DEC_FUN(CLINE_line, CLINE_AddNewLine, (CLINE_container container))
DEC_FUN(void, CLINE_DelLine, (CLINE_container container,CLINE_line line))
DEC_FUN(void, CLINE_DelAllLines, (CLINE_container container))
DEC_FUN(CPDLine, CLINE_GetLineData, (CLINE_line line))
DEC_FUN(Bool32, CLINE_SetLineData, (CLINE_line line,CPDLine cpdata))
DEC_FUN(int, CLINE_GetEventCount, (CLINE_line line))
DEC_FUN(CLINE_event, CLINE_GetFirstEvent, (CLINE_line line))
DEC_FUN(CLINE_event, CLINE_GetNextEvent, (CLINE_event event))
DEC_FUN(CLINE_event, CLINE_AddNewEvent, (CLINE_line line))
DEC_FUN(void, CLINE_DelEvent, (CLINE_line line,CLINE_event event))
DEC_FUN(void, CLINE_DelAllEvents, (CLINE_line line))
DEC_FUN(CPDEvent, CLINE_GetEventData, (CLINE_event event))
DEC_FUN(Bool32, CLINE_SetEventData, (CLINE_event event,CPDEvent cpdata))

DEC_FUN(int, CLINE_GetCutPointCount, (CLINE_line line))
DEC_FUN(CLINE_cutpoint, CLINE_GetFirstCutPoint, (CLINE_line line))
DEC_FUN(CLINE_cutpoint, CLINE_GetNextCutPoint, (CLINE_cutpoint cupoint))
DEC_FUN(CLINE_cutpoint, CLINE_AddNewCutPoint, (CLINE_line line))
DEC_FUN(void, CLINE_DelCutPoint, (CLINE_line line,CLINE_cutpoint cupoint))
DEC_FUN(void, CLINE_DelAllCutPoints, (CLINE_line line))
DEC_FUN(CPDCutPoint, CLINE_GetCutPointData, (CLINE_cutpoint cupoint))
DEC_FUN(Bool32, CLINE_SetCutPointData, (CLINE_cutpoint cupoint,CPDCutPoint cpdata))

DEC_FUN(int, CLINE_GetCompCount, (CLINE_line line))
DEC_FUN(CLINE_comp, CLINE_GetFirstComp, (CLINE_line line))
DEC_FUN(CLINE_comp, CLINE_GetNextComp, (CLINE_comp comp))
DEC_FUN(CLINE_comp, CLINE_AddNewComp, (CLINE_line line))
DEC_FUN(void, CLINE_DelComp, (CLINE_line line,CLINE_comp comp))
DEC_FUN(void, CLINE_DelAllComps, (CLINE_line line))
DEC_FUN(CPDComponent, CLINE_GetCompData, (CLINE_comp comp))
DEC_FUN(Bool32, CLINE_SetCompData, (CLINE_comp comp,CPDComponent cpdata))

DEC_FUN(int, CLINE_GetEventInvCount, (CLINE_event event))
DEC_FUN(CLINE_interval, CLINE_GetFirstEventInv, (CLINE_event event))
DEC_FUN(CLINE_interval, CLINE_GetNextEventInv, (CLINE_interval inv))
DEC_FUN(CLINE_interval, CLINE_AddNewEventInv, (CLINE_event event))
DEC_FUN(void, CLINE_DelEventInv, (CLINE_event event,CLINE_interval inv))
DEC_FUN(void, CLINE_DelAllEventInvs, (CLINE_event event))
DEC_FUN(CPDInterval, CLINE_GetEventInvData, (CLINE_interval inv))
DEC_FUN(Bool32, CLINE_SetEventInvData, (CLINE_interval inv,CPDInterval cpdata))

DEC_FUN(int, CLINE_GetCutPointInvCount, (CLINE_cutpoint cupoint))
DEC_FUN(CLINE_interval, CLINE_GetFirstCutPointInv, (CLINE_cutpoint cupoint))
DEC_FUN(CLINE_interval, CLINE_GetNextCutPointInv, (CLINE_interval inv))
DEC_FUN(CLINE_interval, CLINE_AddNewCutPointInv, (CLINE_cutpoint cupoint))
DEC_FUN(void, CLINE_DelCutPointInv, (CLINE_cutpoint cupoint,CLINE_interval inv))
DEC_FUN(void, CLINE_DelAllCutPointInvs, (CLINE_cutpoint cupoint))
DEC_FUN(CPDInterval, CLINE_GetCutPointInvData, (CLINE_interval inv))
DEC_FUN(Bool32, CLINE_SetCutPointInvData, (CLINE_interval inv,CPDInterval cpdata))
DEC_FUN(Bool32, CLINE_MoveLine, (CLINE_container container_to, CLINE_container container_from, CLINE_line line))
DEC_FUN(Bool32, CLINE_CopyData, (void* to,const void* from,int size))

#undef DEC_FUN


#endif
