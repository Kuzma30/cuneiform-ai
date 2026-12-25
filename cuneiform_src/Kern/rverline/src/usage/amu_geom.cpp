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
/*  interface our util  */
#include "skew1024.h"
/*  interface my-my      */
#include "amt_geom.h"
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
Bool CanUse (Point16 *pA, Point16 *pB, int Lev, int Lev_A, int Lev_B, int LimIsMax, int Near)
{
	Point16 C;
	if (LimIsMax)
	{
		if ((Lev_A<=Lev + Near)&&(Lev_B<=Lev + Near))
			return TRUE;
		if ((Lev_A>=Lev + Near)&&(Lev_B>=Lev + Near))
			return FALSE;
		C.x = ((Lev-Lev_B)*pA->x+(Lev_A-Lev)*pB->x)/(Lev_A-Lev_B);
		C.y = ((Lev-Lev_B)*pA->y+(Lev_A-Lev)*pB->y)/(Lev_A-Lev_B);
		if (Lev_A > Lev)
		{
			pA->x = C.x;
			pA->y = C.y;
		}
		else
		{
			pB->x = C.x;
			pB->y = C.y;
		}
	}
	else
	{
		if ((Lev_A>=Lev - Near)&&(Lev_B>=Lev - Near))
			return TRUE;
		if ((Lev_A<=Lev - Near)&&(Lev_B<=Lev - Near))
			return FALSE;
		C.x = ((Lev-Lev_B)*pA->x+(Lev_A-Lev)*pB->x)/(Lev_A-Lev_B);
		C.y = ((Lev-Lev_B)*pA->y+(Lev_A-Lev)*pB->y)/(Lev_A-Lev_B);
		if (Lev_A < Lev)
		{
			pA->x = C.x;
			pA->y = C.y;
		}
		else
		{
			pB->x = C.x;
			pB->y = C.y;
		}
	}
	return TRUE;
}
/*----------------------------------------------------------------------------*/
Bool HaveLinePartAtReg (Point16 *pA, Point16 *pB, Rect16 *pRc, int32_t Skew
						, int NearHor, int NearVer)
{
	int Lev, Lev_A, Lev_B;
	Point16 Cur_A, Cur_B;
	Bool ret;
	Cur_A.x =pA->x;
	Cur_A.y =pA->y;
	Deskew (Cur_A, -Skew);
	Cur_B.x =pB->x;
	Cur_B.y =pB->y;
	Deskew (Cur_B, -Skew);
	/*---------------------------------*/
	Lev_A = Cur_A.y;
	Lev_B = Cur_B.y;
	Lev = pRc->top;
	ret = CanUse (pA, pB, Lev, Lev_A, Lev_B, FALSE, NearHor);
	if (!ret)
		return ret;
	Cur_A.x =pA->x;
	Cur_A.y =pA->y;
	Deskew (Cur_A, -Skew);
	Lev_A = Cur_A.y;
	Lev = pRc->bottom;
	ret = CanUse (pA, pB, Lev, Lev_A, Lev_B, TRUE, NearHor);
	if (!ret)
		return ret;
	Cur_B.x =pB->x;
	Cur_B.y =pB->y;
	Deskew (Cur_B, -Skew);
	/*---------------------------------*/
	Lev_A = Cur_A.x;
	Lev_B = Cur_B.x;
	Lev = pRc->left;
	ret = CanUse (pA, pB, Lev, Lev_A, Lev_B, FALSE, NearVer);
	if (!ret)
		return ret;
	Cur_A.x =pA->x;
	Cur_A.y =pA->y;
	Deskew (Cur_A, -Skew);
	Lev_A = Cur_A.x;
	Lev = pRc->right;
	ret = CanUse (pA, pB, Lev, Lev_A, Lev_B, TRUE, NearVer);
	if (!ret)
		return ret;
	/*---------------------------------*/
	return TRUE;
}
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
