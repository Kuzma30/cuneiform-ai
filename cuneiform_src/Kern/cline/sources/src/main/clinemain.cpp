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
#include "clinefunc.h"

thread_local extern LIST<LineContainer>* pLCont;
thread_local extern LineContainer* pMainCont;
thread_local extern int size_inv;
thread_local extern int size_event;
thread_local extern int size_cupoint;
thread_local extern int size_line;

CLINE_FUNC void CLINE_Reset() {

	pLCont->FastDel();
	pMainCont = NULL;
}

CLINE_FUNC CLINE_container CLINE_CreateContainer(Bool Main) {
	if (Main) {
		pMainCont = pLCont->Add();
		return (pMainCont);
	}
	return (pLCont->Add());
}

CLINE_FUNC void CLINE_DeleteContainer(CLINE_container handle) {
	if (!handle)
		return;
	if (handle == (pMainCont))
		pMainCont = NULL;
	pLCont->Del((handle));
}



CLINE_FUNC CLINE_container CLINE_GetMainContainer() {
	return (pMainCont);
}


CLINE_FUNC int CLINE_GetLineCount(CLINE_container container) {
	if (!container)
		return 0;
	LineContainer* phline = (container);
	// _ASSERT( IfExistContainer(phline) );
	return phline->m_line.m_count;
}


CLINE_FUNC CLINE_line CLINE_GetFirstLine(CLINE_container container) {
	if (!container)
		return 0;
	LineContainer* phline = (container);
	// _ASSERT( IfExistContainer(phline) );
	return (phline->m_line.GetRoot());
}

CLINE_FUNC CLINE_line CLINE_GetNextLine(CLINE_line prev_line)
{
	if(!prev_line)
	return 0;
	RuledLine* pline=(prev_line);
	// _ASSERT( IfExistLine(pline) );
	return ( pline->next );
}

CLINE_FUNC CLINE_line CLINE_AddNewLine(CLINE_container container)
{
	if(!container)
	return 0;
	LineContainer* phline;
	phline=(container);
	// _ASSERT( IfExistContainer(phline) );
	RuledLine* pline=phline->m_line.Add();
	return (pline);
}



CLINE_FUNC CPDLine CLINE_GetLineData(CLINE_line line)
{
	if(!line)
	return NULL;
	RuledLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return (CPDLine)(&(pline->data));
}

CLINE_FUNC Bool32 CLINE_SetLineData(CLINE_line line,CPDLine cpdata)
{
	if(!line||!cpdata)
	return FALSE;
	RuledLine* pline=((line));
	/// _ASSERT( IfExistLine(pline) );
	return CopyData(cpdata,&(pline->data),size_line);
}


CLINE_FUNC CLINE_event CLINE_GetFirstEvent(CLINE_line line)
{
	if(!line)
	return 0;
	RuledLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_event.GetRoot() );
}

CLINE_FUNC CLINE_event CLINE_GetNextEvent(CLINE_event event)
{
	if(!event)
	return 0;
	LineEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return ( pevent->next );
}




CLINE_FUNC CPDEvent CLINE_GetEventData(CLINE_event event)
{
	if(!event)
	return 0;
	LineEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return (CPDEvent)(&(pevent->data));
}



















CLINE_FUNC CLINE_interval CLINE_GetFirstEventInv(CLINE_event event)
{
	if(!event)
	return 0;
	LineEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return ( pevent->m_interval.GetRoot() );
}

CLINE_FUNC CLINE_interval CLINE_GetNextEventInv(CLINE_interval inv)
{
	if(!inv)
	return 0;
	EventInterval* pinv=((inv));
	// _ASSERT( IfExistEventInv(pinv) );
	return ( pinv->next );
}




CLINE_FUNC CPDInterval CLINE_GetEventInvData(CLINE_interval inv)
{
	if(!inv)
	return 0;
	EventInterval* pinv=((inv));
	// _ASSERT( IfExistEventInv(pinv) );
	return (CPDInterval)(&(pinv->data));
}










CLINE_FUNC Bool32 CLINE_CopyData(void* to,const void* from,int size)
{
	return CopyData(from,to,size);
}
