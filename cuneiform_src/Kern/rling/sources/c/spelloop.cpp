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

#include <assert.h>
#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#ifndef _MSC_VER
#include <unistd.h>
#endif
#include "compat_defs.h"
/*************************************************************************/
/* tg_spell.c -  general spelling loop. It scans ED-file,
 reads objects, i.e. info between reliable spaces (don't confuse
 with suspected ones), and estimates words generated from the objects
 to choose the only best word for each object. The best word is being
 outputed as the first alternatives for object positions
 */
/*************************************************************************/

//
// 08-13-93 07:58pm, Mike.
// Comments:  Updating for multi-lingual version of CuneiForm ( release
//            28-June-93 ). Release has been received from Joe by FEDERAL
//            mail.
//
// The main target: To use new stream technology : IOLIB.H.
//
// Process indicator:
//  1. Preliminary updation. 08-13-93 06:40pm, Mike
//
#include "tuner.h"
#include "spelmode.h"

#include "tigeremulate.h"
/*
#include "spelwatc.h"
 */
#include <ctype.h>
#include <time.h>

#include "speldefs.h"
#include "spelfunc.h"
//  #include "iolib.h"        // IO stream library
#include "lang.h"         // language trigger
#include "compat_defs.h"
#include "rlglobals.h"
///////////////////////////////////////////////////////////////////////////////
//

//////////////////////////////////////////////////////////////////////////////////////

uint32_t progress_set_step(uint32_t volume);
uint32_t progress_set_percent(uint32_t volume);
////////////////////////////////
void ErrorExit(int Code);
////////////////////////////////

// AK kill all stupid macros
//#define st Q.st


/********DEBUG*********/
/*int16_t env; */
/* =================================================================== */
/*                      Functions' Definition                          */
/* =================================================================== */

static int16_t batch_setup(void);
static int16_t run_page(void);
static int16_t ed_conv(struct dict_state *, user_voc *, int16_t);
static int16_t anal_part_wrd(SOBJ*, LTIMG**, struct dict_state*, user_voc*, int16_t);

/***********************************************************************/
/*                                                                     */
/*                  common used (global) variables                     */
/*                                                                     */
/***********************************************************************/


thread_local static char *q_free_alloc_mem; /* poiter to save SPQ.free_alloc_mem */



#ifdef  RUS_ENG_LANG
#endif

/************************************************************************/
int16_t spelling(uchar *beg, int32_t size) {
	int16_t ret;
	SPQ.beg_alloc_mem = SPQ.free_alloc_mem = (char*)(beg);
	SPQ.end_alloc_mem = (char *) beg + size * 16;
	SPQ.alloc_size = size;
	ret = batch_setup();
	if (ret)
		return ret;
	ret = run_page();
	return ret;
}
/**************************************************************************/
/*  Batch_setup                                                           */
/**************************************************************************/
static int16_t batch_setup(void) {
	/*  Static dictionary initialisation */

	init_stat_dict(&SPQ.d_state);

	q_free_alloc_mem = SPQ.free_alloc_mem; /* SAVE ! */

	// 08-13-93 07:41pm, Mike
	// SPQ.text_buff = SPQ.text_buff_pool;
	SPQ.text_buff = spell_buff_pool;

	return 0; /* It's OK */
}

/**************************************************************************/
/*  Run one page                                                          */
/**************************************************************************/
static int16_t run_page() /* run one page */
{
	int16_t obj_nmb = 0;

	SPQ.free_alloc_mem = q_free_alloc_mem; /* RESTORE ! */

	if (begin(0) == FALSE) {
		ErrorExit(RLING_ERROR_WRONG_ED_FILE);
		//return WRONG_FILE;
	}

	// !!! And now we must test ed-file  to preserve it
	//   from secondary spelling checking (something converted to blue !)
	// ??? ACT !!!
	if (*find_byte_flag() & FIR_CHECKED) {
		ErrorExit(RLING_ERROR_ED_ALREADY_CHEKED);
		//return(TWICE_ERR);
	}

	// TG_SPELL
	obj_nmb = ed_conv(&SPQ.d_state, rl_dicts.voc_array, rl_dicts.real_voc_no);

#ifdef  RUS_ENG_LANG
	if (!rl_st.multy_language||language!=PUMA_LANG_RUSSIAN)
#endif
	//Set up spelling flag
	*find_byte_flag() |= FIR_CHECKED;

	save_ed_file(0);
	return (0);
}

#ifdef WATCOM


int32_t read_all_vtab( int16_t tabn, char *buff)
{
	int32_t lth;

	if (rl_st.vocs_NOK)
	return -1;

	TigerFile f(TBOPEN((int16_t)tabn,(int16_t)language,(int16_t)(O_RDONLY|O_BINARY),(int16_t)(S_IREAD)));

	if(f==-1)
	{
		rl_st.vocs_NOK = rl_st.vocs_NOK | (1 << tabn);
		return(-1);
	}

	lth=TGREAD(f, buff, (int32_t)(TGFILELTH(f)));

	return(lth);
}

#endif  /* WATCOM */

/***********************************************************************/
/*                                                                     */
/*              routine ed_conv is a general spelling loop             */
/*                                                                     */
/***********************************************************************/

thread_local static int16_t perebor_threshold;
thread_local static uchar * tempword;
constexpr auto MAX_PART_VARS = 36;
thread_local static int16_t part_var_counter;

int16_t check_cancel( uint16_t);
thread_local static int16_t obj_number, sp_n;
//////////////////////////////////////////////////////////////////////////
enum part_result {
	PART_OK, /* the best word of the part is selected */
	PART_NO, /* nothing found                         */
	PART_NO_BUFFER, /* no place for a changed part           */
	PART_REJECTED /* the whole object is to be blue        */
};

/* Generates words for the part rl_word.obj.part and selects the best of them. */
static part_result conv_part(struct dict_state * dict, user_voc voc_array[], int16_t voc_no) {
	SOBJ * obj = &rl_word.obj;

	for (;;) { /* until the part cannot be changed any more */
		obj->nmb_wrdfound = 0;

		if (checkpart(obj) == No) /* part rejected                          */
			return PART_NO;

		/* ----- dict (static) : ----- */
		setimg(obj, rl_word.wrdimg); /* set part image                         */
		setdef(rl_word.wrdimg, rl_word.wrddef, &(obj->lthok)); /* set part wrddef               */
		obj->voc_kind = 2; /* dict is currently being used           */

		if (anal_part_wrd(obj, rl_word.wrddef, dict, voc_array, voc_no) == No)
			return PART_REJECTED;

		sp_n++;
		if (selectpart(obj) == Ok) /* have we gathered smth worth ?    */
			return PART_OK;

		/* No, try part change & glue-cut: */
#ifdef PARTSPEC
		if (partspec(obj, rl_word.part)) /* Try to apply special replacements    */
			/* like "m"->"rn", "rn"->"m", ...       */
			continue; /* restart the changed part treatment   */
#endif

#ifdef GLUE_CUT
		if (!(obj->type_art & T_GC)) /* 1-st glue-cut of the part => :       */
			if (!(setpart(obj, rl_word.part))) /*alloc new part buff                  */
				return PART_NO_BUFFER;

		if (partgc(obj, rl_word.part)) /* Try to apply glue-cut of the part    */
			continue; /* restart the changed part treatment   */

		if (!(obj->type_art & T_BRK))
			if (!(setpart(obj, rl_word.part))) /*alloc new part buff                  */
				return PART_NO_BUFFER;

		if (!(obj->type_sp & T_BLANK))
			if (partbrk(obj, rl_word.part))
				continue;
#endif
		return PART_NO;
	}
}

/* Finds the best words for all the parts of rl_word.obj.
   Returns Ok, if there is something to put out, or No, if there are no good words. */
static int16_t conv_obj(struct dict_state * dict, user_voc voc_array[], int16_t voc_no) {
	SOBJ * obj = &rl_word.obj;

	for (int16_t bpart = 0; bpart <= obj->pos_part_nmb; bpart++) {
		obj->part_beg = obj->pos_part[bpart];
		obj->part_begi = bpart;

		for (int16_t epart = obj->pos_part_nmb; epart > bpart; epart--) {
			if (++part_var_counter >= MAX_PART_VARS)
				return selectopt(obj, rl_word.part);

			perebor_threshold = 0;
			obj->part_end = obj->pos_part[epart];
			obj->part_endi = epart;

			obj->type_art &= ~(T_REPL | T_GC | T_BRK);
			obj->type_orig = 0;

			if (!(setpart(obj, rl_word.part)))
				continue;

			obj->word->next = NULL;
			obj->allowedlth = 0;

			const part_result ret = conv_part(dict, voc_array, voc_no);
			if (ret == PART_REJECTED)
				return No;
			if (ret == PART_NO_BUFFER)
				break;
			if (ret == PART_NO)
				obj->part_max--; /* remove the part:             */
			else if (obj->part_end == obj->pos_part[obj->pos_part_nmb] && /* last part ?  */
					selectobj(obj, bpart, rl_word.part)) /* select best parts-chain,    */
				return Ok; /*  ending with this part      */
		}
	}
	return selectopt(obj, rl_word.part);/*find opt parts-chain, no matter entire or not*/
}

int16_t ed_conv(struct dict_state * dict, user_voc voc_array[], int16_t voc_no)
/* extern insted of static -- from Mike */
{
	/* basic structure of the whole object being considered: */
	/* fundamental parts of the object: */
	/* best words within object fundamental parts (mixed buf for parts):  */
	thread_local static uchar word[MAX_WORDS * sizeof(SWORD)];

	rl_word.obj.nmb = 0;

	obj_number = 0;
	while (readobj(S_NEWOBJ, &rl_word.obj)) {
		obj_number++;

		genobj(&rl_word.obj); /* set object init state via its positions    */

		if (rl_st.multy_language && language == PUMA_LANG_RUSSIAN)
			if ((rl_word.obj.type & (T_CAP | T_LOW)) == 0)
				continue;

		if (checkobj(&rl_word.obj) == No) /* object rejected */
			continue;

		rl_word.obj.word = (SWORD *) &word[0];
		tempword = (puchar) word + sizeof(word) - sizeof(SWORD);
		sp_n = 0;
		part_var_counter = 0;

		if (conv_obj(dict, voc_array, voc_no) == Ok)
			outobj(&rl_word.obj, rl_word.part); /* modify ed, if any best alts differ from originals*/
		else
			setobj_blue(&rl_word.obj); /* the object is to be blue (not reliable) */
	}
	return rl_word.obj.nmb;
}

/*************************************************************************/
/* This procedure generates all posiible words of a part given,
 wrdimg & wrddef, as well.
 Best words are selected in the part->wrd->... list.
 A dictionary kind to be used (static, called "dict",
 or dynamic, called "voc") is specified by obj->voc_kind.

 A decision may be currently made to stop the part-words generation,
 if it is expected to be not worth.
 */
/*************************************************************************/
constexpr auto TEMP_PEREBOR_THRESHOLD = 512;
//////////////////////////////////////////////////////////////////////////////
int16_t anal_part_wrd(SOBJ * obj, LTIMG * wrddef[], struct dict_state * dict,
		user_voc voc_array[], int16_t voc_no) {
	int16_t found;

	obj->type_art &= ~T_ALTS;

	do {
		if (++perebor_threshold >= TEMP_PEREBOR_THRESHOLD)
			return (obj -> nmb_wrdfound) ? Stop : No;

		if (!setwrd(obj, wrddef))
			continue;

		/* Mike */
		/*  printf( "%s\n", obj->wordchar ); */

		if (!(genwrd(obj)))
			continue;

		switch (checkwrd(obj)) {
		case Stop:
			return Stop; /* no worth words expected more */

		case No:
			continue; /* generate next word           */
		}

		do {
			found = (obj->word->type & T_DELIM) ? check_compound(obj, wrddef,
					dict, voc_array, voc_no) : check_dict_voc(obj, wrddef,
					dict, voc_array, voc_no);
		} while ((!found) && wordchange(obj));

		if (obj -> allowedlth < obj -> lthok)
			obj -> allowedlth = obj -> lthok;

		if (selectwrd(obj, wrddef) == No)
			continue;

		obj->part->word = obj->word;

		if ((puchar) obj ->word < tempword)
			(++obj->word)->next = obj->part->word;
		else
			return Stop;
	} while (obj->type_art |= T_ALTS, nextwrd(obj, wrddef) != Stop);

	return (Ok);
}
///////////////////////////////////////////////////////////////////////////
