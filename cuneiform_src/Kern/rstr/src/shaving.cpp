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


/********************************************************************/
/*                                                                  */
/*			S K E L E T O N                             */
/*								    */
/********************************************************************/

# include <stdlib.h>

# include "struct.h"
# include "cuthdr.h"
# include "func.h"
# include "shaving.h"
#include "minmax.h"

/*
 *      C O M M O N   A L G O R I T H M E S   N O T A T I O N :
 *
 *               North
 *
 *          P1   P2   P3
 *  West    P8   P    P4    East
 *          P7   P6   P5
 *
 *               South
 *
 */


# define PP      (IS_PIXEL (x, y))
# define PP1     (IS_PIXEL (x - 1, y - 1))
# define PP2     (IS_PIXEL (x, y - 1))
# define PP3     (IS_PIXEL (x + 1, y - 1))
# define PP4     (IS_PIXEL (x + 1, y))
# define PP5     (IS_PIXEL (x + 1, y + 1))
# define PP6     (IS_PIXEL (x, y + 1))
# define PP7     (IS_PIXEL (x - 1, y + 1))
# define PP8     (IS_PIXEL (x - 1, y))

# define DP      (IS_DELETABLE (x, y))
# define DP4     (IS_DELETABLE (x + 1, y))
# define DP5     (IS_DELETABLE (x + 1, y + 1))
# define DP6     (IS_DELETABLE (x, y + 1))

constexpr auto PATH_LEN = 8;
thread_local static int16_t path_x [PATH_LEN] = { -1,  0,  1,  1,  1,  0, -1, -1 };
thread_local static int16_t path_y [PATH_LEN] = { -1, -1, -1,  0,  1,  1,  1,  0 };

# include <stdio.h>


static int16_t  account_neighbors (int16_t x, int16_t y)
{
    int16_t i;
    int16_t counter;
    int16_t wmod8;
    int16_t Xwrk, Ywrk;

    counter = 0;

    wmod8 = (shave_st.SHAVE_CELL->w+7)>>3;
    for (i = 0; i < PATH_LEN; i++)
    {
        Xwrk=(x+path_x[i]);
		Ywrk=(y+path_y[i]);
		if (
			  Xwrk >= 0 &&
			  Xwrk < shave_st.SHAVE_CELL->w &&
			  Ywrk >= 0 &&
			  Ywrk < shave_st.SHAVE_CELL->h
		   )

	       counter +=
        	 (
			  ((*(shave_st.SHAVE_RASTER + Ywrk * wmod8 + Xwrk /8)
			    & (0x80 >> (Xwrk % 8))) != 0 )

			 ||

			  ((*(shave_st.SHAVE_FLAGS + Ywrk * wmod8 + Xwrk /8)
			    & (0x80 >> (Xwrk % 8))) != 0 )
			 );
	 }

    return (counter);
}

/*
 *   F A S T   P A R A L L E L   T H I N N I N G   A L G O R I T H M
 *            B Y   R I C H A R D   W .   H A L L
 *
 *  1. Determine the deletability of all pixels P = 1.
 *     P is deletable if all of the following hold:
 *
 *     a. 1 < B (x, y) < 7
 *     b. P's 8-heighborhood contains exactly 1
 *        4-connected component (connected set) of ones
 *
 *  2. Delete all deletable pixels except those which satisfy
 *     one of the following:
 *
 *     a. P2 = P6 = 1 and P4 is deletable
 *     b. P4 = P8 = 1 and P6 is deletable
 *     c. P4, P5, P6 are deletable
 */


static int16_t account_connect4_components (int16_t x, int16_t y)
{
    int16_t i;
    int16_t color_changes;
    int16_t prev_color;
    int16_t color;

    color_changes = 0;
    prev_color    = IS_PIXEL (x + path_x [PATH_LEN - 1],
                              y + path_y [PATH_LEN - 1]);

    for (i = 0; i < PATH_LEN; i++)
    {
        color = IS_PIXEL (x + path_x[i], y + path_y[i]);

        if (color != prev_color)
        {
            color_changes++;
            prev_color = color;
        }
    }

    return (color_changes / 2);
}


static int16_t Hall_algorithm (void)
{
    int16_t x, y;
    int16_t deleted_cells = 0;

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    if (PP)
	    {
	    int neighbors = account_neighbors (x, y);

            if (1 < neighbors && neighbors < 7  &&
		account_connect4_components (x, y) == 1)
		    SET_DELETABLE (x, y);
	    }

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    if (DP &&
		!(
		  PP2 && PP6 && DP4
			||
		  PP8 && PP4 && DP6
			||
		  DP6 && DP5 && DP4
		))
		{
		    CLEAR_PIXEL (x, y);
		    deleted_cells++;
		}

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    CLEAR_DELETABLE (x, y);

    return (deleted_cells);
}

/*
 *
 *         T W O - S U B I T E R A T I O N   A L G O R I T H M
 *    B Y   Z I C H E N G   G U O   &   R I C H A R  D   W .   H A L L
 *
 *  P is deleted, iff all of the following conditions
 *  are satisfied.
 *
 *     a. C (x, y) = 1
 *     b. 2 <= N (x, y) <= 3
 *     c. Apply one of the following:
 *        1. (P2 | P3 | ~P5) | P4 = 0 in odd iteration
 *        2. (P6 | P7 | ~P1) & P8 = 0 in even iteration
 *
 *  C (x, y) in condition can be evaluated efficiently by computing:
 *
 *     C (x, y) = ~P2 & (P3 | P4) + ~P4 & (P5 | P6)
 *              + ~P6 & (P7 | P8) + ~P8 & (P1 | P2)
 *
 *     N (x, y) = MIN (N1 (x, y), N2 (x, y))
 *
 *         N1 (x, y) = (P1 | P2) + (P3 | P4) + (P5 | P6) + (P7 | P8)
 *         N2 (x, y) = (P2 | P3) + (P4 | P5) + (P6 | P7) + (P8 | P1)
 *
 */


static int16_t compute_condition_N (int16_t x, int16_t y)
{
    int16_t n1 = (PP1 | PP2) + (PP3 | PP4) + (PP5 | PP6) + (PP7 | PP8);
    int16_t n2 = (PP2 | PP3) + (PP4 | PP5) + (PP6 | PP7) + (PP8 | PP1);
    return (MIN (n1, n2));
}


static int16_t compute_condition_C (int16_t x, int16_t y)
{
    return ((~PP2 & (PP3 | PP4)) + (~PP4 & (PP5 | PP6))
	      + (~PP6 & (PP7 | PP8)) + (~PP8 & (PP1 | PP2)));
}


static int16_t Guo_and_Hall_algorithm (void)
{
    int16_t x, y;
    int16_t iter;
    int16_t deleted_cells = 0;

    for (iter = 1; iter <= 2; iter++)
    {
        for (x = 0; x < WIDTH; x++)
            for (y = 0; y < HEIGHT; y++)
            {
		int16_t n = compute_condition_N (x, y);

                if (PP &&
                    2 <= n && n <= 3 &&
                    ((iter == 1) ?
                    ((PP2 | PP3 | !PP5) | PP4) == 0 :
                    ((PP6 | PP7 | !PP1) & PP8) == 0
                    ) &&
                    compute_condition_C (x, y) == 1
                   )
                SET_DELETABLE (x, y);

            }
    }

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    if (IS_DELETABLE (x, y))
	    {
		CLEAR_PIXEL (x, y);
                CLEAR_DELETABLE (x, y);
		deleted_cells++;
	    }

    return (deleted_cells);
}

/*
 *
 *   S T R I C T L Y   P A R A L L E L   A L G O R I T H M
 *   B Y   A . K A R Z A N O V   &   E . K O M I S S A R C H I K
 */





/*
 *    N A T U R A L   T H I N N I N G   A L G O R I T H M
 *    B Y   A L E X   T A L A L A I
 */

typedef struct
      {
      int16_t   max_neighbors;
      int16_t   min_neighbors;
      const char *string;
      } SHAPE;

thread_local static SHAPE picture_shape [] =
{
    7, 7, "*?.?.?* ",
    6, 6, "*?.?.*  ",
    6, 6, " *.?.?* ",
    5, 5, " *.?.*  ",
    5, 5, "  *?.?* ",
    4, 4, "  *?.*  ",
    4, 4, "   *.?* ",
    3, 2, "   *.*  ",
    3, 3, "    *?* ",
    0, 0
};


static int16_t is_internal (int16_t x, int16_t y)
{
    return (PP & PP2 & PP4 & PP6 & PP8);
}


static int16_t check_shape (int16_t x, int16_t y, const char *sh_string, int16_t offset)
{
    int16_t i, j;

    for (i = 0; i < PATH_LEN; i++)
    {
	j = (i + offset) % PATH_LEN;

	switch (sh_string [j])
	{
	    case ' ':
		if (IS_PIXEL (x + path_x [i], y + path_y [i]))
			return (0);
		break;

	    case '*':
		if (!IS_PIXEL (x + path_x [i], y + path_y [i]))
			return (0);
		break;

	    case '.':
		break;

	    case '?':
		if (!is_internal ((int16_t)(x + path_x [i]), (int16_t)(y + path_y [i])))
			return (0);
		break;
	}
    }

    return (1);
}


static int16_t check_picture (int16_t x, int16_t y)
{
    SHAPE *shape;
    int16_t   neighbors = account_neighbors (x, y);
    int16_t   angle_offset;

    if (!PP || neighbors == 8) return (0);

    for (shape = picture_shape; shape -> string; shape++)
    {
	if (neighbors > shape -> max_neighbors) return (0);
	if (neighbors < shape -> min_neighbors) continue;

	for (angle_offset = 0; angle_offset < 8; angle_offset += 2)
		if (check_shape (x, y, shape -> string, angle_offset))
			return (1);
    }

    return (0);
}


static int16_t Talalai_algorithm (void)
{
    int16_t x, y;
    int16_t deleted_cells = 0;

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    if (check_picture (x, y))
		SET_DELETABLE (x, y);

    for (x = 0; x < WIDTH; x++)
	for (y = 0; y < HEIGHT; y++)
	    if (IS_DELETABLE (x, y))
	    {
		CLEAR_PIXEL (x, y);
                CLEAR_DELETABLE (x, y);
		deleted_cells++;
	    }

    return (deleted_cells);
}


int16_t shaving (int16_t method)
{
    switch (method)
    {
	case 1: return (Guo_and_Hall_algorithm ());
	case 2: return (Talalai_algorithm ());
	case 3: return (Hall_algorithm ());
	default: return -1;
    }
}
