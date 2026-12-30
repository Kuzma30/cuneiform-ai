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

/*********************************************************************/
/*                                                                   */
/*     module ABRIS.H -   title module for abris.c and abrtools.c    */
/*                                                                   */
/*********************************************************************/

#include <stdlib.h>

#include "struct.h"
#include "cuthdr.h"
#include "dmconst.h"
#include "func.h"
#include "ligas.h"

/*######## Constants Defenitions : ############*/

inline constexpr auto let_monN = 8;
inline constexpr auto PNL_BINT_INDX = 6;
inline constexpr auto c_rn_bint_idx = 8;

inline constexpr auto LEFT_S = 1;
inline constexpr auto RIGHT_S = 2;
inline constexpr auto TOP_S = 3;
inline constexpr auto BOTTOM_S = 4;

inline constexpr auto PNL_FOR_CONCAVE_BC = 24; // Penalty for "anti" round
//  abris at bottom corner
inline constexpr auto PNL_FOR_CONVEX_BC = 24; // Penalty for round
//  abris at bottom corner
inline constexpr auto PNL_FOR_SERIF_BC = 10; // Penalty for serifical
//  abris at bottom corner
inline constexpr auto ROUND_SIDE_PNL = 80;
inline constexpr auto FUNNEL_PNL = 40;
inline constexpr auto GAP_IN_SIDE_PNL = 20;
inline constexpr auto CONST_VALLY_PNL = 20;

inline constexpr auto BC_SERIF = 1;
inline constexpr auto BC_CONCAVE = 2;
inline constexpr auto BC_CONVEX = 3;
inline constexpr auto BC_STRAIGHT_ANGLE = 4;

inline constexpr auto SMOOTH_FUNC = 0;
inline constexpr auto NOT_FOUND_MON_DECR = 1;
inline constexpr auto FOUND_MON_DECR = 2;
inline constexpr auto NOT_FOUND_MON_INCR = 1;
inline constexpr auto FOUND_MON_INCR = 2;

inline constexpr auto NOT_FOUND_ONE_INT_ZONE = 3;
inline constexpr auto FOUND_ONE_INT_ZONE = 2;
inline constexpr auto FOUND_TWO_INT_ZONE = 1;
inline constexpr auto NOT_FOUND_TWO_INT_ZONE = 0;

inline constexpr auto BOT_MIN_LEFT_S = 2;
inline constexpr auto TOP_MIN_LEFT_S = 3;
inline constexpr auto BOT_MIN_RGHT_S = 3;
inline constexpr auto TOP_MIN_RGHT_S = 3;

inline constexpr auto LIGHT_COMP = 1;
inline constexpr auto SEMI_BOLD_COMP = 2;
inline constexpr auto BOLD_COMP = 3;

inline constexpr auto MEDIUM_LETTER_bdh = 20;
inline constexpr auto TALL_LETTER_bdh = 38;
inline constexpr auto DISTANCED_BASE_LINES = 12;

/****** Global Variables: *************/
thread_local extern char db_pass;
/***** Common variables and functions **********/
/***** State shared by abris.cpp and abrtools.cpp **********/
// Abrises (side profiles) of the cell being analysed and their extrema:
// filled by the abris builders, read by the letter tests.
struct AbrisState
{
    B_LINES bases;                
    int16_t wint;                 // work integer variable
    char let_mon[let_monN];       
    int16_t abriflag;             
    int16_t ncells;               
    int16_t fullh;                
    int16_t midh;                 
    int16_t midw;                 
    int16_t fullw;                
    int16_t cprob;                
    uchar lmax;                   
    uchar lmin1;                  
    uchar lmin2;                  
    uchar lxmax1;                 
    uchar lxmax2;                 
    uchar ljmp;                   
    uchar rmax;                   
    uchar rmin1;                  
    uchar rmin2;                  
    uchar rxmin11;                
    uchar rxmax1;                 
    uchar rxmax2;                 
    uchar rjmp;                   
    uchar lnmid;                  
    uchar tmax;                   
    uchar tmin1;                  
    uchar txmin11;                
    uchar txmax1;                 
    int16_t total_num_black_int;  
    uchar bold_flag;              
    uchar num_lines_of_comp;      
    uchar l_abr[128];             // left abris
    uchar r_abr[128];             // right abris
    uchar top[128];               // top abris
    uchar bot[128];               // bottom abris
    uchar sumh[128];              // sums of black intervals
    uchar linh[128];              // numbers of intervals
    uchar wid[128];               // c_comp widths
    uchar histo[128];             
    uchar histo_max_value;        
};
thread_local extern AbrisState ab;

/********** functions from module ABRTOOLS.C are common use *****************/
uchar a_rb_corner(int16_t);
uchar rb_corner();
uchar round_rb_corner();
uchar new_prob(int16_t penalty);
uchar test_bottom_corner(puchar abris, int16_t *size);
int16_t Let_bint_index(char Let);
int16_t two_int_over_b2(cell *curc, int16_t *loc_2_int);
uchar r_tail(uchar);
int16_t gap_in_side(uchar from, uchar to, uchar code_func, int16_t tresh, uchar *flit);
void get_max_min(puchar func, uchar from, uchar to, puchar fmax, puchar fmin,
		puchar x_fmax, puchar x_fmin);
int16_t make_histo(uchar *array, uchar max_num);
void make_abris(s_glue *GL, cell *cl); //AK. 07.03.97
void make_wid();
void make_left_max();
void make_right_max();
void make_top_max();
uchar constancy_vally_lth(puchar func, uchar from, uchar to, uchar tresh);
uchar monotonous_decrease(puchar func, uchar from, uchar to, puchar last_decr,
		uchar tresh);
uchar monotonous_increase(puchar func, uchar from, uchar to, puchar last_incr,
		uchar tresh);
uchar find_2int_zone(uchar from, uchar to, puchar beg, puchar end);
uchar find_1int_zone(uchar from, uchar to, puchar beg, puchar end);
int16_t top_end_bottom_weights_delta();
void construct_line_by_two_points(uchar x1, uchar y1, uchar x2, uchar y2);
int16_t get_x_coord(uchar y_coord);
uchar test_against_convex(puchar func, uchar from, uchar to);
void make_inter_white_histo();

/******* functions from module ABRIS.C ********************************/
