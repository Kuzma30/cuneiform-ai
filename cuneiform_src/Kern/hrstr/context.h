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
#include "struct.h"
#include "lang.h"
#include "ligas.h"
#include "func.h"


/****** Global Variables: *************/
thread_local extern uchar language;

/******* Context Internal Type Definitions: **********/
typedef cell * pCell;
typedef struct din_var {
	cell *C;
	uchar pos; // the version number
	uchar class_; // the kind of symbol : big, small, digit, empty and undef
	uchar first;
	uchar res;
	int16_t est; // current estimation
	int16_t back; // refference to previous element
} dv;
/*######## Constants Defenitions : ############*/
inline constexpr auto APOSTROPH = 0x27;
inline constexpr auto NEG_HALF_SPACE = 0x1e;
inline constexpr auto POS_HALF_SPACE = 0x1f;
inline constexpr auto REGULAR_SPACE = 0x20;
/*** Words types : *****/
inline constexpr auto UINT = 0x01;
#define NUMBER          0x02
#define UPPER           0x04
#define LOWER           0x08
inline constexpr auto AFTERDOT = 0x10;
inline constexpr auto AFTERAPOSTROPHE = 0x20;
inline constexpr auto COMPLEX = 0x40;
inline constexpr auto AFTERDOTCOM = 0x80;
inline constexpr auto BAD_SYM = 1;
inline constexpr auto ALPHANUM = 2;
inline constexpr auto SPEC_SYM = 4;
inline constexpr auto DOT_SPACE = 8;
inline constexpr auto SPEC_SYM_SLASH = 0x10;
inline constexpr auto NOT_EXPECT_DELIM = 0x80;
inline constexpr auto DELIM_WORD_IS_POSSIBLE = 0x01;
inline constexpr auto DELIM_DIG_IS_POSSIBLE = 0x02;
inline constexpr auto DELIM_REGULAR = 0x04;
inline constexpr auto REAL_WORD_DELIM = 0x10;
inline constexpr auto REAL_DIG_DELIM = 0x20;
inline constexpr auto BONUS = 16; // bonus for probability
inline constexpr auto MONUS = 50; // antibonus for probability
inline constexpr auto MONUS1I = 20; // antibonus for 1-i-l case
inline constexpr auto BONUS_SLASH = 30; // bonus or monus for SLASH being between
// two letters
#define MAX_VERS      8             // maximal number of alternatives
#define MAX_PROB      254           // maximal probability of letter
#define MIN_PROB      2             // minimal probability of letter
inline constexpr auto MAX_SYMB = 80; // maximal admissible number of
// symbols in word
inline constexpr auto MAX_NUM_WORDS = (MAX_SYMB/2); // maximum admissible number of
// words in line
#undef COMPLEX_PROT                 /* Complex_word Protocol Flag */
inline constexpr auto COMP_NVAR = 3; // Number of variants in Complex_word
/***** Complex_word --> Types of conserning symbols: *****/
inline constexpr auto L_BIG = 0;
inline constexpr auto L_SMALL = 1;
inline constexpr auto L_NUM = 2;
inline constexpr auto L_UNDEF = 3;
inline constexpr auto L_EMPTY = 4;
/******* Complex_word --> Penalties types: ************/
inline constexpr auto JMP = 35; // Jump penalty (was 25)
inline constexpr auto JMP_SN = 8; // Additional jump penalty
// from small to numeric
inline constexpr auto ADD_JMP_SN = 12; // One more additional jump penalty from small
// to numeric, if small is single version
inline constexpr auto NUM_INC = 5; // Increase numeric power (was 10)
inline constexpr auto SMALL_INC = 3; // Increase small power
/******  Context Penalties:  **********/
inline constexpr auto REFUSE_BOUND = 66; // Refuse boundary for version selection
inline constexpr auto ADM_PROB = 120;
// for vowel letter after 'I'
inline constexpr auto TITLE_JMP = 25; // after dot small letter penalty
inline constexpr auto BON_DIG_CHAR = 50;
inline constexpr auto FRANCH_ART_BONUS = 30;
inline constexpr auto GER_DOUBLE_S_MONUS = 40;
inline constexpr auto SWED_LJU_BONUS = 50;
/********  Irish Name Parsing **********************/
inline constexpr auto NO_IRISH_NAME = 0;
inline constexpr auto CAPITAL_M = 'M';
inline constexpr auto LOWER_A = 'a';
inline constexpr auto LOWER_C = 'c';
inline constexpr auto AFTER_C = 1;
/****** Numeral object Processing Variants *********/
inline constexpr auto CONTINUE_ACTION = 0;
inline constexpr auto NO_ACTION = 1;
/***** Common variables and functions **********/
// The word context.cpp is working on; defined there.
struct WordContext
{
    uchar word_flag;
    int16_t n_ltr;          // number of letters in word
    int16_t roman_sym_num;
    uchar swed_lju_flag;
    uchar fl_beg_irish_name;
};
thread_local extern WordContext wctx;

void vers_to_first_place(cell *A, int16_t nver);
int16_t get_nvers(cell *A, int16_t Let);
int16_t check_numb_2_9(uchar);
int16_t check_numb_0_9(uchar);
int16_t check_upper(uchar);
int16_t check_lower(uchar);
int16_t check_alphanum(uchar);
int16_t check_lowerconson(uchar);
void test_O_and_slash();
int16_t english_context_process(cell* C);
int16_t franch_context_process(cell* C);
int16_t german_context_process(cell* C);
int16_t swedish_context_process(cell* C);
int16_t spanish_context_process(cell* C);
void test_roma_num_sym(cell *C);
void test_irish_name_cur_sym(int16_t Let);
/*========================================================*/

