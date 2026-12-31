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

/*----------------------------------------------------------------------*/
/*	GREY-WIN.C	03.11.1992	Transfere HALFTONE to B/W	*/
/*----------------------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat_defs.h"
#include "crimemory.h"
#include "grey-wnd.h"

// The lines of a grey image come in by grey_to and lie in a ring of 8 pieces
// of memory. By the histogram of what has come the thresholds are set
// (hist_add). In the lines ready for output (grey_from) "korobs" are looked
// for: boxes around connected dark spots. Every box is made black and white
// with a threshold of its own, chosen by how thick the strokes in it are
// (Korob_Factor).

constexpr int MAX_NI = 8192;
constexpr int MAX_NJ = 8192;
constexpr uint16_t N_Bytes_per_ONE_MEM = 64000;
constexpr int N_MEMs = 8;	// a power of 2

/*----------------------------------------------------------------------*/
							//VARIABLES
thread_local static uint16_t	Itek;		//current Line "FROM"
thread_local static uint16_t	I_to;		//current Line "TO"
thread_local static uint16_t	NI, NJ, NI_1, NJ_1, NJ_2;
thread_local static uint16_t	N_Bytes_in_MBIT_Line;		// 2550 -> 319
thread_local static uint16_t	N_Bytes_in_all_MBIT;		// 200 * 319 = 63 800

thread_local static uint16_t	N_Lines_per_1_MEM;	// 64000 / 2550 = 25 (25.098)
thread_local static uint16_t	N_Lines_per_8_MEMs;	// 8 * 25 = 200
thread_local static uint16_t	N_of_TEK_MEM;		// 0 - 7;
thread_local static uint16_t	N_Lines_in_TEK_MEM;
thread_local static uint16_t	N_tek_Line_in_MBIT;

thread_local static bool	Flag_OPEN=false;
			// left max of the histogram, right max and 3/8...7/8 between
thread_local static uchar	Porog_12, Porog_34, Porog_38;
thread_local static uchar	Diapazon_8;		// 1/8 between them
//----------------------------------------------------------------------//
thread_local static int32_t	Hist_tek [256], Hist_glad [256];
/*----------------------------------------------------------------------*/
								//HANDLEs
thread_local static HANDLE	hMem08[N_MEMs];
thread_local static HANDLE	hMBIT;
thread_local static HANDLE	hMREF;
thread_local static HANDLE	hPPMEM;
/*----------------------------------------------------------------------*/
// The reference of a point of the current line where an interval begins
struct KorobRef
{
	int16_t last, next;	// where the neighbour intervals begin
	int16_t down;		// 0: the interval is free, else the last line busy
};
thread_local static uchar	*pMem08 [N_MEMs];			//POINTERs
thread_local static uchar	*pMBIT, *pMBIT_tek;
thread_local static KorobRef	*KR;		// for KOROBS REFERENCES
thread_local static uchar	*pMem_TEK, *pMem_kuda;
thread_local static uchar	**ppMem;	//Array of Pointers to lines
/*----------------------------------------------------------------------*/
							// KOROB VARIABLES
thread_local static uint16_t	Korob_i1;		// ==Itek !!!
thread_local static uint16_t	Korob_i2;		// include this Line
thread_local static uint16_t	Korob_j1, Korob_nj;
thread_local static uint16_t	Korob_Factor;
thread_local static int16_t	Korob_y;
thread_local static uchar	Korob_porog;
/*----------------------------------------------------------------------*/
template <typename... Args>
static void Message (const char *format, Args... args)
{
char	text [199];
	snprintf (text, sizeof (text), format, args...);
	MessageBox (GetFocus(), text, 0, MB_SYSTEMMODAL);
}
/*----------------------------------------------------------------------*/
static HANDLE	Allocate (HANDLE old, uint32_t size, const char *name)
{
	if (old)  Message ("GREY: %s is not free", name);
HANDLE	h = RIMAGEAlloc (size);
	if (!h)  Message ("GREY: no memory for %s", name);
	return h;
}
/*----------------------------------------------------------------------*/
static void	memory_allocation ()
{
	for (HANDLE &h : hMem08)  h = Allocate (h, N_Bytes_per_ONE_MEM, "hMem08");
	hMBIT  = Allocate (hMBIT, N_Bytes_in_all_MBIT, "hMBIT");
	hMREF  = Allocate (hMREF, NJ*sizeof(KorobRef), "hMREF");
	hPPMEM = Allocate (hPPMEM, NI*sizeof(uchar*), "hPPMEM");

	for (int k=0; k<N_MEMs; k++)  pMem08[k] = (uchar*) RIMAGELock (hMem08[k]);
	pMBIT = (uchar*) RIMAGELock (hMBIT);
	KR    = (KorobRef*) RIMAGELock (hMREF);
	ppMem = (uchar**) RIMAGELock (hPPMEM);
}
/*----------------------------------------------------------------------*/
static void	Free (HANDLE &h)
{
	if (h)  RIMAGEFree (h);
	h = 0;
}
/*----------------------------------------------------------------------*/
static void	memory_free ()
{
	for (HANDLE &h : hMem08)  Free (h);
	Free (hMBIT);
	Free (hMREF);
	Free (hPPMEM);
}
/*----------------------------------------------------------------------*/
static void	grey_open_init_MEM ()
{
const uint16_t	N_Bytes_FROM = (NJ + 15) / 16 * 2;
	if (N_Bytes_FROM==0)  Message ("GREY: NBF==%d", N_Bytes_FROM);
	N_Lines_per_1_MEM  = N_Bytes_per_ONE_MEM / N_Bytes_FROM / 8;	// 940301 AL
	N_Lines_per_8_MEMs = N_Lines_per_1_MEM * N_MEMs;	//200

	N_Bytes_in_MBIT_Line = (NJ + 7) / 8;	// 2550 -> 319 => 63800
	N_Bytes_in_all_MBIT = N_Bytes_in_MBIT_Line * N_Lines_per_8_MEMs;

	memory_allocation ();

	for (int k=0; k<NI; k++)  ppMem [k] = NULL;

	memset (pMBIT, 0, N_Bytes_in_all_MBIT);	// ZERO to MBIT
	pMBIT_tek = pMBIT;
	N_tek_Line_in_MBIT = 0;

	N_of_TEK_MEM = 0;
	pMem_TEK = pMem_kuda = pMem08 [0];	// first of 8 MEMs
	N_Lines_in_TEK_MEM = 0;

	Itek = 0;	// for  grey_from  (really it is "I_from")
	I_to = 0;	// for  grey_to
}
/*----------------------------------------------------------------------*/
static void	Korobs_init ()
{
constexpr int16_t	none = 9999;	// OTL: "ERROR" INDICATION

	for (int k=0; k<NJ; k++)  KR [k] = { none, none, none };

	KR [0].next = 1;
	KR [1] = { 0, (int16_t) NJ_1, 0 };
	KR [NJ_1].last = 1;
}
/*----------------------------------------------------------------------*/
void	grey_open (uint16_t H, uint16_t N)
{
	NI = H;		NI_1 = NI - 1;
	NJ = N;		NJ_1 = NJ - 1;	NJ_2 = NJ_1 - 1;

	if (NI>MAX_NI) { Message ("GREY: TOO MANY LINES (%d)", NI); return; }
	if (NJ>MAX_NJ) { Message ("GREY: TOO LONG LINE (%d)", NJ); return; }

	grey_open_init_MEM ();
	Flag_OPEN = true;
	if (NJ>2)  Korobs_init ();	// else no place for boxes
	memset (Hist_tek, 0, sizeof (Hist_tek));
}
/*----------------------------------------------------------------------*/
static void	hist_glad_8_121 ()
{
	memcpy (Hist_glad, Hist_tek, sizeof (Hist_glad));

	for (int n=0; n<8; n++)  {	/* 8 times Swertka with Binom 121 */
	    int32_t	LnC = Hist_glad [0];
	    int32_t	LnR = Hist_glad [1];
	    for (int k=1; k<=254; k++)  {
		const int32_t	LnL = LnC;	/* 0, 1, 2, ..., 252, 253 */
		LnC = LnR;		/* 1, 2, 3, ..., 253, 254 */
		LnR = Hist_glad [k+1];	/* 2, 3, 4, ..., 254, 255 */
		Hist_glad [k] = (LnL + (LnC + LnC) + LnR) / 4;
		}
	    }
}
/*----------------------------------------------------------------------*/
// The maximum of Hist_glad met first on the way from k to the left: nothing
// higher in the next "width" positions. k stops behind it, or at -1.
static int	hist_next_max (int &k, int width)
{
int	Kmax = k;
int32_t	Lmax = 0;
	for (; k>=0; k--)  {
	    if (Hist_glad [k]>=Lmax)  { Kmax = k;  Lmax = Hist_glad [k]; }
	    if (k < Kmax - width)  break;
	    }
	return Kmax;
}
/*----------------------------------------------------------------------*/
		/*┌─────────────────────────────────────────────────────┐*/
		/*│	It works with Hist_glad;			│*/
		/*│ maxR - right max: move from FF to left side, find	│*/
		/*│	maximun and then test it in next 32 positions;	│*/
		/*│ maxL - next max: move from (KmaxR - 32) to left	│*/
		/*│	a) until more then  (LmaxR / 2);  before 22.09	│*/
		/*│	.........more then  (LmaxR * 3/4);  from 22.09	│*/
		/*│	b) then find MONOTON.MINIMUM or INCREASE * 2;	│*/
		/*│	c) then find more then  MONO_MIN * 2;		│*/
		/*│	d) and then find max using the last algoritm,	│*/
		/*│	   using const 16 (instead old 32) from 27.10.92│*/
		/*│.....................................................│*/
		/*│	THE FIRST PROJECT (not used, not tested) -	│*/
		/*│                       see MK-GREY.ABC.		│*/
		/*└─────────────────────────────────────────────────────┘*/
static bool	hist_find_MIN_MAX (int &KmaxL, int &KmaxR)
{
int	k = 255;
	KmaxR = hist_next_max (k, 32);
	if (k<0)  return false;
	/*..............................................................*/
				/* a) until less then  (LmaxR * 3/4);	*/
const int32_t	Lporog_34 = Hist_glad [KmaxR] * 3 / 4;
	while (k>=0 && Hist_glad [k]>=Lporog_34)  k--;
	if (k<=0)  return false;
	/*..............................................................*/
			/* b) then find MONOTON.MINIMUM or INCREASE * 2;*/
int32_t	Ln = Hist_glad [k], Lporog_MM = Ln;
const int32_t	L_incr_2 = Ln*2;
	for (; k>=0; k--)  {
	    Lporog_MM = Ln;
	    Ln = Hist_glad [k];
	    if (Ln>Lporog_MM || Ln>L_incr_2)  break;
	    }
	if (k<=0)  return false;
	/*..............................................................*/
				/* c) then find more then MONO_MIN * 2;	*/
	while (k>=0 && Hist_glad [k]<=Lporog_MM*2)  k--;
	if (k<=0)  return false;
	/*..............................................................*/
				/* d) find max using the last algoritm;	*/
	KmaxL = hist_next_max (k, 16);
	return true;
}
/*----------------------------------------------------------------------*/
static void	hist_MIN_MAX ()
{
int	KmaxL, KmaxR;
	if (!hist_find_MIN_MAX (KmaxL, KmaxR))  { KmaxL = 0;  KmaxR = 0xFF; }

	Porog_12 = (uchar) ((KmaxL + KmaxR) / 2);		// 4/8
	Porog_34 = (uchar) ((KmaxL + KmaxR + KmaxR + KmaxR) / 4);	// 6/8
	Diapazon_8 = (uchar) ((KmaxR - KmaxL) / 8);
	Porog_38 = Porog_12 - Diapazon_8;
}
/*----------------------------------------------------------------------*/
static void	hist_add (const uchar *p, uint16_t N_Lines)
{
int32_t	Hist [256] = {};		// here it is counted faster
	for (int n = N_Lines * NJ; n>0; n--)  Hist [*p++]++;
	for (int k=0; k<256; k++)  Hist_tek [k] += Hist [k];

	hist_glad_8_121 ();
	hist_MIN_MAX ();
}
/*----------------------------------------------------------------------*/
static void	grey_to_memory_monitor ()
{
	ppMem [I_to] = pMem_kuda;
	pMem_kuda += NJ;
	N_Lines_in_TEK_MEM++;
	if ((I_to<NI_1) && (N_Lines_in_TEK_MEM<N_Lines_per_1_MEM))  return;

	hist_add (pMem_TEK, N_Lines_in_TEK_MEM);

	N_of_TEK_MEM = (N_of_TEK_MEM + 1) & (N_MEMs - 1);
	pMem_kuda = pMem_TEK = pMem08 [N_of_TEK_MEM];
	N_Lines_in_TEK_MEM = 0;
}
/*----------------------------------------------------------------------*/
// The lines given away leave MBIT
static void	grey_to_monitor_MBIT ()
{
	if (N_tek_Line_in_MBIT==0)  return;

const uint16_t	n1 = N_tek_Line_in_MBIT * N_Bytes_in_MBIT_Line;
const uint16_t	n2 = N_Bytes_in_all_MBIT - n1;

	memmove (pMBIT, pMBIT + n1, n2);	// SHIFT to begin
	memset (pMBIT + n2, 0, n1);		// ZERO to end
	pMBIT_tek = pMBIT;
	N_tek_Line_in_MBIT = 0;
}
/*----------------------------------------------------------------------*/
uint16_t	grey_to (const uchar *pKogo)
{
	if (!Flag_OPEN)
	   { Message ("GREY TO:\nNOT OPEN %d,%d", I_to, Itek);  return 0; }
	if (I_to==NI)
	   { Message ("GREY TO:\nTOO MANY LINES %d,%d", I_to, Itek);  return 0; }

	memcpy (pMem_kuda, pKogo, NJ);
	grey_to_memory_monitor ();

	I_to++;
			// ┌────────────────────────────────────┐
			// │	READY or NOT  definition:	│
			// │	(for 8 * 25 = 200 Lines)	│
			// │Itek I_to  r o/n f   rd old/new from│
			// │  0, 200)  8 -/8 2  200   0/200  50	│
			// │ 50, 250)  2 2/6 2   50  50/150  50	│
			// │100, 300)  2 2/6 2   50  50/150  50	│
			// │ ..................................	│
			// │900, 975)  2 2/6 2   50  50/150  50	│
			// │925,1000)  2 2/6 6   50  50/150 150	│
			// └────────────────────────────────────┘
uint16_t	n_from = I_to - Itek;		// LAST PORTION: all
	if (I_to!=NI)  {
	    const int	n_need = (Itek==0) ? N_Lines_per_8_MEMs : 6 * N_Lines_per_1_MEM;
	    if (n_from < n_need)  return 0;	// NO READY
	    n_from = 2 * N_Lines_per_1_MEM;	// FIRST or MIDDLE PORTION
	    }
	grey_to_monitor_MBIT ();
	return	n_from;
}
/*----------------------------------------------------------------------*/
// Writes bits one by one from a point of a line of MBIT; those black already
// stay so
class BitWriter
{
public:
	BitWriter (uchar *line, uint16_t j) : p (line + j/8), b (*p), mask (0x80 >> (j & 7)) {}
	~BitWriter ()  { *p = b; }		// WRITE LAST uchar
	void put (bool black)
	{
		if (black)  b |= mask;
		if (mask>>=1)  return;
		*p++ = b;		// WRITE OLD uchar
		b = *p;			// READ NEW uchar
		mask = 0x80;		// NEW MASK
	}
private:
	uchar *p, b, mask;
};
/*----------------------------------------------------------------------*/
// One threshold for the whole box
static void	grey_quant_KOROB_1x1 ()
{
const int	porog = Korob_porog, nj = Korob_nj;	// not thread_local: faster

	for (int i=Korob_i1; i<=Korob_i2; i++)  {
	    BitWriter	bits (pMBIT_tek + (i - Korob_i1)*N_Bytes_in_MBIT_Line, Korob_j1);
	    const uchar	*pkogo = ppMem [i] + Korob_j1;
	    for (int j=0; j<nj; j++)  bits.put (pkogo [j]>=porog);
	    }
}
/*----------------------------------------------------------------------*/
// Thin strokes: points a little lighter than the threshold become black, if
// they are darker than those around (LAPLAS to BLACK ONLY)
static void	grey_quant_KOROB_3x3_VERB ()
{
const int16_t	porog_tek = Korob_porog;
const int16_t	porog_min = porog_tek - Diapazon_8;
const int	nj = Korob_nj, y = Korob_y;

	for (int i=Korob_i1; i<=Korob_i2; i++)  {
	    BitWriter	bits (pMBIT_tek + (i - Korob_i1)*N_Bytes_in_MBIT_Line, Korob_j1);
	    const uchar	*pU = ppMem [i - 1] + Korob_j1;	// UP
	    const uchar	*pC = ppMem [i]     + Korob_j1;	// CENTRE
	    const uchar	*pD = ppMem [i + 1] + Korob_j1;	// DOWN

	    for (int j=0; j<nj; j++, pU++, pC++, pD++)  {
		int16_t	n = *pC;
		if (n>=porog_min && n<porog_tek)  {
		    const int	lapl = 8*n
			- pU[-1] - pU[0] - pU[1]
			- pC[-1]         - pC[1]
			- pD[-1] - pD[0] - pD[1];
		    if (lapl>0)  n += lapl * y / 64;
		    }
		bits.put (n>=porog_tek);
		}
	    }
}
/*----------------------------------------------------------------------*/
// Is any point of the column grey enough for a box
static bool	IsColumnBusy (uint16_t j, uint16_t i1, uint16_t i2)
{
const uchar *const	*lines = ppMem;
const uchar	porog = Porog_38;
	for (int i=i1; i<=i2; i++)
	    if (lines [i] [j]>=porog)  return true;
	return false;
}
/*----------------------------------------------------------------------*/
static bool	IsLineBusy (uint16_t i, uint16_t j1, uint16_t j2)
{
const uchar	*p = ppMem [i];
const uchar	porog = Porog_38;
	for (int j=j1; j<=j2; j++)
	    if (p [j]>=porog)  return true;
	return false;
}
/*----------------------------------------------------------------------*/
constexpr uint16_t	n_glue = 2;	// so many empty columns do not end a box

// The right side of the box, moved RIGHT
static uint16_t	Korob_move_right (uint16_t i1, uint16_t i2, uint16_t j1, uint16_t j2)
{
uint16_t	j = (j2==j1)  ?  (j2 + 1) : (j2 + 1 - n_glue);	// FIRST of NOT
uint16_t	n_j_empty = 0;

	if (j>=NJ_2)  return NJ_2;			// on RIGHT SIDE
	for ( ; j<NJ_1; j++)  {
	    if (IsColumnBusy (j, i1, i2))  { n_j_empty = 0;  continue; }
	    if (j>=NJ_2)  return NJ_2;			// on RIGHT SIDE
	    if (++n_j_empty>n_glue)  break;
	    }
	return j - 1;
}
/*----------------------------------------------------------------------*/
// The left side of the box, moved LEFT; found: there was something there
static uint16_t	Korob_move_left (uint16_t i1, uint16_t i2, uint16_t j1, uint16_t j2, bool &found)
{
uint16_t	j = (j2==j1)  ?  (j1 - 1) : (j1 - 1 + n_glue);	// FIRST of NOT
uint16_t	n_j_empty = 0;

	found = false;
	if (j<=3)  return 1;				// ON LEFT SIDE
	for ( ; j>0; j--)  {
	    if (IsColumnBusy (j, i1, i2))  { found = true;  n_j_empty = 0;  continue; }
	    if (j<=2)  return 1;			// on LEFT SIDE
	    if (++n_j_empty>n_glue)  break;
	    }
	return j + 1;
}
/*----------------------------------------------------------------------*/
// The box of the spot met at the point j of the current line; false: too small
static bool	Korob_calc_BOX (uint16_t j)
{
const uint16_t	i1 = Itek;
uint16_t	i2 = i1, j1 = j, j2 = j;
uint16_t	i_down = I_to - 1;		// for 3x3
	if ((i_down - Itek) > 128)  i_down = Itek + 128;

int	count = 5555;		// of the steps, not to hang
bool	right = true;		// or only down, after a move to the left
	while (true)  {
	    if (right)  {
		j2 = Korob_move_right (i1, i2, j1, j2);
		if ((--count)==0)  break;
		}

	    uint16_t	ii = i2 + 1;		/* moving DOWN	*/
	    while (ii<i_down && IsLineBusy (ii, j1, j2))  ii++;
	    const bool	down = ii>i2 + 1;
	    i2 = ii - 1;
	    if ((--count)==0)  break;

	    if (i2 == Itek + 127)  { i2 = Itek + 99;  break; }	// 100 Lines
	    right = down;
	    if (down)  continue;

	    bool	left;
	    j1 = Korob_move_left (i1, i2, j1, j2, left);
	    if ((--count)==0)  break;
	    if (!left)  break;
	    }
	if (count==0)
	    Message ("GREY ERROR 5555:\nNI=%d  NJ=%d\ni1=%d i2=%d j1=%d j2=%d",
		NI, NJ, i1, i2, j1, j2);

const uint16_t	nj = j2 - j1 + 1;
	if ((nj<=6) && ((i2-i1)<2))  return false;	// for Kor. 2*2

	Korob_i1 = i1;
	Korob_i2 = i2;
	Korob_j1 = j1;
	Korob_nj = nj;
	return true;
}
/*----------------------------------------------------------------------*/
static void	Korob_calc_Factor ()	{			// 07.09.1992
			/* Calculation of Factor by Ndiff and Nblack:	*/
			/*..............................................*/
			/*	NEW: Var-2 27.07.1992:			*/
			/* Ndiff - number of BLACK Points (i,j),	*/
			/*	   for which one or 4 SOSED is WHITE,	*/
			/*	   i.e. has other density about porog;	*/
			/* Factor = (Nblack - Ndiff)*255/Nblack		*/
			/*..............................................*/
			/*	OLD: Var-1 24.07.1992:			*/
			/* Ndiff - number of points (i,j), for each	*/
			/*    or right (i,j+1), or down (i+1,j) SOSED	*/
			/*    has other density about porog;		*/
			/*..............................................*/
			/* Nblack - number of black points (>=porog);	*/
			/*	Var-1: spec.work for RIGHT & DOWN !!!	*/
			/*	Var-2: all black Border is diff !!!!!!	*/
			/* porog: HAND - par_W;  AUTO - Porog_12;	*/
int32_t	LNblack, LNdiff, LNinter;
uint16_t	i1,i2, j1,nj, nj_1;
uint16_t	i, j;
uchar	por_tek;
const uchar	*pU, *pC, *pD;	/* Up, Centre, Down */

	i1 = Korob_i1;	j1 = Korob_j1;
	i2 = Korob_i2;	nj = Korob_nj;	nj_1 = nj - 1;

//////	por_tek = Porog_38;	// before 07.09.1992
	por_tek = Porog_12;	//   from 07.09.1992

	LNdiff = LNblack = 0;

	pC = ppMem [i1] + j1;	/* UP Line: */
	for (j=0; j<nj; j++)
	    if (pC[j]>=por_tek)  {  LNblack++;  LNdiff++;  }

	pC = ppMem [i2] + j1;	/* DOWN Line: */
	for (j=0; j<nj; j++)
	    if (pC[j]>=por_tek)  {  LNblack++;  LNdiff++;  }

	for (i=i1+1; i<i2; i++)  {	/* NB: not including UP & DOWN	*/
	    pU = ppMem [i-1] + j1;
	    pC = ppMem [i]   + j1;
	    pD = ppMem [i+1] + j1;
	    if (pC[0]>=por_tek)    { LNblack++;  LNdiff++; }	/* LEFT	*/
	    if (pC[nj_1]>=por_tek) { LNblack++;  LNdiff++; }   /* RIGHT	*/
	    for (j=1; j<nj_1; j++)  {	/* NB: not including L & R !!!	*/
		if (pC[j]<por_tek)  continue;
		LNblack++;
		if ((pU[j]<por_tek)   ||
		    (pC[j-1]<por_tek) ||
		    (pC[j+1]<por_tek) ||
		    (pD[j]<por_tek))     { LNdiff++;  continue; }
		}   /* FOR J */
	    }	/* FOR I */
/*......................................................................*/
	LNinter = LNblack - LNdiff;
	if (LNblack==0)	 Korob_Factor = 0;	// ???????????????????
		   else  Korob_Factor = (uint16_t) (LNinter*255L/LNblack);
/*......................................................................*/
}
/*----------------------------------------------------------------------*/
// The threshold of the box and the force of the Laplas (Korob_y) by the
// Factor ("more soft Analog of Verblud")
static void	Korob_calc_porog_y ()
{
const int	Factor = Korob_Factor;
				// 50-90:  16 -> 0
	if (Factor<=0x50)	Korob_y = 16;
	else if (Factor<0x90)	Korob_y = (0xA0 - Factor) / 4;
	else			Korob_y = 0;

					// VARIANT   27.10.1002:
					// Factor    Porog   Divider
					// 00 - 70   3/8......	----
					// 70 - A0   3/8 - 6/8	0x10
					// A0 - D0   6/8......	----
					// D0 - E0   6/8 - 4/8	0x20
					// E0 - FF   4/8......	----
int	porog_tek;
	if (Factor<=0x70)
		porog_tek = Porog_38;
	else if (Factor<0xA0)
		porog_tek = Porog_38 + (Factor - 0x70)*Diapazon_8 / 0x10;
	else if (Factor<=0xD0)
		porog_tek = Porog_34;
	else if (Factor<0xE0)
		porog_tek = Porog_34 - (Factor - 0xD0)*Diapazon_8 / 0x20;
	else	porog_tek = Porog_12;
	Korob_porog = (uchar) porog_tek;
}
/*----------------------------------------------------------------------*/
// Finds the box of the spot met at the point j and makes it black and white
static bool	Korob_add (uint16_t j)
{
	if (!Korob_calc_BOX (j))  return false;

	Korob_calc_Factor ();
	Korob_calc_porog_y ();
	if (Korob_Factor<0xA0)	grey_quant_KOROB_3x3_VERB ();
	else	grey_quant_KOROB_1x1 ();
	return true;
}
/*----------------------------------------------------------------------*/
// Frees the intervals whose boxes ended above and glues the like neighbours
static void	Korobs_CLEAR_and_GLUE ()
{
uint16_t	b = 1;			// BASE
	do {
	    if ((KR [b].down!=0) && (KR [b].down < (int16_t) Itek))  KR [b].down = 0;
	    const uint16_t	c = KR [b].next;
	    if (c==NJ_1)  return;
	    if (KR [b].down != KR [c].down)  { b = c;  continue; }

	    const uint16_t	d = KR [c].next;	// both DOWN are EQUAL: GLUE:
	    KR [b].next = d;
	    KR [d].last = b;
	    b = d;
	    } while (b!=NJ_1);
}
/*----------------------------------------------------------------------*/
// The box [c;...) down to i2 begins at the free interval b or to the left
// of it
static void	Korobs_link_left (uint16_t b, uint16_t c, int16_t i2)
{
	if (c>b)  {			// NORMAL CASE: GLUE  b & c:
	    KR [b].next = c;	// (NB: NEXT of c - see Korobs_link_right)
	    KR [c].last = b;
	    KR [c].down = i2;
	    return;
	    }

		// SPECIAL CASE
	//	║			╔═══════════════╗
	//	║z			║a		║b
	//──────╫───────────────────────╫───────────────╫─────────────────────────
	//	║	│c.5	     ???║c.3	│c.1	║c.0'	│d
	//	║	│───────────────║───────────────║───────│
	//	║	│		║	│	║	│
	//	║	│		╚═══════════════╝	│
	//		│		│	│	│	│
	//		│c.6	     ???│c.4	│c.2	│c.0"	│
	//		└───────────────────────────────────────┘

	while (true)  {
	    if (i2 > KR [b].down)  KR [b].down = i2;  // for all cases !
	    if (c==b)  return;			// case c.0

	    const uint16_t	a = KR [b].last;
	    if (c>a)  {				// case c.1 or c.2:
		if (i2 > KR [a].down)  {		// case c.2:
		    KR [a].next = c;		// GLUE  a & c
		    KR [c].last = a;
		    KR [c].next = b;		// GLUE  c & b
		    KR [b].last = c;
		    KR [c].down = i2;
		    }
		return;
		}
	    b = a;				// case  c.3,5  or  c.4,6
	    }
}
/*----------------------------------------------------------------------*/
// The box down to i2, whose last interval begins at c, ends at d: in the free
// interval up to e or to the right of it. Returns the interval to go on from.
static uint16_t	Korobs_link_right (uint16_t c, uint16_t d, uint16_t e, int16_t i2)
{
	if (d<e)  {			// NORMAL CASE: GLUE c/d, d/e:
	    KR [c].next = d;
	    KR [d] = { (int16_t) c, (int16_t) e, 0 };	// free
	    KR [e].last = d;
	    return d;
	    }

		// SPECIAL CASE
	//			╔═══════════════════════════════╗
	//			║e				║f
	//──────────────────────╫───────────────────────────────╫─────────
	//	│c		║		│d.1		║d.3	│d.5
	//	│───────────────║───────────────────────────────║───────│
	//	│		║		│		║	│
	//	│		╚═══════════════════════════════╝	│
	//	│		│		│		│	│
	//	│		│d.0		│d.2		│d.4	│d.6
	//	└───────────────────────────────────────────────────────┘

			// GLUE  c & e	// sic! (for some cases...)
	KR [c].next = e;
	KR [e].last = c;

	while (d!=e)  {				// case d.0: IGNORE d
	    const int16_t	ei2 = KR [e].down;
	    const uint16_t	f = KR [e].next;
	    if (d<f)  {				// case d.1 or d.2:
		if (i2 > ei2)  {			// case d.2:
		    KR [c].next = d;		// GLUE  c & d & f
		    KR [d] = { (int16_t) c, (int16_t) f, ei2 };	// DOWN from 'e' !!!
		    KR [f].last = d;
		    }
		return f;
		}
	    if (i2 > ei2)  {			// case  d.4,6:
		KR [c].next = f;		// GLUE  c & f
		KR [f].last = c;
		}
	    e = f;				// REPEAT, case  d.3,5  too
	    }
	return e;
}
/*----------------------------------------------------------------------*/
	// ┌────────────────────────────────────┐
	// │ Current line contain a number of [)│
	// │ intervals. Used NON-FULL reference	│
	// │ structure, 3 shorts per each busy	│
	// │ elemelt: [+0],[+1]	- references to	│
	// │ LAST & NEXT; [+2] - 'DOWN': if 0,	│
	// │ this interval is free, else it is 	│
	// │ the number of last busy line.	│
	// │    New KOROB included to it. The	│
	// │ simplest case - if KOROB is inter 	│
	// │ free interval. But it can be lefts	│
	// │ from left boundary or rights from 	│
	// │ right boundary of free interval...	│
	// └────────────────────────────────────┘
	// KR:        (a)  b   c   d   e  (f)
	// [0] LAST:  <-   a . . . . . b   e
	// [1] NEXT:   b   e . . . . . f   ->
	// [2] DOWN:  ***  0 (free). .*** ***
	// . . . . . . . . . . . . . . . . . .
static void	Korobs ()
{
	Korobs_CLEAR_and_GLUE ();

const uchar	*pC = ppMem [Itek];
const uchar	porog = Porog_38;
uint16_t	b = 1;			// BASE
	while (b!=NJ_1)  {
	    const uint16_t	e = KR [b].next;
	    if (KR [b].down)  { b = e;  continue; }

	    uint16_t	j = b;		// for free INTERVAL:
	    while (j<e && !(pC [j]>=porog && Korob_add (j)))  j++;
	    if (j>=e)  { b = e;  continue; }
							// KOROB IS FOUND
	    const uint16_t	c = Korob_j1;		// LEFT
	    const uint16_t	d = Korob_j1 + Korob_nj;	// RIGHT
	    Korobs_link_left (b, c, Korob_i2);
	    b = Korobs_link_right (c>b ? c : b, d, e, Korob_i2);
	    }
}
/*----------------------------------------------------------------------*/
void	grey_from (uchar *pKuda)
{
	if (!Flag_OPEN)  return;
	if (Itek>=I_to)  return;
		// Nota Bene: NO WORK on UPPER and DOWN Lines !!!
	if ((Itek!=0) && (Itek!=NI_1) && NJ>2)  Korobs ();

	memcpy (pKuda, pMBIT_tek, N_Bytes_in_MBIT_Line); // WRITE RESULT
	pMBIT_tek += N_Bytes_in_MBIT_Line;
	N_tek_Line_in_MBIT++;

	if (++Itek==NI)  grey_close ();
}
/*----------------------------------------------------------------------*/
void	grey_close ()
{
	memory_free ();
	Flag_OPEN = false;
}
