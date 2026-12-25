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

//************************************************************************//
//* CTB_CNVM.C :       convert memory functions **************************//
//************************************************************************//

#include "ctb.h"



// can be EXPORT
// can be EXPORT

// 256 colors //

// 16 colors - EGA //


// -256 colors - planar VGA //
#define SHIFT_SAVE1_1(mask )	if( c&mask )	*p  = 0x01;  p++;
#define SHIFT_SAVE1_2(mask )	if( c&mask )	*p |= 0x02;  p++;
#define SHIFT_SAVE1_3(mask )	if( c&mask )	*p |= 0x04;  p++;
#define SHIFT_SAVE1_4(mask )	if( c&mask )	*p |= 0x08;  p++;
#define SHIFT_SAVE1_5(mask )	if( c&mask )	*p |= 0x10;  p++;
#define SHIFT_SAVE1_6(mask )	if( c&mask )	*p |= 0x20;  p++;
#define SHIFT_SAVE1_7(mask )	if( c&mask )	*p |= 0x40;  p++;
#define SHIFT_SAVE1_8(mask )	if( c&mask )	*p |= 0x80;  p++;

#define SAVE_TEXT1(ind) c1<<=1; c2<<=1; c3<<=1; c4<<=1; c5<<=1; c6<<=1; c7<<=1; c8<<=1; \
        if( text[ind]&0x01 ) c1 |= 1;    \
        if( text[ind]&0x02 ) c2 |= 1;    \
        if( text[ind]&0x04 ) c3 |= 1;    \
        if( text[ind]&0x08 ) c4 |= 1;    \
        if( text[ind]&0x10 ) c5 |= 1;    \
        if( text[ind]&0x20 ) c6 |= 1;    \
        if( text[ind]&0x40 ) c7 |= 1;    \
        if( text[ind]&0x80 ) c8 |= 1;


// -16 colors - planar EGA //
#define SHIFT_SAVE2_1(mask )	if( c&mask )	*p  = 0x1;  p++;
#define SHIFT_SAVE2_2(mask )	if( c&mask )	*p |= 0x2;  p++;
#define SHIFT_SAVE2_3(mask )	if( c&mask )	*p |= 0x4;  p++;
#define SHIFT_SAVE2_4(mask )	if( c&mask )	*p |= 0x8;  p++;

#define SAVE_TEXT2(ind) c1<<=1; c2<<=1; c3<<=1; c4<<=1; \
												if( text[ind]&0x1 ) c1 |= 1;    \
												if( text[ind]&0x2 ) c2 |= 1;    \
												if( text[ind]&0x4 ) c3 |= 1;    \
												if( text[ind]&0x8 ) c4 |= 1;

// 4 colors - CGA //


// -4 colors - planar CGA //
#define SHIFT_SAVE4_1(mask )	if( c&mask )	*p=0x1;  p++;
#define SHIFT_SAVE4_2(mask )	if( c&mask )	*p|=0x2; p++;

#define SAVE_TEXT4(ind) c1<<=1; c2<<=1;              \
												if( text[ind]&0x1 ) c1 |= 1; \
												if( text[ind]&0x2 ) c2 |= 1;

// 2 colors - Monochrom //
#define SHIFT_SAVE8(mask )	if( c&mask )	*p=0x1; p++;

#define SAVE_TEXT8(ind) c<<=1; if( text[ind]==0x1 )		c |= 1;
// can be EXPORT


// can be EXPORT


