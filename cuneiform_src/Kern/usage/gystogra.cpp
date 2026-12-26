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
/*  interface my        */
#include "gystogra.h"
/*  interface our util  */
#include "skew1024.h"
/*---------------------------------------------------------------------------*/
Bool MakeTopBotGysts (Rect16 *pRc, int nRc, int32_t Skew, int MaxSize,
				Un_GYST *pBegGt, Un_GYST *pEndGt)
{
	int MinBeg, MaxBeg, MinEnd, MaxEnd, i, End;
	long dy, ddy;
	int32_t x, yBeg, yEnd;
	int32_t SkewSquar;
	int *pBegSig, *pEndSig;
	if (nRc <= 0)	// no boxes: empty histograms, as one box at 0 would give
	{
		pBegGt->nElem = pEndGt->nElem = 0;
		pBegGt->Shift = pEndGt->Shift = 0;
		pBegGt->End = pEndGt->End = 0;
		pBegGt->Signal[0] = pEndGt->Signal[0] = 0;
		return TRUE;
	}
	SkewSquar = Skew*Skew;
	pBegGt->nElem = nRc;
	pEndGt->nElem = nRc;
	pBegSig = pBegGt->Signal;
	pEndSig = pEndGt->Signal;
	/*  Предельные значения проекций  */
	x    = (pRc[0].left + pRc[0].right + 1)/2;
	dy  =( (-Skew*x+0x200) >> 10 );
	yBeg =  pRc[0].top;
	yEnd =  pRc[0].bottom;
	ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
	yBeg += dy;
	yBeg -= ddy;
	ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
	yEnd += dy;
	yEnd -= ddy;
	MinBeg = yBeg;
	MaxBeg = yBeg;
	MinEnd = yEnd;
	MaxEnd = yEnd;
	for (i=1; i<nRc; i++)
	{
		x    = (pRc[i].left + pRc[i].right + 1)/2;
		dy  =( (-Skew*x+0x200) >> 10 );
		yBeg =  pRc[i].top;
		yEnd =  pRc[i].bottom;
		ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
		yBeg += dy;
		yBeg -= ddy;
		ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
		yEnd += dy;
		yEnd -= ddy;
		if (MinBeg > yBeg) MinBeg = yBeg;
		if (MaxBeg < yBeg) MaxBeg = yBeg;
		if (MinEnd > yEnd) MinEnd = yEnd;
		if (MaxEnd < yEnd) MaxEnd = yEnd;
	}
	if (MaxBeg-MinBeg>=MaxSize)
		return FALSE;
	if (MaxEnd-MinEnd>=MaxSize)
		return FALSE;
	pBegGt->Shift = MinBeg;
	pBegGt->End   = MaxBeg - MinBeg;
	pEndGt->Shift = MinEnd;
	pEndGt->End   = MaxEnd - MinEnd;
	End = pBegGt->End;
	if (End < pEndGt->End) End = pEndGt->End;
	for (i=0; i<=End; i++)
	{
		pBegSig[i] = 0;
		pEndSig[i] = 0;
	}
	for (i=0; i<nRc; i++)
	{
		x    = (pRc[i].left + pRc[i].right + 1)/2;
		dy  =( (-Skew*x+0x200) >> 10 );
		yBeg =  pRc[i].top;
		yEnd =  pRc[i].bottom;
		ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
		yBeg += dy;
		yBeg -= ddy;
		ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
		yEnd += dy;
		yEnd -= ddy;
		pBegSig[yBeg - MinBeg]++;
		pEndSig[yEnd - MinEnd]++;
	}
	return TRUE;
}
/*---------------------------------------------------------------------------*/
Bool MakeLefRigGysts (Rect16 *pRc, int nRc, int32_t Skew, int MaxSize,
				Un_GYST *pBegGt, Un_GYST *pEndGt)
{
	int MinBeg, MaxBeg, MinEnd, MaxEnd, i, End;
	long dx, ddx;
	int32_t y, xBeg, xEnd;
	int32_t SkewSquar;
	int *pBegSig, *pEndSig;
	if (nRc <= 0)	// no boxes: empty histograms, as one box at 0 would give
	{
		pBegGt->nElem = pEndGt->nElem = 0;
		pBegGt->Shift = pEndGt->Shift = 0;
		pBegGt->End = pEndGt->End = 0;
		pBegGt->Signal[0] = pEndGt->Signal[0] = 0;
		return TRUE;
	}
	SkewSquar = Skew*Skew;
	pBegGt->nElem = nRc;
	pEndGt->nElem = nRc;
	pBegSig = pBegGt->Signal;
	pEndSig = pEndGt->Signal;
	/*  Предельные значения проекций  */
	y    = (pRc[0].top + pRc[0].bottom + 1)/2;
	dx = ( (-Skew*y+0x200) >> 10 );
	xBeg =  pRc[0].left;
	xEnd =  pRc[0].right;
	ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
	xBeg -= dx;
	xBeg -= ddx;
	ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
	xEnd -= dx;
	xEnd -= ddx;
	MinBeg = xBeg;
	MaxBeg = xBeg;
	MinEnd = xEnd;
	MaxEnd = xEnd;
	for (i=1; i<nRc; i++)
	{
		y    = (pRc[i].top + pRc[i].bottom + 1)/2;
		dx = ( (-Skew*y+0x200) >> 10 );
		xBeg =  pRc[i].left;
		xEnd =  pRc[i].right;
		ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
		xBeg -= dx;
		xBeg -= ddx;
		ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
		xEnd -= dx;
		xEnd -= ddx;
		if (MinBeg > xBeg) MinBeg = xBeg;
		if (MaxBeg < xBeg) MaxBeg = xBeg;
		if (MinEnd > xEnd) MinEnd = xEnd;
		if (MaxEnd < xEnd) MaxEnd = xEnd;
	}
	if (MaxBeg-MinBeg>=MaxSize)
		return FALSE;
	if (MaxEnd-MinEnd>=MaxSize)
		return FALSE;
	pBegGt->Shift = MinBeg;
	pBegGt->End   = MaxBeg - MinBeg;
	pEndGt->Shift = MinEnd;
	pEndGt->End   = MaxEnd - MinEnd;
	End = pBegGt->End;
	if (End < pEndGt->End) End = pEndGt->End;
	for (i=0; i<=End; i++)
	{
		pBegSig[i] = 0;
		pEndSig[i] = 0;
	}
	for (i=0; i<nRc; i++)
	{
		y    = (pRc[i].top + pRc[i].bottom + 1)/2;
		dx = ( (-Skew*y+0x200) >> 10 );
		xBeg =  pRc[i].left;
		xEnd =  pRc[i].right;
		ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
		xBeg -= dx;
		xBeg -= ddx;
		ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
		xEnd -= dx;
		xEnd -= ddx;
		pBegSig[xBeg - MinBeg]++;
		pEndSig[xEnd - MinEnd]++;
	}
	return TRUE;
}
/*---------------------------------------------------------------------------*/
Bool MakeTopMidBotGysts (Rect16 *pRc, int nRc, int32_t Skew, int MaxSize,
				Un_GYST *pBegGt, Un_GYST *pMidGt, Un_GYST *pEndGt)
{
	int MinBeg, MaxBeg, MinMid, MaxMid, MinEnd, MaxEnd, i, End;
	long dy, ddy;
	int32_t x, yBeg, yMid, yEnd;
	int32_t SkewSquar;
	int *pBegSig, *pMidSig, *pEndSig;
	if (nRc <= 0)	// no boxes: empty histograms, as one box at 0 would give
	{
		pBegGt->nElem = pMidGt->nElem = pEndGt->nElem = 0;
		pBegGt->Shift = pMidGt->Shift = pEndGt->Shift = 0;
		pBegGt->End = pMidGt->End = pEndGt->End = 0;
		pBegGt->Signal[0] = pMidGt->Signal[0] = pEndGt->Signal[0] = 0;
		return TRUE;
	}
	SkewSquar = Skew*Skew;
	pBegGt->nElem = nRc;
	pMidGt->nElem = nRc;
	pEndGt->nElem = nRc;
	pBegSig = pBegGt->Signal;
	pMidSig = pMidGt->Signal;
	pEndSig = pEndGt->Signal;
	/*  Предельные значения проекций  */
	x    = (pRc[0].left + pRc[0].right + 1)/2;
	dy  =( (-Skew*x+0x200) >> 10 );
	yBeg =  pRc[0].top;
	yMid = (pRc[0].top  + pRc[0].bottom + 1)/2;
	yEnd =  pRc[0].bottom;
	ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
	yBeg += dy;
	yBeg -= ddy;
	ddy =( (SkewSquar*yMid+0x100000) >> 21 );
	yMid += dy;
	yMid -= ddy;
	ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
	yEnd += dy;
	yEnd -= ddy;
	MinBeg = yBeg;
	MaxBeg = yBeg;
	MinMid = yMid;
	MaxMid = yMid;
	MinEnd = yEnd;
	MaxEnd = yEnd;
	for (i=1; i<nRc; i++)
	{
		x    = (pRc[i].left + pRc[i].right + 1)/2;
		dy  =( (-Skew*x+0x200) >> 10 );
		yBeg =  pRc[i].top;
		yMid = (pRc[i].top  + pRc[i].bottom + 1)/2;
		yEnd =  pRc[i].bottom;
		ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
		yBeg += dy;
		yBeg -= ddy;
		ddy =( (SkewSquar*yMid+0x100000) >> 21 );
		yMid += dy;
		yMid -= ddy;
		ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
		yEnd += dy;
		yEnd -= ddy;
		if (MinBeg > yBeg) MinBeg = yBeg;
		if (MaxBeg < yBeg) MaxBeg = yBeg;
		if (MinMid > yMid) MinMid = yMid;
		if (MaxMid < yMid) MaxMid = yMid;
		if (MinEnd > yEnd) MinEnd = yEnd;
		if (MaxEnd < yEnd) MaxEnd = yEnd;
	}
	if (MaxBeg-MinBeg>=MaxSize)
		return FALSE;
	if (MaxMid-MinMid>=MaxSize)
		return FALSE;
	if (MaxEnd-MinEnd>=MaxSize)
		return FALSE;
	pBegGt->Shift = MinBeg;
	pBegGt->End   = MaxBeg - MinBeg;
	pMidGt->Shift = MinMid;
	pMidGt->End   = MaxMid - MinMid;
	pEndGt->Shift = MinEnd;
	pEndGt->End   = MaxEnd - MinEnd;
	End = pBegGt->End;
	if (End < pMidGt->End) End = pMidGt->End;
	if (End < pEndGt->End) End = pEndGt->End;
	for (i=0; i<=End; i++)
	{
		pBegSig[i] = 0;
		pMidSig[i] = 0;
		pEndSig[i] = 0;
	}
	for (i=0; i<nRc; i++)
	{
		x    = (pRc[i].left + pRc[i].right + 1)/2;
		dy  =( (-Skew*x+0x200) >> 10 );
		yBeg =  pRc[i].top;
		yMid = (pRc[i].top  + pRc[i].bottom + 1)/2;
		yEnd =  pRc[i].bottom;
		ddy =( (SkewSquar*yBeg+0x100000) >> 21 );
		yBeg += dy;
		yBeg -= ddy;
		ddy =( (SkewSquar*yMid+0x100000) >> 21 );
		yMid += dy;
		yMid -= ddy;
		ddy =( (SkewSquar*yEnd+0x100000) >> 21 );
		yEnd += dy;
		yEnd -= ddy;
		pBegSig[yBeg - MinBeg]++;
		pMidSig[yMid - MinMid]++;
		pEndSig[yEnd - MinEnd]++;
	}
	return TRUE;
}
/*---------------------------------------------------------------------------*/
Bool MakeLefMidRigGysts (Rect16 *pRc, int nRc, int32_t Skew, int MaxSize,
				Un_GYST *pBegGt, Un_GYST *pMidGt, Un_GYST *pEndGt)
{
	int MinBeg, MaxBeg, MinMid, MaxMid, MinEnd, MaxEnd, i, End;
	long dx, ddx;
	int32_t y, xBeg, xMid, xEnd;
	int32_t SkewSquar;
	int *pBegSig, *pMidSig, *pEndSig;
	if (nRc <= 0)	// no boxes: empty histograms, as one box at 0 would give
	{
		pBegGt->nElem = pMidGt->nElem = pEndGt->nElem = 0;
		pBegGt->Shift = pMidGt->Shift = pEndGt->Shift = 0;
		pBegGt->End = pMidGt->End = pEndGt->End = 0;
		pBegGt->Signal[0] = pMidGt->Signal[0] = pEndGt->Signal[0] = 0;
		return TRUE;
	}
	SkewSquar = Skew*Skew;
	pBegGt->nElem = nRc;
	pMidGt->nElem = nRc;
	pEndGt->nElem = nRc;
	pBegSig = pBegGt->Signal;
	pMidSig = pMidGt->Signal;
	pEndSig = pEndGt->Signal;
	/*  Предельные значения проекций  */
	y    = (pRc[0].top + pRc[0].bottom + 1)/2;
	dx = ( (-Skew*y+0x200) >> 10 );
	xBeg =  pRc[0].left;
	xMid = (pRc[0].left + pRc[0].right + 1)/2;
	xEnd =  pRc[0].right;
	ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
	xBeg -= dx;
	xBeg -= ddx;
	ddx =( (SkewSquar*xMid+0x100000) >> 21 );
	xMid -= dx;
	xMid -= ddx;
	ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
	xEnd -= dx;
	xEnd -= ddx;
	MinBeg = xBeg;
	MaxBeg = xBeg;
	MinMid = xMid;
	MaxMid = xMid;
	MinEnd = xEnd;
	MaxEnd = xEnd;
	for (i=1; i<nRc; i++)
	{
		y    = (pRc[i].top + pRc[i].bottom + 1)/2;
		dx = ( (-Skew*y+0x200) >> 10 );
		xBeg =  pRc[i].left;
		xMid = (pRc[i].left + pRc[i].right + 1)/2;
		xEnd =  pRc[i].right;
		ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
		xBeg -= dx;
		xBeg -= ddx;
		ddx =( (SkewSquar*xMid+0x100000) >> 21 );
		xMid -= dx;
		xMid -= ddx;
		ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
		xEnd -= dx;
		xEnd -= ddx;
		if (MinBeg > xBeg) MinBeg = xBeg;
		if (MaxBeg < xBeg) MaxBeg = xBeg;
		if (MinMid > xMid) MinMid = xMid;
		if (MaxMid < xMid) MaxMid = xMid;
		if (MinEnd > xEnd) MinEnd = xEnd;
		if (MaxEnd < xEnd) MaxEnd = xEnd;
	}
	if (MaxBeg-MinBeg>=MaxSize)
		return FALSE;
	if (MaxMid-MinMid>=MaxSize)
		return FALSE;
	if (MaxEnd-MinEnd>=MaxSize)
		return FALSE;
	pBegGt->Shift = MinBeg;
	pBegGt->End   = MaxBeg - MinBeg;
	pMidGt->Shift = MinMid;
	pMidGt->End   = MaxMid - MinMid;
	pEndGt->Shift = MinEnd;
	pEndGt->End   = MaxEnd - MinEnd;
	End = pBegGt->End;
	if (End < pMidGt->End) End = pMidGt->End;
	if (End < pEndGt->End) End = pEndGt->End;
	for (i=0; i<=End; i++)
	{
		pBegSig[i] = 0;
		pMidSig[i] = 0;
		pEndSig[i] = 0;
	}
	for (i=0; i<nRc; i++)
	{
		y    = (pRc[i].top + pRc[i].bottom + 1)/2;
		dx = ( (-Skew*y+0x200) >> 10 );
		xBeg =  pRc[i].left;
		xMid = (pRc[i].left + pRc[i].right + 1)/2;
		xEnd =  pRc[i].right;
		ddx =( (SkewSquar*xBeg+0x100000) >> 21 );
		xBeg -= dx;
		xBeg -= ddx;
		ddx =( (SkewSquar*xMid+0x100000) >> 21 );
		xMid -= dx;
		xMid -= ddx;
		ddx =( (SkewSquar*xEnd+0x100000) >> 21 );
		xEnd -= dx;
		xEnd -= ddx;
		pBegSig[xBeg - MinBeg]++;
		pMidSig[xMid - MinMid]++;
		pEndSig[xEnd - MinEnd]++;
	}
	return TRUE;
}
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
