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

#include "status.h"
#include "cstr.h"
#include "linear.h"
#include "linutil.h"
thread_local static int16_t oldmult;
thread_local static int16_t bsdust_upper;
thread_local static int16_t bsdust_lower;
thread_local static int16_t bsdust_ps;
#include "ligas.h"

#include "bal.h"
#include "minmax.h"

static int16_t skew_corr_stat(CSTR_line ln, int16_t pool_src);
static int16_t rast_is_BOX_solid(CSTR_rast B1, int16_t scale);

thread_local static uchar let_linempty[512] = { 0 };

thread_local uchar language = 3;
thread_local static int32_t nIncline = 0;
thread_local static uchar db_pass = 0;

static RbalInput make_input()
{
	RbalInput in;
	in.let_lindef3 = in.let_lindef = in.let_linpos = in.let_linshape =
		in.let_sans_acc = in.letters_pidx_table = &let_linempty[0];
	in.RSTR_skew_corr = skew_corr_stat;
	in.RSTR_rast_is_BOX_solid = rast_is_BOX_solid;
	return in;
}
thread_local RbalInput rb_in = make_input();
thread_local static uchar decode_ASCII_to_[256][4] = { 0 };

///////////////////////////////
CSTR_rast cell_f() {
	if (!rb_in.lin_str)
		return NULL;

	return CSTR_GetFirstRaster(rb_in.lin_str);
}
///////////
CSTR_rast cell_l() {
	if (!rb_in.lin_str)
		return NULL;

	return CSTR_GetLastRaster(rb_in.lin_str);
}
///////////

////  Tools.c
void sort_vers(CSTR_rast c) {
	// version *v,*vs,*vm;
	UniAlt tmp;
	UniVersions vers;
	int i, j;

	CSTR_GetCollectionUni(c, &vers);
	if (vers.lnAltCnt <= 0) {
		set_bad_cell(c);
		return;
	}

	for (i = 0; i < vers.lnAltCnt; i++) {
		for (j = i + 1; j < vers.lnAltCnt; j++) {
			if (vers.Alt[j].Prob > vers.Alt[i].Prob)
				break;
		}

		if (j >= vers.lnAltCnt)
			continue;

		tmp = vers.Alt[i];
		vers.Alt[i] = vers.Alt[j];
		vers.Alt[j] = tmp;
		i--;
	}

	for (i = vers.lnAltCnt - 1; i >= 0; i--) {
		if (vers.Alt[i].Prob <= 0)
			vers.lnAltCnt--;
	}

	CSTR_StoreCollectionUni(c, &vers);

	if (vers.lnAltCnt <= 0)
		set_bad_cell(c);
}
/////////////
// Tools.c
void set_bad_cell(CSTR_rast c) {
	CSTR_rast_attr attr;
	UniVersions vers = { 0 };

	CSTR_GetAttr(c, &attr);

	// c->nvers=0;
	attr.recsource = 0;
	attr.RecogHistory = 0;
	// attr.bottom_accent = 0;  // need not in CSTR ?
	attr.accent_leader = 0;

	if (attr.flg & (CSTR_f_let | CSTR_f_bad))
		attr.flg = CSTR_f_bad;

	CSTR_SetAttr(c, &attr);

	vers.lnAltMax = REC_MAX_VERS;
	CSTR_StoreCollectionUni(c, &vers);
}
////////////////////////////////////////////
//////////
// dm2.c
void glsnap(char I, CSTR_rast C, const char *txt) {

	return;

	// snap_newcell(C);
}

// skew.c
void ideal_rc(CSTR_rast c) {
	CSTR_rast_attr attr;

	CSTR_GetAttr(c, &attr);

	attr.row = attr.r_row - (int16_t)((int32_t) nIncline * attr.r_col / 2048);
	attr.col = attr.r_col + (int16_t)((int32_t) nIncline * attr.r_row / 2048);

	CSTR_SetAttr(c, &attr);
}
///////////////////

///////////////////////////
// dm1.c
void promote(uchar sn, CSTR_rast cl, uchar let, int16_t delta) {
	uchar wl, wl_sacc, let_sacc;
	// version *vp1, *vp2;
	UniVersions vers;
	int i, j;
	uchar p1, pw;
	int16_t pwi, dlt, dlv, fld;

	CSTR_GetCollectionUni(cl, &vers);
	if (vers.lnAltCnt <= 0)
		return;

	let_sacc = rb_in.let_sans_acc[let];

	dlt = delta;
	fld = 0;
	if (dlt > 512) {
		fld = 1;
		dlv = dlt = dlt - 512;
	} // absolute value (not a promotion)

	// for (vp2=vp1=cl->vers; (((wl=vp1->let) != 0) && ((p1=vp1->prob) != 0)); vp1++)
	for (i = j = 0; i < vers.lnAltCnt; i++) {
		wl = vers.Alt[i].Liga;
		p1 = vers.Alt[i].Prob;

		wl_sacc = rb_in.let_sans_acc[wl];

		if (wl_sacc == let_sacc) {
			if (delta > 0) {
				if (i == j)
					dlt = 8;

				if (fld) // make known value (not less than present)
				{
					pw = vers.Alt[i].Prob; // vp1->prob;
					pwi = pw;
					if (pwi < dlv)
						pwi = dlv;
				} else // make the version to be the 1st
				{
					pw = vers.Alt[j].Prob; //vp2->prob;
					pwi = pw;
					pwi += dlt;
				}

				if (pwi > 254)
					pwi = 254;

				// give (max+delta) to promoted version
				//vp1->prob=(uchar)pwi;
				vers.Alt[i].Prob = (uchar) pwi;
				CSTR_StoreCollectionUni(cl, &vers);

				sort_vers(cl);

				return;
			} else {
				pwi = p1;
				pwi += delta;
				if (pwi <= 2)
					pwi = 2;
				//vp1->prob=(uchar)pwi;
				vers.Alt[i].Prob = (uchar) pwi;
				CSTR_StoreCollectionUni(cl, &vers);

				sort_vers(cl);

				return;
			}
		} //  IF letter found
	} // FOR versions

	if (delta < 0)
		return;

	// add version
	if (vers.lnAltCnt >= REC_MAX_VERS)
		i = REC_MAX_VERS - 1;
	else
		i = vers.lnAltCnt;

	memset(&vers.Alt[i], 0, sizeof(UniAlt));
	//vp1->let=let;
	vers.Alt[i].Liga = let;
	strcpy((char*)(vers.Alt[i].Code), (const char*)(decode_ASCII_to_[let]));

	pw = vers.Alt[j].Prob;
	pwi = pw;

	if (fld) {
		if (pwi < dlv)
			pwi = dlv;
	} else
		pwi += dlt;

	if (pwi > 254)
		pwi = 254;

	// vp1->prob=(uchar)pwi;
	vers.Alt[i].Prob = (uchar) pwi;
	if (vers.lnAltCnt < REC_MAX_VERS)
		vers.lnAltCnt++;

	CSTR_StoreCollectionUni(cl, &vers);

	sort_vers(cl);

	if (sn)
		glsnap((char) (sn > 'a' ? sn : 'a'), cl, "insvers");
}

////////////////////////////
// skew.c
static int16_t skew_corr_stat(CSTR_line ln, int16_t pool_src) {
	return (int16_t) nIncline;
}
////////////
/////////////////////
// dms.c
// сделать B1->env   (и для CSTR_rast -> comp )
static int16_t rast_is_BOX_solid(CSTR_rast B1, int16_t scale) {
	return 0;
}
//////////

////////////////////////////
// pass3.c
#define PROPMAX   25
	///////////////////////

/*
 Bool snap_newcell (CSTR_rast c)
 {
 return FALSE;
 }
 */
/////////////////
// old - если arg==0 - добавить мусор из строки lin_str
// проверить/изменить метки мусор-нет
static void test_dust(void) // int16_t arg)
{
	/*
	 if (arg==0)
	 {
	 dust_ini(lin_str);
	 glsnap('d',cell_f()->next,"dust initted");
	 dust_in = 1;
	 }
	 */

	all_cell_ledust();
	glsnap('d', cell_f()->next, "letters to dust");
	dust_to_let();
	glsnap('d', cell_f()->next, "dust to letters");
	discrim_by_dust();
	glsnap('d', cell_f()->next, "discrim by dust");
}

//////////////
// черновое определение БЛ
//
// Для новой	 версии :
// сначала вход - ln,0
// выход
// Добавление дуста снаружи
// Вход ln, 1
// Вход ln, 2
//
static int basedraft(CSTR_line ln, uchar isDust) {
	// char riter1, riter0;
	int riter1;
	int16_t i;
	CSTR_rast C;

	rb_in.lin_str = ln;

	if (!isDust) // начальный проход
	{
		//if (line_number == 0)
		if (rb_in.line_number <= 1)
			bal.oldPs2 = -1;
		else {
			bal.oldPs2 = bal.bbs3 - bal.bbs2;
			bal.oldPs1 = bal.bbs3 - bal.bbs1;
			bal.oldPs4 = bal.bbs3 - bal.bbs4;
			bal.oldn1 = bal.Nb1;
			bal.oldn2 = bal.Nb2;
			bal.oldn4 = bal.Nb4;
			oldmult = bal.multi_bas;
		}

		bstat.it_done = 0;
	}

	bal.lin_pass = 1;

	bal.dust_in = isDust ? 1 : 0;

	//  riter0=2;

	if (isDust > 1)
		goto mainCircle;

	if (isDust) // второй проход - уже с дустом
	{
		bal.trans_total = bal.forbiset;
		bal.hist_done = 0;

		//  old version - add dust from lin_str (riter1==0),
		//   now - only check dust-letter
		test_dust();

		//   if (cell_f()->nextl->next == NULL)
		if (!CSTR_GetNextRaster(cell_f(), f_letter))
			goto drfin; // line emptied

		// найти-уточнить наклон nIncline ; второй параметр 1 - если по cell!
		nIncline = rb_in.RSTR_skew_corr(ln, 2);

		C = cell_f();
		//   while (C && C->next && (C=C->next)->next != NULL)            //AK add c/g 06.03.98
		for (C = CSTR_GetNext(C); C; C = CSTR_GetNext(C))
			ideal_rc(C);

		if (!bal.trans_total)
			goto drfin;
		//	   break;
		//   if (riter0)
		//	   goto again_for_dust;
	}

	//again_for_dust:

	//  riter0--;
	bal.let_to_dust = 0;
	bal.diff_curv = 0;
	bal.change_vote = 0;
	bal.hist_done = 0;
	bal.oNb1 = bal.oNb2 = bal.oNb3 = bal.oNb4 = 0;
	bal.cells_inln = 0;

	// все обнулить
	gen_reset();

	bal.trans_total = 0;
	bal.fl_artifact = 0;
	bal.ntot_old = bal.ncut_old = bal.nmult_old = bal.ndead_old = bal.nvers_old = 0;

	// сбор статистики, поиск БЛ
	defbas(0);

	bsdust_ps = bal.Ps;
	bal.sum_letlth = bal.sum_cellth = 0;
	bal.ncut_vers = bal.ncut_cells = bal.ntot_cells = 0;

	i = bal.bbs2 - (bal.bbs3 - bal.bbs2) / 2;
	bsdust_upper = MIN(i, bal.bbs1) - 2 + bal.minrow;

	if (language != PUMA_LANG_ENGLISH)
		bsdust_upper -= (MAX(2, (bal.bbs3 - bal.bbs2) / 7));
	bsdust_lower = bal.bbs4 + bal.minrow;


	if (!isDust) {
		bal.trans_total = bal.forbiset;
		bal.hist_done = 0;
	}

	return 0; // вернемся за дустом -
	// какие-то БЛ уже есть, можно точнее
	// определить точки i, j  и т.п.


	mainCircle: for (riter1 = 0; riter1 < 3; riter1++) {
		bal.trans_total = bal.forbiset;
		bal.hist_done = 0;

		//  old version - add dust from lin_str (riter1==0),
		//   now - only check dust-letter
		test_dust();

		//   if (cell_f()->nextl->next == NULL)
		if (!CSTR_GetNextRaster(cell_f(), f_letter))
			goto drfin; // line emptied


		// найти-уточнить наклон nIncline
		nIncline = rb_in.RSTR_skew_corr(ln, 2);

		C = cell_f();
		//   while (C && C->next && (C=C->next)->next != NULL)            //AK add c/g 06.03.98
		for (C = CSTR_GetNext(C); C; C = CSTR_GetNext(C))
			ideal_rc(C);

		if (!bal.trans_total)
			break;
		//   if (riter0)
		//	   goto again_for_dust;

		if (bal.fl_artifact > 1)
			break;

		// уточнить БЛ
		defbas(0);
	}

	drfin: 
	bal.bbs0 = bal.min_crow;

	return 1;
}
//////////////////////
static void GetRstrGlobals(BAL_RSTR_GLOBALS *rstrGlob) {
	language = (uchar) rstrGlob->language;
	rb_in.line_number = (int16_t) rstrGlob->line_number;
	rb_in.fax1x2 = (uchar) rstrGlob->fax1x2;
	rb_in.actual_resolution = (uint16_t) rstrGlob->actual_resolution;
	rb_in.fEdCode = (uchar) rstrGlob->fEdCode; // ASCII
	rb_in.line_BL = (int16_t) rstrGlob->line_BL;
	rb_in.spec_camera = (uchar) rstrGlob->spec_camera;
	rb_in.no_linpen = (uchar) rstrGlob->no_linpen;

	rb_in.prop_l_delta = rstrGlob->prop_l_delta;
	rb_in.prop_r_delta = rstrGlob->prop_r_delta;

	rb_in.let_lindef3 = rstrGlob->let_lindef3;
	rb_in.let_lindef = rstrGlob->let_lindef;
	rb_in.let_linpos = rstrGlob->let_linpos;
	rb_in.let_linshape = rstrGlob->let_linshape;
	rb_in.let_sans_acc = rstrGlob->let_sans_acc; // [257]
	rb_in.letters_pidx_table = rstrGlob->letters_pidx_table;
	// 512

	memcpy(&decode_ASCII_to_[0][0], rstrGlob->decode_ASCII_to_, 256* 4 );
	// [256][4]

	rb_in.RSTR_skew_corr = (int16_t (*)(CSTR_line, int16_t))(rstrGlob->skew_corr);
	rb_in.RSTR_rast_is_BOX_solid = (int16_t (*)(CSTR_rast, int16_t))(rstrGlob->rast_is_BOX_solid);

	db_pass = rstrGlob->db_pass;
}
//////////////////////
static void GetBalGlobals(BAL_INOUT_GLOBALS *balGlob) {
	bal.all_caps = balGlob->all_caps;
	bal.all_diffs_made = balGlob->all_diffs_made;
	bal.bbs0 = balGlob->bbs0;
	bal.bbs1 = balGlob->bbs1;
	bal.bbs2 = balGlob->bbs2;
	bal.bbs3 = balGlob->bbs3;
	bal.bbs4 = balGlob->bbs4;
	bal.bbsm = balGlob->bbsm;

	bal.bs_got = balGlob->bs_got;
	bsdust_lower = balGlob->bsdust_lower;
	bsdust_ps = balGlob->bsdust_ps;
	bsdust_upper = balGlob->bsdust_upper;
	bal.let_to_dust = balGlob->let_to_dust;
	bal.maxcol = balGlob->maxcol;
	bal.mincol = balGlob->mincol;
	bal.maxrow = balGlob->maxrow;
	bal.minrow = balGlob->minrow;
	bal.multi_bas = balGlob->multi_bas;

	bal.Nb1 = balGlob->Nb1;
	bal.Nb2 = balGlob->Nb2;
	bal.Nb3 = balGlob->Nb3;
	bal.Nb4 = balGlob->Nb4;

	bal.Ns1 = balGlob->Ns1;
	bal.Ns2 = balGlob->Ns2;
	bal.Ps = balGlob->Ps;
	bal.Psf = balGlob->Psf;

	nIncline = balGlob->nIncline;
}
/////////////////////
static void SetBalGlobals(BAL_INOUT_GLOBALS *balGlob) {
	balGlob->all_caps = bal.all_caps;
	balGlob->all_diffs_made = bal.all_diffs_made;
	balGlob->bbs0 = bal.bbs0;
	balGlob->bbs1 = bal.bbs1;
	balGlob->bbs2 = bal.bbs2;
	balGlob->bbs3 = bal.bbs3;
	balGlob->bbs4 = bal.bbs4;
	balGlob->bbsm = bal.bbsm;

	balGlob->bs_got = bal.bs_got;
	balGlob->bsdust_lower = bsdust_lower;
	balGlob->bsdust_ps = bsdust_ps;
	balGlob->bsdust_upper = bsdust_upper;
	balGlob->let_to_dust = bal.let_to_dust;
	balGlob->maxcol = bal.maxcol;
	balGlob->mincol = bal.mincol;
	balGlob->maxrow = bal.maxrow;
	balGlob->minrow = bal.minrow;
	balGlob->multi_bas = bal.multi_bas;

	balGlob->Nb1 = bal.Nb1;
	balGlob->Nb2 = bal.Nb2;
	balGlob->Nb3 = bal.Nb3;
	balGlob->Nb4 = bal.Nb4;

	balGlob->Ns1 = bal.Ns1;
	balGlob->Ns2 = bal.Ns2;
	balGlob->Ps = bal.Ps;
	balGlob->Psf = bal.Psf;

	balGlob->nIncline = nIncline;
}
//////////////////////
// now - 32 bases
static void SetBalBases(BAL_bas_ln *bal_bases) {
	int i;

	for (i = 0; i < 32; i++) {
		bal_bases[i].b1 = bal.all_bases[i].b1;
		bal_bases[i].b2 = bal.all_bases[i].b2;
		bal_bases[i].b3 = bal.all_bases[i].b3;
		bal_bases[i].b4 = bal.all_bases[i].b4;

		bal_bases[i].n1 = bal.all_bases[i].n1;
		bal_bases[i].n2 = bal.all_bases[i].n2;
		bal_bases[i].n3 = bal.all_bases[i].n3;
		bal_bases[i].n4 = bal.all_bases[i].n4;

		bal_bases[i].fl_def = bal.all_bases[i].fl_def;

		bal_bases[i].startcol = bal.all_bases[i].startcol;
		bal_bases[i].endcol = bal.all_bases[i].endcol;
	}
}
/////////////////////
BAL_FUNC(Bool32) BAL_basedraft(CSTR_line ln, uchar isDust,
		BAL_RSTR_GLOBALS *rstrGlob,
		BAL_INOUT_GLOBALS *balGlob,
		BAL_bas_ln *bal_bases)
{
	int ret;

	rb_in.lin_str = ln;

	GetRstrGlobals(rstrGlob);
	GetBalGlobals(balGlob);

	ret = basedraft(ln, isDust);

	SetBalGlobals(balGlob);

	SetBalBases(bal_bases); // don't need for draft ?

	return ret?TRUE:FALSE;
}
///////////////
BAL_FUNC(Bool32) BAL_linpos(CSTR_line ln,
		BAL_RSTR_GLOBALS *rstrGlob,
		BAL_INOUT_GLOBALS *balGlob,
		BAL_bas_ln *bal_bases)
{
	rb_in.lin_str = ln;

	GetRstrGlobals(rstrGlob);
	GetBalGlobals(balGlob);

	linpos(ln);

	SetBalGlobals(balGlob);

	SetBalBases(bal_bases);

	return TRUE;
}
///////////////
BAL_FUNC(Bool32) BAL_basefin(CSTR_line ln,
		BAL_RSTR_GLOBALS *rstrGlob,
		BAL_INOUT_GLOBALS *balGlob,
		BAL_bas_ln *bal_bases )
{
	rb_in.lin_str = ln;

	GetRstrGlobals(rstrGlob);
	GetBalGlobals(balGlob);

	basefin( ln );

	SetBalGlobals(balGlob);

	SetBalBases(bal_bases);

	return TRUE;
}
///////////////
BAL_FUNC(Bool32) BAL_StatInit(void)
{
	void BaseLineStatisticInit(void);

	BaseLineStatisticInit();

	return TRUE;
};
/////////////////////////
