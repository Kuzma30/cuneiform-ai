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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include "c_types.h"
#include "func.h"
#include "ccom.h"
#include "exc.h"
#include "loc.h"

#include "status.h"
#include "roots.h"
#include "extract.h"

// settings of status.h
thread_local unsigned char language = 3;

#include "newfunc.h"

thread_local ProgressFns progress_fn;

#include "layout.h"

#include "new_c.h" // exthCCOM


thread_local uint16_t run_options = 0;

uint32_t progress_set_percent(uint32_t volume) {
	uint32_t rc = 0;
	if (progress_fn.Step)
		rc = !progress_fn.Step(volume);
	return rc;
}

void progress_finish(void) {
	if (progress_fn.Finish)
		progress_fn.Finish();
}

#undef malloc
#undef realloc
#undef free







// a component's raster, rows of whole bytes; a raster of a component too
// large for it is cut (the callers take only small ones), and the indices
// are ints: a large component used to wrap them and write before the
// buffer, over progress_fn
thread_local static uchar work_raster[REC_MAX_RASTER_SIZE];
thread_local extern uint16_t lpool_lth;
thread_local extern uchar lpool[];

static puchar copy_raster(const RecRaster &rs) {
	memset(work_raster, 0, sizeof work_raster);
	int h = rs.lnPixHeight;
	int d = REC_GW_WORD8(rs.lnPixWidth); // align to 8 bytes in RecRaster
	int dd = (rs.lnPixWidth + 7) / 8; // align to 1 byte in standard
	if (dd <= 0 || h <= 0)
		return work_raster;
	h = std::min(h, (int)(sizeof work_raster / dd));
	h = std::min(h, (int)(sizeof rs.Raster / d));
	for (int k = 0, i = 0, ii = 0; k < h; k++, i += d, ii += dd)
		memcpy(&work_raster[ii], &rs.Raster[i], dd);
	return work_raster;
}

puchar make_raster_CCOM(CCOM_comp *cmp) {
	RecRaster rs;
	memset(&rs, 0, sizeof rs);
	CCOM_GetRaster(cmp, &rs);
	return copy_raster(rs);
}

puchar make_extended_raster_CCOM(CCOM_comp *cmp) {
	RecRaster rs;
	memset(&rs, 0, sizeof rs);
	CCOM_GetExtRaster(cmp, &rs);
	return copy_raster(rs);
}

CCOM_comp *get_CCOM_comp(PROOT r) {
	return (CCOM_comp *) r->pComp;
}

Bool save_MN(MN *mn) {
	CCOM_comp * p = REXC_MN2CCOM(exthCCOM, (Handle) mn);
	if (!p)
		return FALSE;

	if (!AddRoot(p, FALSE))
		return FALSE;

	BlockAccountRoot(blk_st.pCurrentBlock, &roots_st.pRoots[roots_st.nRoots - 1]);
	return TRUE;
}
