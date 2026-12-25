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
#include "dpuma.h"

extern LIST<CHLine>* pLCont;
extern CHLine* pMainCont;
extern int size_inv;
extern int size_event;
extern int size_cupoint;
extern int size_comp;
extern int size_line;
extern Handle MemStat;

CLINE_FUNC void CLINE_Reset() {
	if (!LDPUMA_Skip(MemStat) && LDPUMA_IsActive()) {
		FILE* f = fopen("clstat.res", "w");
		// objects reserved by each pool
		int inv = Pool<CInterval>::BlockCount() * Pool<CInterval>::BlockLength();
		int event = Pool<CEvent>::BlockCount() * Pool<CEvent>::BlockLength();
		int comp = Pool<CComponent>::BlockCount() * Pool<CComponent>::BlockLength();
		int cupoint = Pool<CCutPoint>::BlockCount() * Pool<CCutPoint>::BlockLength();
		int line = Pool<CLine>::BlockCount() * Pool<CLine>::BlockLength();
		int hline = Pool<CHLine>::BlockCount() * Pool<CHLine>::BlockLength();
		fprintf(f, "Interval -   %d\n", inv);
		fprintf(f, "Event    -   %d\n", event);
		fprintf(f, "Comp     -   %d\n", comp);
		fprintf(f, "Cupoint  -   %d\n", cupoint);
		fprintf(f, "Line     -   %d\n", line);
		fprintf(f, "HLine    -   %d\n", hline);
		fprintf(f, "All Mem  -   %d\n", (int) (inv * sizeof(CInterval)
				+ event * sizeof(CEvent) + comp * sizeof(CComponent)
				+ cupoint * sizeof(CCutPoint) + line * sizeof(CLine)
				+ hline * sizeof(CHLine)));
		fclose(f);
	}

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

CLINE_FUNC CLINE_container CLINE_GetFirstContainer() {
	return (pLCont->GetRoot());
}

CLINE_FUNC CLINE_container CLINE_GetNextContainer(CLINE_container container) {
	if (!container)
		return 0;
	CHLine* pcont = (container);
	// _ASSERT(IfExistContainer(pcont));
	return (pcont->next);
}

CLINE_FUNC CLINE_container CLINE_GetMainContainer() {
	return (pMainCont);
}

CLINE_FUNC void CLINE_CleanContainer(CLINE_container container) {
	CLINE_DelAllLines(container);
}

CLINE_FUNC int CLINE_GetLineCount(CLINE_container container) {
	if (!container)
		return 0;
	CHLine* phline = (container);
	// _ASSERT( IfExistContainer(phline) );
	return phline->m_line.m_count;
}

CLINE_FUNC Bool32 CLINE_MoveLine(CLINE_container container_to,
		CLINE_container container_from, CLINE_line line) {
	if (!container_from || !container_to || !line)
		return FALSE;

	CHLine* phline_from = (container_from);
	CHLine* phline_to = (container_to);
	CLine* pline = (line);

	if (!phline_from->m_line.Detach(pline))
		return FALSE;

	phline_to->m_line.Attach(pline);

	return TRUE;
}

CLINE_FUNC CLINE_line CLINE_GetFirstLine(CLINE_container container) {
	if (!container)
		return 0;
	CHLine* phline = (container);
	// _ASSERT( IfExistContainer(phline) );
	return (phline->m_line.GetRoot());
}

CLINE_FUNC CLINE_line CLINE_GetNextLine(CLINE_line prev_line)
{
	if(!prev_line)
	return 0;
	CLine* pline=(prev_line);
	// _ASSERT( IfExistLine(pline) );
	return ( pline->next );
}

CLINE_FUNC CLINE_line CLINE_AddNewLine(CLINE_container container)
{
	if(!container)
	return 0;
	CHLine* phline;
	phline=(container);
	// _ASSERT( IfExistContainer(phline) );
	CLine* pline=phline->m_line.Add();
	return (pline);
}

CLINE_FUNC void CLINE_DelLine(CLINE_container container,CLINE_line line)
{
	if(!container||!line)
	return;
	CHLine* phline=(container);
	// _ASSERT( IfExistContainer(phline) );
	CLine* pline=(line);
	phline->m_line.Del( pline );
}

CLINE_FUNC void CLINE_DelAllLines(CLINE_container container)
{
	if(!container)
	return;
	CHLine* phline=(container);
	// _ASSERT( IfExistContainer(phline) );
	phline->m_line.FastDel();
}

CLINE_FUNC CPDLine CLINE_GetLineData(CLINE_line line)
{
	if(!line)
	return NULL;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return (CPDLine)(&(pline->data));
}

CLINE_FUNC Bool32 CLINE_SetLineData(CLINE_line line,CPDLine cpdata)
{
	if(!line||!cpdata)
	return FALSE;
	CLine* pline=((line));
	/// _ASSERT( IfExistLine(pline) );
	return CopyData(cpdata,&(pline->data),size_line);
}

CLINE_FUNC int CLINE_GetEventCount(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return pline->m_event.m_count;
}

CLINE_FUNC CLINE_event CLINE_GetFirstEvent(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_event.GetRoot() );
}

CLINE_FUNC CLINE_event CLINE_GetNextEvent(CLINE_event event)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return ( pevent->next );
}

CLINE_FUNC CLINE_event CLINE_AddNewEvent(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	CLINE_event hevent=( pline->m_event.Add() );
	pline->data.n_event=pline->m_event.m_count;
	return hevent;
}

CLINE_FUNC void CLINE_DelEvent(CLINE_line line,CLINE_event event)
{
	if(!line||!event)
	return;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	CEvent* pevent=((event));
	pline->m_event.Del(pevent);
	pline->data.n_event=pline->m_event.m_count;
}

CLINE_FUNC void CLINE_DelAllEvents(CLINE_line line)
{
	if(!line)
	return;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	pline->m_event.FastDel();
	pline->data.n_event=pline->m_event.m_count;
}

CLINE_FUNC CPDEvent CLINE_GetEventData(CLINE_event event)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return (CPDEvent)(&(pevent->data));
}

CLINE_FUNC Bool32 CLINE_SetEventData(CLINE_event event,CPDEvent cpdata)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return CopyData(cpdata,&(pevent->data),size_event);
}

CLINE_FUNC int CLINE_GetCutPointCount(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return pline->m_cut_point.m_count;
}

CLINE_FUNC CLINE_cutpoint CLINE_GetFirstCutPoint(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_cut_point.GetRoot() );
}

CLINE_FUNC CLINE_cutpoint CLINE_GetNextCutPoint(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	return ( pcupoint->next );
}

CLINE_FUNC CLINE_cutpoint CLINE_AddNewCutPoint(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_cut_point.Add() );
}

CLINE_FUNC void CLINE_DelCutPoint(CLINE_line line,CLINE_cutpoint cupoint)
{
	if(!line||!cupoint)
	return;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	CCutPoint* pcupoint=((cupoint));
	pline->m_cut_point.Del(pcupoint);
}

CLINE_FUNC void CLINE_DelAllCutPoints(CLINE_line line)
{
	if(!line)
	return;
	CLine* pline=((line));
	/// _ASSERT( IfExistLine(pline) );
	pline->m_cut_point.FastDel();
}

CLINE_FUNC CPDCutPoint CLINE_GetCutPointData(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	return (CPDCutPoint)(&(pcupoint->data));
}

CLINE_FUNC Bool32 CLINE_SetCutPointData(CLINE_cutpoint cupoint,CPDCutPoint cpdata)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	return CopyData(cpdata,&(pcupoint->data),size_cupoint);
}

CLINE_FUNC int CLINE_GetCompCount(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return pline->m_comp.m_count;
}

CLINE_FUNC CLINE_comp CLINE_GetFirstComp(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_comp.GetRoot() );
}

CLINE_FUNC CLINE_comp CLINE_GetNextComp(CLINE_comp comp)
{
	if(!comp)
	return 0;
	CComponent* pcomp=((comp));
	/// _ASSERT( IfExistComp(pcomp) );
	return ( pcomp->next );
}

CLINE_FUNC CLINE_comp CLINE_AddNewComp(CLINE_line line)
{
	if(!line)
	return 0;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	return ( pline->m_comp.Add() );
}

CLINE_FUNC void CLINE_DelComp(CLINE_line line,CLINE_comp comp)
{
	if(!line||!comp)
	return;
	CLine* pline=((line));
	// _ASSERT( IfExistLine(pline) );
	CComponent* pcomp=((comp));
	pline->m_comp.Del(pcomp);
}

CLINE_FUNC void CLINE_DelAllComps(CLINE_line line)
{
	if(!line)
	return;
	CLine* pline=((line));
	/// _ASSERT( IfExistLine(pline) );
	pline->m_comp.FastDel();
}

CLINE_FUNC CPDComponent CLINE_GetCompData(CLINE_comp comp)
{
	if(!comp)
	return 0;
	CComponent* pcomp=((comp));
	// _ASSERT( IfExistComp(pcomp) );
	return (CPDComponent)(&(pcomp->data));
}

CLINE_FUNC Bool32 CLINE_SetCompData(CLINE_comp comp,CPDComponent cpdata)
{
	if(!comp)
	return 0;
	CComponent* pcomp=((comp));
	// _ASSERT( IfExistComp(pcomp) );
	return CopyData(cpdata,&(pcomp->data),size_comp);
}

CLINE_FUNC int CLINE_GetEventInvCount(CLINE_event event)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistLine(pline) );
	return pevent->m_interval.m_count;
}

CLINE_FUNC CLINE_interval CLINE_GetFirstEventInv(CLINE_event event)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return ( pevent->m_interval.GetRoot() );
}

CLINE_FUNC CLINE_interval CLINE_GetNextEventInv(CLINE_interval inv)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	// _ASSERT( IfExistEventInv(pinv) );
	return ( pinv->next );
}

CLINE_FUNC CLINE_interval CLINE_AddNewEventInv(CLINE_event event)
{
	if(!event)
	return 0;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	return ( pevent->m_interval.Add() );
}

CLINE_FUNC void CLINE_DelEventInv(CLINE_event event,CLINE_interval inv)
{
	if(!event||!inv)
	return;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	CInterval* pinv=((inv));
	pevent->m_interval.Del(pinv);
}

CLINE_FUNC void CLINE_DelAllEventInvs(CLINE_event event)
{
	if(!event)
	return;
	CEvent* pevent=((event));
	// _ASSERT( IfExistEvent(pevent) );
	pevent->m_interval.FastDel();
}

CLINE_FUNC CPDInterval CLINE_GetEventInvData(CLINE_interval inv)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	// _ASSERT( IfExistEventInv(pinv) );
	return (CPDInterval)(&(pinv->data));
}

CLINE_FUNC Bool32 CLINE_SetEventInvData(CLINE_interval inv,CPDInterval cpdata)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	// _ASSERT( IfExistEventInv(pinv) );
	return CopyData(cpdata,&(pinv->data),size_inv);
}

CLINE_FUNC int CLINE_GetCutPointInvCount(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistLine(pline) );
	return pcupoint->m_interval.m_count;
}

CLINE_FUNC CLINE_interval CLINE_GetFirstCutPointInv(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	return ( pcupoint->m_interval.GetRoot() );
}

CLINE_FUNC CLINE_interval CLINE_GetNextCutPointInv(CLINE_interval inv)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	/// _ASSERT( IfExistCutPointInv(pinv) );
	return ( pinv->next );
}

CLINE_FUNC CLINE_interval CLINE_AddNewCutPointInv(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return 0;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	return ( pcupoint->m_interval.Add() );
}

CLINE_FUNC void CLINE_DelCutPointInv(CLINE_cutpoint cupoint,CLINE_interval inv)
{
	if(!cupoint||!inv)
	return;
	CCutPoint* pcupoint=((cupoint));
	// _ASSERT( IfExistCutPoint(pcupoint) );
	CInterval* pinv=((inv));
	pcupoint->m_interval.Del(pinv);
}

CLINE_FUNC void CLINE_DelAllCutPointInvs(CLINE_cutpoint cupoint)
{
	if(!cupoint)
	return;
	CCutPoint* pcupoint=((cupoint));
	/// _ASSERT( IfExistCutPoint(pcupoint) );
	pcupoint->m_interval.FastDel();
}

CLINE_FUNC CPDInterval CLINE_GetCutPointInvData(CLINE_interval inv)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	// _ASSERT( IfExistCutPointInv(pinv) );
	return (CPDInterval)(&(pinv->data));
}

CLINE_FUNC Bool32 CLINE_SetCutPointInvData(CLINE_interval inv,CPDInterval cpdata)
{
	if(!inv)
	return 0;
	CInterval* pinv=((inv));
	// _ASSERT( IfExistCutPointInv(pinv) );
	return CopyData(cpdata,&(pinv->data),size_inv);
}

CLINE_FUNC Bool32 CLINE_CopyData(void* to,const void* from,int size)
{
	return CopyData(from,to,size);
}
