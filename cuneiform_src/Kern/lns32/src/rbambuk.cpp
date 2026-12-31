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

#include "lnslang.h"

	#ifndef __SBAMBUK_H
	#	include "sbambuk.h"
	#endif
	#ifndef __RBAMBUK_H
	#	include "rbambuk.h"
	#endif

// Builds rasters of the segments: the rows are taken by pairs, the segments of
// the upper and of the lower one that touch belong to the same raster
Bool        RasterSegmentTable::makeIt( RowSegmentTable* sb )
{
	assert(sb);

	// create first line segments components...
	for (BHandle seg = sb->firstEntryMember( 0 ); seg != NULLBHandle; seg = sb->nextMember( seg ))
		if (((*sb)[seg].dashHandle = startDash( seg, 0 )) == NULLBHandle)
			return (WRONG());

	for (BEntry entry = 1; entry <= sb->lastEntry(); entry++)
		if (!linkRows( sb, entry ))
			return (WRONG());

	// complete last line segments components...
	for (BHandle seg = sb->firstEntryMember( sb->lastEntry() ); seg != NULLBHandle; seg = sb->nextMember( seg ))
		(*sb)[seg].nLower = NULLBHandle;

	return TRUE;
}

// Gives the segments of the row their dashes by those of the row above. Both
// go from left to right.
Bool        RasterSegmentTable::linkRows( RowSegmentTable* sb, BEntry entry )
{
	BHandle upper_seg = sb->firstEntryMember( entry - 1 );
	BHandle lower_seg = sb->firstEntryMember( entry );
	// the segment has touched one of the other row already
	bool upper_linked = false, lower_linked = false;

	// a dash with nothing below ends
	auto nextUpper = [&]
	{
		if (!upper_linked)
			(*sb)[upper_seg].nLower = NULLBHandle;
		upper_seg = sb->nextMember( upper_seg );
		upper_linked = false;
	};
	// a segment with nothing above starts a raster
	auto nextLower = [&]
	{
		if (!lower_linked &&
			((*sb)[lower_seg].dashHandle = startDash( lower_seg, entry )) == NULLBHandle)
			return false;
		lower_seg = sb->nextMember( lower_seg );
		lower_linked = false;
		return true;
	};

	while (upper_seg != NULLBHandle && lower_seg != NULLBHandle)
	{
		TBlackSeg& upper = (*sb)[upper_seg];
		TBlackSeg& lower = (*sb)[lower_seg];
		assert( upper.dashHandle != NULLBHandle );

		if (upper.right < lower.left)
		{
			nextUpper();
			continue;
		}
		if (lower.right < upper.left)
		{
			if (!nextLower())
				return (WRONG());
			continue;
		}

		if (!upper_linked && !lower_linked)
		{	// the dash goes on
			upper.nLower = lower_seg;
			lower.dashHandle = upper.dashHandle;
		}
		else if (!lower_linked)
		{	// one more below the upper: a new dash of its raster
			if ((lower.dashHandle = startDash( lower_seg, entry, rasterEntry( &upper ) )) == NULLBHandle)
				return (WRONG());
		}
		else
		{	// one more above the lower: the dash ends, its raster is the same
			upper.nLower = NULLBHandle;
			joinRasters( rasterEntry( &upper ), rasterEntry( &lower ) );
		}
		upper_linked = lower_linked = true;

		const int upper_right = upper.right, lower_right = lower.right;
		if (upper_right <= lower_right)
			nextUpper();
		if (lower_right <= upper_right)
			nextLower();	// linked: does not fail
	}

	while (upper_seg != NULLBHandle)
		nextUpper();
	while (lower_seg != NULLBHandle)
		if (!nextLower())
			return (WRONG());
	return TRUE;
}

void RasterSegmentTable::joinRasters( BEntry first, BEntry second ){
			if ( first != second ){
				BHandle cur_dash;
				assert( first 	!= NULLBEntry );
				assert( second != NULLBEntry );
//				if (memberEntryCount(first) < memberEntryCount(second))
//					swap( first, second );
				cur_dash = firstEntryMember( second );
				assert( cur_dash != NULLBHandle );
				do (*this)[ cur_dash ].rasterEntry = first;
				while ((cur_dash = nextMember( cur_dash )) != NULLBHandle );
				appendMemberList( first, second );
				count--;
			};
		}
