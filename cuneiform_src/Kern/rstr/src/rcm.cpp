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

// делать кластеризацию в памяти - не делать .ctb
#ifdef NDEBUG
#else
#endif

#include <stddef.h>
#include <vector>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <fcntl.h>
#include "leo.h"
#include "msk.h"
#include "r35.h"
#include "fon.h"
#include "std.h"
#include "rstr.h"
#include "ctb.h"
#include "cstr.h"
#include "ccom.h"
#include "resource.h"
#include "common.h"
#include "lang_def.h"
#include "crling.h"
#include "cline.h"

#include "compat_defs.h"
#include "rcmstate.h"
#include "p2.h"
#include "learnt.h"
#include "bal.h"

#define LOCAL_GREY_CTB "page6666"
#define LOCAL_CTB_NAME "ct666666"
thread_local static char local_grey_ctb[256] = "page6666";
thread_local char local_ctb_name[256] = "ct666666";

thread_local static uint32_t local_ret_error_code = 0;
thread_local static uchar lnOcrPath[256], lnOcrLingPath[256];
static void store_colors(CSTR_line lino);
// Storage of the working memory RSTRInit sets up (cells and rasters, the
// kit, the memory pool); the pointers below are views of it.
thread_local static std::vector<uchar> CellsPageStorage, KitStorage, MemoryPoolStorage;

static uchar *ZeroedStorage(std::vector<uchar> &storage, size_t n) {
	storage.assign(n, 0);
	return storage.data();
}
static void rstr_get_colors(int16_t row, int16_t col, int16_t w, int16_t h,
		int32_t *ColorLtr, int32_t *ColorBack) {
	*ColorBack = 0xFFFFFF;
	*ColorLtr = 0;
}
;
thread_local static void (*my_get_colors)(int16_t row, int16_t col, int16_t w, int16_t h,
		int32_t *ColorLrt, int32_t *ColorBack) = rstr_get_colors;
static int32_t RemoveDustIfPointLine(CSTR_line lin);
// RSTR_CON
int16_t rstr_cont_store1(RecRaster *r, uchar let, uchar nLns, Rect16 *rect,
		uchar IsPrint, uchar Prob, uchar Valid, RecVersions *v, uchar control,
		uchar kegl);
Bool32 rstr_open_cont1(void);
void rstr_close_cont1(void);
// P2_cour
Bool32 TestFontCourier(void);
Bool32 TestFontProtocol(void);
Bool32 p2_msk_init();
void p2_msk_done(void);
// p2_bold
void p2_BoldInit(int);
void p2_BoldGetState(RSTR_Pass2State *state);
void p2_BoldSetState(const RSTR_Pass2State *state);
void p2_BoldBeginLine();
void p2_BoldGetLine(RSTR_Pass2Line *line);
// fontprop
void font_GetState(RSTR_Pass2State *state);
void font_SetState(const RSTR_Pass2State *state);
// what the first pass learnt (RSTR_SaveLearnt)
void p2_BoldSaveLearnt(LearntSaver &save);
void p2_BoldLoadLearnt(LearntLoader &load);
void erect_SaveLearnt(LearntSaver &save);
void erect_LoadLearnt(LearntLoader &load);
void bases_SaveLearnt(LearntSaver &save);
void bases_LoadLearnt(LearntLoader &load);
thread_local extern uchar fon_alphabet_language[3][256];	// acc_tabs.cpp
// the second pass over a line gave up, or began again without the numbers
thread_local static bool pass2_line_odd = false;

// linutil.c
void BaseLineStatisticInit(void);
// MMX_ADDR.C
void set_MMX_addr(void);
void set_all_addr(void);
// from ERECTION.C
// from Acc_tabs.c
void correct_let_tables(void);
// from DFON.DLL
extern void DFon_NewPage(char*);
extern void DFON_Done(void);
// from EVN.DLL
extern Bool32 EVNInitLanguage(const char *tabevn1, const char *tabevn2,
		uchar lang);
extern Bool32 EVNSetLanguage(uchar lang);
extern void EVNSaveLearnt(std::vector<uchar> &bytes);
extern Bool32 EVNLoadLearnt(const uchar *&at, const uchar *end);
extern Bool32 EVNSetAlphabet(char* char_tbl_put_to);
// from PROP.C
extern void prop_init(void);
// from PASS3.C
uchar convert_eng_liga(uchar c);

#define  __KERNEL__
#include "status.h"

// settings of status.h
thread_local StatusSettings status_st;
thread_local static unsigned char spell_check = 0;
thread_local static unsigned char second_english = 0;	// RSTR_Word8_SecondEnglish
thread_local static unsigned char matrix = 0;
thread_local unsigned char language = 3;
thread_local static char user_dict_name[256] = "";
thread_local static unsigned char mmx = 0;
thread_local static unsigned char p2_disable = 0;
#include "func.h"
#include "ligas.h"
#include "alik_rec.h"
#include  "alphabet.h"
#include "linestate.h"
#include "rstrmem.h"
#include "compwork.h"
#include "pagestate.h"

thread_local static Bool32 enable_pass2 = TRUE;
thread_local static Bool32 stop_user = FALSE;
thread_local CompWork cwork;
thread_local PageState page_st;
int16_t text_findstat(char * w);
thread_local uchar string[8192];  /* seen as "union Work string" through cuthdr.h */
thread_local static uchar double_fax; // setup in RSTR_SetOptions
thread_local uchar decode_ASCII_to_[256][4] = {
/*       0      1      2      3      4      5      6      7      8      9      a      b      c      d      e      f  */
/* 0*/"\x00", "\x01", "\x02", "\x03", "\x04", "\x05", "\x06", "\x07", "\x08",
		"\x09", "\x0a", "\x0b", "\x0c", "\x0d", "\x0e", "\x0f",/* 0*/
		/* 1*/"\x10", "\x11", "\x12", "\x13", "\x14", "\x15", "\x16", "\x17",
		"\x18", "\x19", "\x1a", "\x1b", "\x1c", "\x1d", "\x1e", "\x1f",/* 1*/
		/* 2*/"\x20", "\x21", "\x22", "\xb9", "\x24", "\x25", "\x26", "\x27",
		"\x28", "\x29", "\x2a", "\x2b", "\x2c", "\x2d", "\x2e", "\x2f",/* 2*/
		/* 3*/"\x30", "\x31", "\x32", "\x33", "\x34", "\x35", "\x36", "\x37",
		"\x38", "\x39", "\x3a", "\x3b", "\x3c", "\x3d", "\x3e", "\x3f",/* 3*/
		/* 4*/"\x40", "\x41", "\x42", "\x43", "\x44", "\x45", "\x46", "\x47",
		"\x48", "\x49", "\x4a", "\x4b", "\x4c", "\x4d", "\x4e", "\x4f",/* 4*/
		/* 5*/"\x50", "\x51", "\x52", "\x53", "\x54", "\x55", "\x56", "\x57",
		"\x58", "\x59", "\x5a", "\x5b", "\x5c", "\x5d", "\x5e", "\x97", /* 5*/
		/* 6*/"\x60", "\x61", "\x62", "\x63", "\x64", "\x65", "\x66", "\x67",
		"\x68", "\x69", "\x6a", "\x6b", "\x6c", "\x6d", "\x6e", "\x6f",/* 6*/
		/* 7*/"\x70", "\x71", "\x72", "\x73", "\x74", "\x75", "\x76", "\x77",
		"\x78", "\x79", "\x7a", "\x7b", "\x7c", "\x7d", "\x7e", "\x7f",/* 7*/
		/* 8*/"\xc0", "\xc1", "\xc2", "\xc3", "\xc4", "\xc5", "\xc6", "\xc7",
		"\xc8", "\xc9", "\xca", "\xcb", "\xcc", "\xcd", "\xce", "\xcf",/* 8*/
		/* 9*/"\xd0", "\xd1", "\xd2", "\xd3", "\xd4", "\xd5", "\xd6", "\xd7",
		"\xd8", "\xd9", "\xda", "\xdb", "\xdc", "\xdd", "\xde", "\xdf",/* 9*/
		/* a*/"\xe0", "\xe1", "\xe2", "\xe3", "\xe4", "\xe5", "\xe6", "\xe7",
		"\xe8", "\xe9", "\xea", "\xeb", "\xec", "\xed", "\xee", "\xef",/* a*/
		/* b*/"\x7e", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",
		"\x20", "\x20", "\x20", "\x20", "\x21", "\x3f", "\x20", "\x20",/* b*/
		/* c*/"\xB8", "\x20", "\xbf", "\x20", "\x20", "\xaf", "\xb2", "\xa5",
		"\xA8", "\xba", "\x20", "\x20", "\xaa", "\x20", "\x20", "\x20",/* c*/
		/* d*/"\x99", "\x20", "\x20", "\x20", "\x20", "\x22", "\xb4", "\xab",
		"\xbb", "\x20", "\xb3", "\x20", "\x20", "\xa9", "\xae", "\x20",/* d*/
		/* e*/"\xf0", "\xf1", "\xf2", "\xf3", "\xf4", "\xf5", "\xf6", "\xf7",
		"\xf8", "\xf9", "\xfa", "\xfb", "\xfc", "\xfd", "\xfe", "\xff",/* e*/
		/* f*/"\xe4", "\xe4", "\x20", "\x20", "\x20", "\xf2", "\x20", "\xe8",
		"\xe3", "\x20", "\x20", "\x20", "\x20", "\xe0", "\x95", "\x20" /* f*/
};
thread_local uchar decode_rus_ASCII_to_[256][4] = {
/*       0    1      2      3      4      5      6      7      8      9      a      b      c      d      e      f  */
/* 0*/"\x00", "\x01", "\x02", "\x03", "\x04", "\x05", "\x06", "\x07", "\x08",
		"\x09", "\x0a", "\x0b", "\x0c", "\x0d", "\x0e", "\x0f",
		/* 1*/"\x10", "\x11", "\x12", "\x13", "\x14", "\x15", "\x16", "\x17",
		"\x18", "\x19", "\x1a", "\x1b", "\x1c", "\x1d", "\x1e", "\x1f",
		/* 2*/"\x20", "\x21", "\x22", "\xb9", "\x24", "\x25", "\x26", "\x27",
		"\x28", "\x29", "\x2a", "\x2b", "\x2c", "\x2d", "\x2e", "\x2f",
		/* 3*/"\x30", "\x31", "\x32", "\x33", "\x34", "\x35", "\x36", "\x37",
		"\x38", "\x39", "\x3a", "\x3b", "\x3c", "\x3d", "\x3e", "\x3f",
		/* 4*/"\x40", "\x41", "\x42", "\x43", "\x44", "\x45", "\x46", "\x47",
		"\x48", "\x49", "\x4a", "\x4b", "\x4c", "\x4d", "\x4e", "\x4f",
		/* 5*/"\x50", "\x51", "\x52", "\x53", "\x54",
		"\x55",
		"\x56",
		"\x57",
		"\x58",
		"\x59",
		"\x5a",
		"\x5b",
		"\x5c",
		"\x5d",
		"\x5e",
		"\x97",//"\x2d\x2d",
		/* 6*/"\x60", "\x61", "\x62", "\x63", "\x64", "\x65", "\x66", "\x67",
		"\x68", "\x69", "\x6a", "\x6b", "\x6c", "\x6d", "\x6e", "\x6f",
		/* 7*/"\x70", "\x71", "\x72", "\x73", "\x74", "\x75", "\x76", "\x77",
		"\x78", "\x79", "\x7a", "\x7b", "\x7c", "\x7d", "\x7e", "\x7f",
		/* 8*/"\xc0", "\xc1", "\xc2", "\xc3", "\xc4", "\xc5", "\xc6", "\xc7",
		"\xc8", "\xc9", "\xca", "\xcb", "\xcc", "\xcd", "\xce", "\xcf",
		/* 9*/"\xd0", "\xd1", "\xd2", "\xd3", "\xd4", "\xd5", "\xd6", "\xd7",
		"\xd8", "\xd9", "\xda", "\xdb", "\xdc", "\xdd", "\xde", "\xdf",
		/* a*/"\xe0", "\xe1", "\xe2", "\xe3", "\xe4", "\xe5", "\xe6", "\xe7",
		"\xe8", "\xe9", "\xea", "\xeb", "\xec", "\xed", "\xee", "\xef",
		/* b*/"\x7e", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20", "\x20",
		"\x20", "\x20", "\x20", "\x20", "\x21", "\x3f", "\x20", "\x20",
		/* c*/"\xB8", "\x20", "\xbf", "\x20", "\x20", "\xaf", "\xb2", "\xa5",
		"\xA8", "\xba", "\x20", "\x20", "\xaa", "\x20", "\x20", "\x20",
		/* d*/"\x99", "\x20", "\x20", "\x20", "\x20", "\x22", "\xb4", "\xab",
		"\xbb", "\x20", "\xb3", "\x20", "\x20", "\xa9", "\xae", "\x20",
		/* e*/"\xf0", "\xf1", "\xf2", "\xf3", "\xf4", "\xf5", "\xf6", "\xf7",
		"\xf8", "\xf9", "\xfa", "\xfb", "\xfc", "\xfd", "\xfe", "\xff",
		/* f*/"\xe4", "\xe4", "\x20", "\x20", "\x20", "\xf2", "\x20", "\xe8",
		"\xe3", "\x20", "\x20", "\x20", "\x20", "\xe0", "\x95", "\x20" };

thread_local RcmState rcm_st;
thread_local uchar CodePages[PUMA_LANG_TOTAL] = { // 29.08.2000 E.P.
		CSTR_ANSI_CHARSET, // LANG_ENGLISH    0
				CSTR_ANSI_CHARSET, // LANG_GERMAN     1
				CSTR_ANSI_CHARSET, // LANG_FRENCH     2
				CSTR_RUSSIAN_CHARSET, // LANG_RUSSIAN    3
				CSTR_ANSI_CHARSET, // LANG_SWEDISH    4
				CSTR_ANSI_CHARSET, // LANG_SPANISH    5
				CSTR_ANSI_CHARSET, // LANG_ITALIAN    6
				CSTR_RUSSIAN_CHARSET, // LANG_RUSENG     7
				CSTR_RUSSIAN_CHARSET, // LANG_UKRAINIAN  8
				CSTR_RUSSIAN_CHARSET, // LANG_SERBIAN    9
				CSTR_EASTEUROPE_CHARSET, // LANG_CROATIAN   10
				CSTR_EASTEUROPE_CHARSET, // LANG_POLISH     11
				CSTR_ANSI_CHARSET, // LANG_DANISH     12
				CSTR_ANSI_CHARSET, // LANG_PORTUGUESE 13
				CSTR_ANSI_CHARSET, // LANG_DUTCH      14
				CSTR_ANSI_CHARSET, // LANG_DIG        15
				CSTR_RUSSIAN_CHARSET, // LANG_UZBEK	  16 // 01.09.2000 E.P.
				CSTR_RUSSIAN_CHARSET, // LANG_KAZ	      17
				CSTR_RUSSIAN_CHARSET, // LANG_KAZ_ENG    18
				CSTR_EASTEUROPE_CHARSET, // LANG_CZECH	  19
				CSTR_EASTEUROPE_CHARSET, // LANG_ROMAN	  20
				CSTR_EASTEUROPE_CHARSET, // LANG_HUNGAR	  21
				CSTR_RUSSIAN_CHARSET, // LANG_BULGAR	  22
				CSTR_EASTEUROPE_CHARSET, // LANG_SLOVENIAN  23
				BALTIC_CHARSET, // LANG_LATVIAN	  24
				BALTIC_CHARSET, // LANG_LITHUANIAN 25
				BALTIC_CHARSET, // LANG_ESTONIAN	  26
				TURKISH_CHARSET // LANG_TURKISH	  27
		};

thread_local static const char *tab3x5[] = { "rec3.dat", // LANG_ENGLISH   0
		"rec3.dat", // LANG_GERMAN    1
		"rec3.dat", // LANG_FRENCH    2
		"rec3rus.dat", // LANG_RUSSIAN   3
		"rec3.dat", // LANG_SWEDISH   4
		"rec3.dat", // LANG_SPANISH   5
		"rec3.dat", // LANG_ITALIAN   6
		"rec3r&e.dat", // LANG_RUSENG    7
		"rec3rus.dat", // LANG_UKRAINIAN 8
		"rec3rus.dat", // LANG_SERBIAN   9
		"rec3cen.dat", // LANG_CROATIAN  10
		"rec3cen.dat", // LANG_POLISH    11
		"rec3n.dat", // LANG_DANISH    12
		"rec3n.dat", // LANG_PORTUGUESE  13
		"rec3n.dat", // LANG_DUTCH		14
		"rec3.dat", // LANG_DIG			15
		"rec3uzb.dat", // LANG_UZBEK		16	// 01.09.2000 E.P.
		"rec3kaz.dat", // LANG_KAZ			17
		"rec3kaz.dat", // LANG_KAZ_ENG		18
		"rec3cen.dat", // LANG_CZECH		19
		"rec3cen.dat", // LANG_ROMAN		20
		"rec3cen.dat", // LANG_HUNGAR		21
		"rec3rus.dat", // LANG_BULGAR		22
		"rec3cen.dat", // LANG_SLOVENIAN	23
		"rec3blt.dat", // LANG_LATVIAN	    24
		"rec3blt.dat", // LANG_LITHUANIAN  25
		"rec3blt.dat", // LANG_ESTONIAN	26
		"rec3tur.dat" // LANG_TURKISH		27
		};

thread_local static const char *tabevn1[] = { "rec1.dat", // LANG_ENGLISH   0
		"rec1.dat", // LANG_GERMAN    1
		"rec1.dat", // LANG_FRENCH    2
		"rec1rus.dat", // LANG_RUSSIAN   3
		"rec1.dat", // LANG_SWEDISH   4
		"rec1.dat", // LANG_SPANISH   5
		"rec1.dat", // LANG_ITALIAN   6
		"rec1r&e.dat", // LANG_RUSENG    7
		"rec1rus.dat", // LANG_UKRAINIAN 8
		"rec1rus.dat", // LANG_SERBIAN   9
		"rec1cen.dat", // LANG_CROATIAN  10
		"rec1cen.dat", // LANG_POLISH    11
		"rec1n.dat", // LANG_DANISH    12
		"rec1n.dat", // LANG_PORTUGUESE  13
		"rec1n.dat", // LANG_DUTCH       14
		"rec1.dat", // LANG_DIG         15
		"rec1uzb.dat", // LANG_UZBEK		16	// 01.09.2000 E.P.
		"rec1kaz.dat", // LANG_KAZ			17
		"rec1kaz.dat", // LANG_KAZ_ENG		18
		"rec1cen.dat", // LANG_CZECH		19
		"rec1cen.dat", // LANG_ROMAN		20
		"rec1cen.dat", // LANG_HUNGAR		21
		"rec1rus.dat", // LANG_BULGAR		22
		"rec1cen.dat", // LANG_SLOVENIAN	23
		"rec1blt.dat", // LANG_LATVIAN	    24
		"rec1blt.dat", // LANG_LITHUANIAN  25
		"rec1blt.dat", // LANG_ESTONIAN	26
		"rec1tur.dat" // LANG_TURKISH		27
		};
thread_local static const char *tabevn2[] = { "rec2.dat", // LANG_ENGLISH   0
		"rec2.dat", // LANG_GERMAN    1
		"rec2.dat", // LANG_FRENCH    2
		"rec2rus.dat", // LANG_RUSSIAN   3
		"rec2.dat", // LANG_SWEDISH   4
		"rec2.dat", // LANG_SPANISH   5
		"rec2.dat", // LANG_ITALIAN   6
		"rec2r&e.dat", // LANG_RUSENG    7
		"rec2rus.dat", // LANG_UKRAINIAN 8
		"rec2rus.dat", // LANG_SERBIAN   9
		"rec2cen.dat", // LANG_CROATIAN  10
		"rec2cen.dat", // LANG_POLISH    11
		"rec2n.dat", // LANG_DANISH    12
		"rec2n.dat", // LANG_PORTUGUESE	13
		"rec2n.dat", // LANG_DUTCH		14
		"rec2.dat", // LANG_DIG			15
		"rec2uzb.dat", // LANG_UZBEK		16 // 01.09.2000 E.P.
		"rec2kaz.dat", // LANG_KAZ			17
		"rec2kaz.dat", // LANG_KAZ_ENG		18
		"rec2cen.dat", // LANG_CZECH		19
		"rec2cen.dat", // LANG_ROMAN		20
		"rec2cen.dat", // LANG_HUNGAR		21
		"rec2rus.dat", // LANG_BULGAR		22
		"rec2cen.dat", // LANG_SLOVENIAN	23
		"rec2blt.dat", // LANG_LATVIAN	    24
		"rec2blt.dat", // LANG_LITHUANIAN  25
		"rec2blt.dat", // LANG_ESTONIAN	26
		"rec2tur.dat" // LANG_TURKISH		27
		};

thread_local RstrMemory rmem;
thread_local static int32_t kit_size = 65536* 4 ;
thread_local static uint16_t wHeightRC = 0;
thread_local static uint16_t wLowRC = RSTR_ERR_NO;

// Thrown by ErrorExit: abandons the recognition of the current line;
// caught in RSTRRecognizeMain.
struct RstrAbort
{
	int code;
};
[[noreturn]] void ErrorExit(int Code);
void pass3(CSTR_line lin, CSTR_line lino);
void correct_letters_pidx_table(void);
//extern "C" Bool16 matrix_field();
//extern "C" Bool16 not_matrix_field();

//=============== Global data ==============

//uchar language; // setup in RSTR_SetOptions

//=============== External data ==============
//=============== Local data ==============
thread_local static int32_t nResolutionY = 300; // setup in RSTR_SetOptions

//=============== Code implementation ======
thread_local static puchar box_pool = NULL; /* boxes pool for extr_comp */
thread_local static puchar memory_pool = NULL, memory_pool_end = NULL;
extern puchar load_BOX(puchar end);
thread_local static int32_t memory_length;
thread_local LineState cur_line;
thread_local LineMeasures line_ms;

constexpr auto MEMORY = 0x50000; //500000        //0x450000
Bool32 read_rec_file(int16_t lang, puchar pool, puchar * end) {
	uint32_t l;
	int16_t h;
	int32_t size;

#ifndef O_BINARY /* This is defined only in Windows. */
#define O_BINARY 0
#endif

	h = open_data_file(tab3x5[lang], O_RDONLY | O_BINARY);
	if (h == -1) {
		return FALSE;
	}
	size = filelength(h);
	l = read(h, pool, size);
	close(h);
	l = (l + 15) & -16;
	*end = pool + l;
	return TRUE;
}
thread_local static puchar box_pool_save;
// The language whose tables are in the memory pool (and 256 with the second
// language); -1: none. RSTRInit makes the pool anew, so it is reset there.
thread_local static int old_language=-1;
Bool32 trees_load(void) {
	int lang = language;
	if (language >= PUMA_LANG_TOTAL)
		return FALSE;
	if (language == PUMA_LANG_RUSSIAN && status_st.multy_language)
		lang = PUMA_LANG_RUSENG;
	//if( !EVNInitLanguage( tabevn1[lang], tabevn2[lang],language) )
	//   return FALSE;

	if (!read_rec_file((uchar) lang, rmem.box_table, &box_pool))
		return FALSE;
	memset(rmem.box_table, 0, 32);
	box_pool_save = box_pool;
	box_pool = load_BOX(box_pool);
	if (box_pool >= memory_pool_end) // load_BOX does not check the bound
		return FALSE;
	box_pool += (memory_pool - box_pool) & 0xf;
	if (!EVNSetAlphabet(rcm_st.alphabet))
		return FALSE;
	EVNSetLanguage(language);
	correct_let_tables();
	return TRUE;
}

Bool32 trees_load_fict(void) {
	correct_let_tables();
	if (!EVNSetAlphabet(rcm_st.alphabet))
		return FALSE;
	EVNSetLanguage(language);
	return TRUE;
}

// call trees_load_fict() restored standart alphabet

RSTR_FUNC(Bool32) RSTR_IsLanguage(uchar lang)
{
	if(lang<PUMA_LANG_ENGLISH || lang>=PUMA_LANG_TOTAL )
	return FALSE;
	chdir((const char*)(lnOcrPath));
	if(data_file_exists(tabevn1[lang])==-1 )
	return FALSE;
	if(data_file_exists(tabevn2[lang])==-1 )
	return FALSE;
	if(data_file_exists(tab3x5[lang])==-1 )
	return FALSE;
	if(lang==PUMA_LANG_RUSSIAN || lang==PUMA_LANG_RUSENG )
	{
		if( 0 )
		return FALSE;
	}
#ifdef     _USE_SPELLING_
	if( lang==PUMA_LANG_RUSENG )
	{
		if( RLING_IsDictonaryAvailable( PUMA_LANG_RUSSIAN , (pchar)lnOcrLingPath)<1 ||
				RLING_IsDictonaryAvailable( PUMA_LANG_ENGLISH , (pchar)lnOcrLingPath)<1)
		return FALSE;
	}
	else //if( language!=LANG_DIG )
	{
		if( RLING_IsDictonaryAvailable( lang , (pchar)lnOcrLingPath)<1 )
		return FALSE;
	}
#endif
	return TRUE;
}


RSTR_FUNC(Bool32) RSTRInit(void)
{
	local_ret_error_code=0;
	wLowRC = RSTR_ERR_NO;
	page_st.line_number=0;
	rmem.cells = ZeroedStorage(CellsPageStorage, 10*65536+3*R_S);
	rmem.cells_end = rmem.cells + 65536*4;
	// after the cells: two cut-points buffers of 64K (the first is not
	// used any more), three rasters of R_S (only the first is), the ED file
	rmem.cut_points2 = rmem.cells_end + 65536;
	rmem.raster1 = rmem.cut_points2 + 65536;
	rmem.ed_bound = rmem.raster1 + 3*R_S;
	rmem.ed_end = rmem.ed_bound + 65536*4;
	rmem.kit_start = ZeroedStorage(KitStorage, kit_size);
	rmem.kit_curr = rmem.kit_start;
	rmem.kit_end = rmem.kit_start + kit_size;
	page_st.num_of_lines=0;
	page_st.Flag_Courier=FALSE;
	memory_length=MEMORY;
	memory_pool = ZeroedStorage(MemoryPoolStorage, memory_length);
	old_language=-1;	// a new pool: no tables in it yet
	memory_pool_end = (puchar)(memory_pool + memory_length);
	rmem.box_table = memory_pool;
	cell_f()->next =cell_l();
	cell_f()->nextl =cell_l();
	cell_l()->prev =cell_f();
	cell_l()->prevl =cell_f();
#ifdef _USE_FON_
	// готовый шрифт
	if( FONInit(local_grey_ctb)<0 ) {
		//ErrorExit(RSTR_ERR_INTERNAL);
		//return FALSE;
	}
#endif
	chdir((const char*)(lnOcrPath));
#ifdef     _USE_SPELLING_
	if (!RLING_Init( 102, NULL ))
	{
		wLowRC = RSTR_ERR_NOINITRSTR;
		local_ret_error_code=RLING_GetReturnCode();
		fprintf(stderr, "RLING - RSTR_ERR_NOINITRSTR\n");
		return FALSE;
	}
#endif
#ifdef _USE_LEO_
	if( !LEOInit() ) {
		wLowRC = RSTR_ERR_NOINITRSTR;
		fprintf(stderr, "LEO - RSTR_ERR_NOINITRSTR\n");
		return FALSE;
	}
	LEOSetPlatform(LEOGetCPU());
#endif
#ifdef _USE_MSK_
	if( !p2_msk_init() ) {
		wLowRC = RSTR_ERR_NOINITRSTR;
		fprintf(stderr, "MSK - RSTR_ERR_NOINITRSTR\n");
		return FALSE;
	}
#endif
#ifdef SPEC_PROJECT1
	strcpy(decode_rus_ASCII_to_['('],"<");
	strcpy(decode_rus_ASCII_to_['{'],"<");
	strcpy(decode_rus_ASCII_to_['['],"<");
	strcpy(decode_rus_ASCII_to_[left_quocket],"<<");
	strcpy(decode_ASCII_to_['('],"<");
	strcpy(decode_ASCII_to_['{'],"<");
	strcpy(decode_ASCII_to_['['],"<");
	strcpy(decode_ASCII_to_[left_quocket],"<<");
#endif
	return TRUE;
}

RSTR_FUNC(Bool32) RSTRNewPage(int32_t resolutiony, CPAGE_page myPage )
{
#ifdef _USE_FON_
#ifndef _FON_CLU_MEMORY_
	rstr_close_cont();
#endif
#endif
	page_st.line_number=0;
	local_ret_error_code=0;
	status_st.no_linpen=0;
	rcm_st.pass4_in = FALSE;
	wLowRC = RSTR_ERR_NO;
	nResolutionY=resolutiony;
	rmem.kit_curr= rmem.kit_start;
	rmem.kit_end = rmem.kit_curr + kit_size;
	page_st.num_of_lines=0;
	prop_init();
	erect_init_global_tab();
	page_st.Flag_Courier=FALSE;
#ifdef _USE_FON_
#ifndef _FON_CLU_MEMORY_
	if( !rstr_open_cont() )
	{
		wLowRC = RSTR_ERR_INTERNAL;
		return FALSE;
	}
#endif
#endif
#ifdef _USE_CPAGE_
	if( myPage )
	{
		CLINE_container hCLINE=CLINE_GetMainContainer();

		//	if(!LDPUMA_Skip(hUseCLine))
		//    {
		CLINE_line hline;
		CPDLine cpdata;
		hline=CLINE_GetFirstLine(hCLINE);
		if(!hline)
		return TRUE;
		while(hline)
		{
			if(page_st.num_of_lines>=MAX_LINE_COUNT) // Anton 29.05.2001
			break;
			cpdata=CLINE_GetLineData(hline);
			if(!cpdata)
			{
				wLowRC = RSTR_ERR_INTERNAL;
				return FALSE;
			}
			else
			{
				if( (cpdata->Flags & LI_IsTrue) &&
						!(cpdata->Flags & LI_IsAtTable) &&
						(abs(cpdata->Line.Beg_X-cpdata->Line.End_X)>
								abs(cpdata->Line.Beg_Y-cpdata->Line.End_Y)) &&
						(cpdata->Dir==LD_Horiz) )
				{
					page_st.page_lines[page_st.num_of_lines].beg.y=(int16_t)(cpdata->Line.Beg_Y);
					page_st.page_lines[page_st.num_of_lines].beg.x=(int16_t)(cpdata->Line.Beg_X);
					page_st.page_lines[page_st.num_of_lines].end.y=(int16_t)(cpdata->Line.End_Y);
					page_st.page_lines[page_st.num_of_lines].end.x=(int16_t)(cpdata->Line.End_X);
					page_st.page_lines[page_st.num_of_lines].type=HOR_LN;
					page_st.page_lines[page_st.num_of_lines].width=cpdata->Line.Wid10/10;
					page_st.num_of_lines++;
				}
				hline=CLINE_GetNextLine(hline);
			}
		}
		/*    }
		 else
		 {
		 myBlock = CPAGE_GetBlockFirst ( myPage, RLINE_BLOCK_TYPE );
		 while(myBlock)
		 {
		 size = CPAGE_GetBlockData( myPage, myBlock, RLINE_BLOCK_TYPE, &lti, sizeof(LinesTotalInfo));
		 if ( size!=sizeof(LinesTotalInfo) )
		 {
		 wLowRC  = RSTR_ERR_INTERNAL;
		 return FALSE;
		 }

		 myHor = CPAGE_GetBlockFirst ( myPage, (uint32_t)lti.Hor.Lns );
		 while(myHor)
		 {
		 size = CPAGE_GetBlockData( myPage, myHor, (uint32_t)lti.Hor.Lns, &lineinfo, sizeof(lineinfo));
		 if ( size!=sizeof(lineinfo) )
		 {
		 wLowRC  = RSTR_ERR_INTERNAL;
		 return FALSE;
		 }

		 if( (lineinfo.Flags&LI_IsTrue) &&
		 !(lineinfo.Flags&LI_IsAtTable) &&
		 abs(lineinfo.A.x-lineinfo.B.x)>
		 abs(lineinfo.A.y-lineinfo.B.y) )
		 {
		 page_lines[num_of_lines].beg.row=lineinfo.A.y;
		 page_lines[num_of_lines].beg.col=lineinfo.A.x;
		 page_lines[num_of_lines].end.row=lineinfo.B.y;
		 page_lines[num_of_lines].end.col=lineinfo.B.x;
		 page_lines[num_of_lines].type=HOR_LN;
		 page_lines[num_of_lines].width=lineinfo.Thickness;
		 num_of_lines++;
		 }

		 myHor = CPAGE_GetBlockNext ( myPage,myHor, (uint32_t)lti.Hor.Lns );
		 }
		 myBlock = CPAGE_GetBlockNext( myPage, myBlock, RLINE_BLOCK_TYPE );
		 }
		 }*/
	}
#endif
	p2_BoldInit(0);

	BaseLineStatisticInit(); // Nick 26.01.2001

	return TRUE;
}

static Bool rcm_find(int16_t Ax, int16_t Ay, int16_t Bx, int16_t By) {
	int16_t i;
	for (i = 0; i < page_st.num_of_lines; i++) {
		if ((page_st.page_lines[i].type & UNDRLN) && page_st.page_lines[i].beg.x == Ax
				&& page_st.page_lines[i].beg.y == Ay && page_st.page_lines[i].end.x == Bx
				&& page_st.page_lines[i].end.y == By)
			return TRUE;
	}
	return FALSE;
}

RSTR_FUNC(Bool32) RSTR_EndPage( CPAGE_page myPage )
{
	uchar lang=language;
	if( language==PUMA_LANG_RUSSIAN && status_st.langSer)
	lang=PUMA_LANG_SERBIAN;
	if( language==PUMA_LANG_RUSSIAN && status_st.langUkr)
	lang=PUMA_LANG_UKRAINIAN;
	if( language==PUMA_LANG_RUSSIAN && status_st.langBul) // 01.09.2000 E.P.
	lang=PUMA_LANG_BULGAR;

	if( status_st.p2_active==0 )
	{
#ifdef _USE_FON_
#ifndef _FON_CLU_MEMORY_
		if( !p2_disable )
		rstr_close_cont();
#endif
#endif
		enable_pass2=TRUE;
		page_st.line_number=0;
		if( !p2_disable )
		{
#ifdef _USE_FON_
#ifdef _FON_CLU_MEMORY_
			if( FONFontClusters(NULL,NULL,
							NULL,NULL,0,FONCLU_MultiFontRow,NULL,lang)<=0 )
			{
				enable_pass2=FALSE;
				wLowRC = RSTR_ERR_INTERNAL;
				return TRUE;
			}
#else
			if( FONFontClusters(local_ctb_name,local_grey_ctb,
							NULL,NULL,0,FONCLU_MultiFontRow,NULL,lang)<=0 )
			{
				enable_pass2=FALSE;
				wLowRC = RSTR_ERR_INTERNAL;
				return TRUE;
			}
#endif
#endif
		}
		erect_set_global();
		if( !p2_disable )
		{
#ifdef _USE_FON_
			if( FONInit(local_grey_ctb)<=0 )
			{
				ErrorExit(RSTR_ERR_INTERNAL);
				return TRUE;
			}
			// Nick test Couruier font
			page_st.Flag_Courier=TestFontCourier();
			TestFontProtocol();
			{ // Nick & Oleg - test clusters LEO
				int32_t TestFontClusters(void); // p2_cour.c
				TestFontClusters();
			}

#endif
		}
		p2_BoldInit(1);
#ifdef _USE_CPAGE_
		if( myPage )
		{
			int size_line_data=sizeof(DLine);
			CLINE_container hCLINE=CLINE_GetMainContainer();

			//	if(!LDPUMA_Skip(hUseCLine))
			//    {
			CLINE_line hline;
			CPDLine cpdata;
			DLine data;
			hline=CLINE_GetFirstLine(hCLINE);
			if(!hline)
			return TRUE;
			while(hline)
			{
				cpdata=CLINE_GetLineData(hline);
				if(!cpdata)
				{
					wLowRC = RSTR_ERR_INTERNAL;
					return FALSE;
				}
				else
				{
					if( (cpdata->Flags & LI_IsTrue) &&
							!(cpdata->Flags & LI_IsAtTable) &&
							(abs(cpdata->Line.Beg_X-cpdata->Line.End_X)>
									abs(cpdata->Line.Beg_Y-cpdata->Line.End_Y)) &&
							(cpdata->Dir==LD_Horiz) &&
							rcm_find((int16_t)(cpdata->Line.Beg_X),(int16_t)(cpdata->Line.Beg_Y),
									(int16_t)(cpdata->Line.End_X),(int16_t)(cpdata->Line.End_Y)) )
					{
						CLINE_CopyData(&data,cpdata,size_line_data);
						data.Flags |= LI_Used;
						CLINE_SetLineData(hline,(CPDLine)(&data));
					}
					hline=CLINE_GetNextLine(hline);
				}
			}
			/*    }
			 else
			 {
			 myBlock = CPAGE_GetBlockFirst ( myPage, RLINE_BLOCK_TYPE );
			 while(myBlock)
			 {
			 size = CPAGE_GetBlockData( myPage, myBlock, RLINE_BLOCK_TYPE, &lti, sizeof(LinesTotalInfo));
			 if ( size!=sizeof(LinesTotalInfo) )
			 {
			 wLowRC  = RSTR_ERR_INTERNAL;
			 return FALSE;
			 }

			 myHor = CPAGE_GetBlockFirst ( myPage, (uint32_t)lti.Hor.Lns );
			 while(myHor)
			 {
			 size = CPAGE_GetBlockData( myPage, myHor, (uint32_t)lti.Hor.Lns, &lineinfo, sizeof(lineinfo));
			 if ( size!=sizeof(lineinfo) )
			 {
			 wLowRC  = RSTR_ERR_INTERNAL;
			 return FALSE;
			 }

			 if( (lineinfo.Flags&LI_IsTrue) &&
			 (lineinfo.Flags&LI_IsNotAtTable) &&
			 abs(lineinfo.A.x-lineinfo.B.x)>
			 abs(lineinfo.A.y-lineinfo.B.y) &&
			 rcm_find(lineinfo.A.x,lineinfo.A.y,
			 lineinfo.B.x,lineinfo.B.y) )
			 {
			 lineinfo.Flags |= LI_Used;
			 CPAGE_SetBlockData( myPage, myHor, (uint32_t)lti.Hor.Lns, &lineinfo, sizeof(lineinfo));
			 }

			 myHor = CPAGE_GetBlockNext ( myPage,myHor, (uint32_t)lti.Hor.Lns );
			 }
			 myBlock = CPAGE_GetBlockNext( myPage, myBlock, RLINE_BLOCK_TYPE );
			 }
			 }*/
		}
#endif
	} // end if p2_active=0
	else
	{
		if( !p2_disable )
		{
#ifdef _USE_FON_
			FONDone();
			FONEndSnap();
#endif
		}
#ifdef _USE_LEO_
		LEOFreeAlphabets();
#endif
	}
	return TRUE;
}


void save_to_ctb(CSTR_line lino, int32_t type) {
#ifdef _USE_CTB_
	CSTR_rast rst;
	RecVersions ver;
	RecAlt Zero= {0};
	UniVersions uni;
	RecRaster rast;
	Rect16 rect;
	CSTR_rast_attr attr;
	int32_t i;
	int16_t key;
	uchar flags;
	uchar print_type;
	CSTR_attr lattr;

	CSTR_GetLineAttr(lino,&lattr);
	if( type==0 )
	{
		for(rst = CSTR_GetNext(CSTR_GetFirstRaster(lino));rst;rst=CSTR_GetNext(rst))
		{
			if( CSTR_GetCollectionUni(rst,&uni) &&
					CSTR_GetAttr(rst,&attr) &&
					uni.lnAltCnt &&
					!(cur_line.tabcell && uni.lnAltCnt && uni.Alt[0].Liga==liga_exm) &&
					CSTR_GetImage(rst,(uchar*)&rast,CSTR_TYPE_IMAGE_RS ) &&
					(attr.flg&(CSTR_f_let)) &&
					!(attr.dlang_dup&(CSTR_fd_equal|CSTR_fd_alias)) )
			{
				rect.top = attr.row;
				rect.bottom = attr.row+attr.h;
				rect.left = attr.col;
				rect.right = attr.col+attr.w;
				flags=LEO_VALID_FINAL;
				if( attr.flg & CSTR_f_solid )
				flags|=LEO_VALID_LINGVO;
				if( cur_line.alphabet==ALPHA_DIGITAL_TRUE )
				flags|=LEO_VALID_DIGIT;
				print_type = CTB_PRINT_FONT;
				if( attr.font & CSTR_fp_ser )
				print_type |= CTB_PRINT_SERIFIC;
				if( attr.font & CSTR_fp_it )
				print_type |= CTB_PRINT_ITALIC;
				if( attr.font & CSTR_fp_bold )
				print_type |= CTB_PRINT_BOLD;
				if( attr.font & CSTR_fp_gelv )
				print_type |= CTB_PRINT_GELV;
				if( attr.font & CSTR_fp_narrow )
				print_type |= CTB_PRINT_NARROW;
				for(i=0;i<uni.lnAltCnt;i++)
				{
					ver.Alt[i] = Zero;
					ver.Alt[i].Code = uni.Alt[i].Liga;
					ver.Alt[i].Method = uni.Alt[i].Method;
					ver.Alt[i].Prob = uni.Alt[i].Prob;
				}
				ver.lnAltCnt =uni.lnAltCnt;
#ifdef _FON_CLU_MEMORY_
				key = (int16_t)FONStoreRaster(&rast,ver.Alt[0].Code,
						print_type,ver.Alt[0].Prob, flags,page_st.line_number,
						attr.keg,&rect, (uchar)lattr.tab_column/*, lattr.tab_number*/);
#else
				key=rstr_cont_store(&rast,ver.Alt[0].Code,
						0, &rect, print_type,ver.Alt[0].Prob, flags, &ver, 0,
						attr.keg, (uchar)lattr.tab_column, lattr.tab_number);
#endif

				if( key>0 )
				{
					for(i=0;i<uni.lnAltCnt;i++)
					{
						uni.Alt[i].Info =key;
					}
					CSTR_StoreCollectionUni(rst,&uni);
				}
			}
		}
	} // end of type==0
	else
	{ // start of type==1
		for(rst = CSTR_GetNext(CSTR_GetFirstRaster(lino));rst;rst=CSTR_GetNext(rst))
		{
#ifdef _STORE_LETTERS
			rstr_open_cont1();
#endif
			if( CSTR_GetCollection(rst,&ver) &&
					CSTR_GetAttr(rst,&attr) &&
					ver.lnAltCnt &&
					CSTR_GetImage(rst,(uchar*)&rast,CSTR_TYPE_IMAGE_RS ) &&
					(attr.flg&(CSTR_f_let)) )
			{
				rect.top = attr.row;
				rect.bottom = attr.row+attr.h;
				rect.left = attr.col;
				rect.right = attr.col+attr.w;
				flags=LEO_VALID_FINAL;
				if( attr.flg & CSTR_f_solid )
				flags|=LEO_VALID_LINGVO;
				print_type = CTB_PRINT_FONT;
				if( attr.font & CSTR_fp_ser )
				print_type |= CTB_PRINT_SERIFIC;
				if( attr.font & CSTR_fp_it )
				print_type |= CTB_PRINT_ITALIC;
				if( attr.font & CSTR_fp_bold )
				print_type |= CTB_PRINT_BOLD;
				if( attr.font & CSTR_fp_gelv )
				print_type |= CTB_PRINT_GELV;

#ifdef _STORE_LETTERS
				rstr_cont_store1(&rast,ver.Alt[0].Code,
						0, &rect,
						print_type,ver.Alt[0].Prob, flags, &ver, 0,
						attr.keg);
#endif

			}
		}
	} // end of type==1
#endif
	return;
}

RSTR_FUNC(void) RSTR_Save2CTB(CSTR_line lino,int32_t type, int16_t line_num)
{
	CSTR_attr attr;

	CSTR_GetLineAttr(lino,&attr);

	if( attr.Flags & CSTR_STR_Digital )
	cur_line.alphabet=ALPHA_DIGITAL_TRUE;

	if (!(attr.Flags & CSTR_STR_PointSuspension) &&
			( attr.Flags & CSTR_STR_DigitalFuzzy ))
	cur_line.alphabet=ALPHA_DIGITAL;

	if( attr.tab_number )
	cur_line.tabcell= attr.tab_number;

	page_st.line_number = line_num;

	save_to_ctb(lino, type);
}

void CSTR_ligas(CSTR_line lino) {
	CSTR_rast rst = CSTR_GetFirstRaster(lino);
	UniVersions uni;
	uchar c;
	int32_t i, nconv;

	for (rst = CSTR_GetNext(rst); rst; rst = CSTR_GetNext(rst)) {
		if (CSTR_GetCollectionUni(rst, &uni)) {
			for (nconv = i = 0; i < uni.lnAltCnt; i++) {
				c = convert_eng_liga(uni.Alt[i].Liga);
				if (c != uni.Alt[i].Liga) {
					uni.Alt[i].Code[0] = c;
					uni.Alt[i].Code[1] = 0;
					uni.Alt[i].Liga = c;
					nconv++;
				}
			}
			if (nconv)
				CSTR_StoreCollectionUni(rst, &uni);
		}
	}

	return;
}

Bool32 free_line(CSTR_line ln) {
	CSTR_rast rst = CSTR_GetNext(CSTR_GetFirstRaster(ln));
	return (rst == (CSTR_rast) 0);
}

static void set_empty_line(CSTR_line ln) {
	CSTR_attr attrlin = { 0 };
	CSTR_rast rst = CSTR_GetNext(CSTR_GetFirstRaster(ln));

	CSTR_GetLineAttr(ln, &attrlin);

	if (!rst) {
		attrlin.Flags |= CSTR_STR_EMPTY;
		CSTR_SetLineAttr(ln, &attrlin);
	}
	return;
}

Bool copy_cap_drop(CSTR_line lin, CSTR_line lino) {
	CSTR_rast ri, ro;
	CSTR_attr lattr = { 0 };
	CCOM_USER_BLOCK ub;
	CCOM_comp *ci, *co;
	int32_t n;
	UniVersions uvs;
	CSTR_rast_attr attr;

	CSTR_GetLineAttr(lin, &lattr);
	CSTR_SetLineAttr(lino, &lattr);
	CSTR_CopyLine(lino, lin);
	ri = CSTR_GetNext(CSTR_GetFirstRaster(lin));
	ro = CSTR_GetNext(CSTR_GetFirstRaster(lino));
	CSTR_GetCollectionUni(ri, &uvs);
	if (!uvs.lnAltCnt)
		return FALSE;
	strcpy((char*)(uvs.Alt[0].Code), (const char*)(decode_ASCII_to_[uvs.Alt[0].Liga]));
	uvs.Alt[0].Charset = CodePages[language];
	uvs.lnAltCnt = 1;
	CSTR_StoreCollectionUni(ro, &uvs);
	CSTR_GetAttr(ri, &attr);

	ci = CSTR_GetComp(ri);
	attr.keg = (attr.h * 2 / 3);
	if (uvs.Alt[0].Charset == 204 && !attr.language)
		attr.language = PUMA_LANG_RUSSIAN;
	CSTR_SetAttr(ro, &attr);
	co = CSTR_GetComp(ro);
	ub.code = CCOM_UB_CAPDROPLN;
	ub.data = (uchar*) &n;
	if (CCOM_GetUserBlock(ci, &ub))
		CCOM_SetUserBlock(co, &ub);
	return TRUE;
}

// превратить русскую и английскую строки в строку с петлями
void rstr_make_multylang_loops(CSTR_line lino) {
	CSTR_rast rst, dup, dupend, eng, oldeng, start;
	CSTR_attr lattr;

	CSTR_GetLineAttr(lino, &lattr);
	if (lattr.language != PUMA_LANG_RUSENG)
		return;

	for (dup = 0, rst = CSTR_GetNext(CSTR_GetFirstRaster(lino)); rst; rst
			= CSTR_GetNext(rst)) {
		if (!dup) {
			dup = CSTR_GetDup(rst); // начало слова-дубликата
			start = rst;
		}
		dupend = CSTR_GetDupEnd(rst); // конец слова-дубликата
		if (dup && dupend) { // слова-дубликат найдено
			eng = CSTR_InsertRasterDown(start, rst); // dup образовать петлю
			CSTR_CopyRaster(eng, dup);
			if (dup != dupend)
				for (oldeng = CSTR_GetNext(dup); oldeng && oldeng != dupend; oldeng
						= CSTR_GetNext(oldeng)) {
					eng = CSTR_InsertRaster(eng); // dup+1,...,dupend-1
					CSTR_CopyRaster(eng, oldeng);
				}
			if (oldeng == dupend) {
				eng = CSTR_InsertRaster(eng); // dupend конец петли
				CSTR_CopyRaster(eng, oldeng);
			}
			dup = 0;
		}
	}

	return;
}

// превратить строку с петлями в две строки

void rsrt_del_dupes(CSTR_line l) {
	CSTR_rast r;
	CSTR_rast_attr a;
	for (r = CSTR_GetNext(CSTR_GetFirstRaster(l)); r; r = CSTR_GetNext(r)) {
		if (CSTR_GetDup(r)) {
			CSTR_SetDup(r, (CSTR_rast) 0);
			CSTR_GetAttr(r, &a);
			a.dlang_dup = 0;
			CSTR_SetAttr(r, &a);
		}
		if (CSTR_GetDupEnd(r)) {
			CSTR_SetDupEnd(r, (CSTR_rast) 0);
			CSTR_GetAttr(r, &a);
			a.dlang_dup = 0;
			CSTR_SetAttr(r, &a);
		}
	}
	return;
}

Bool32 rstr_rerecog_plusminus(CSTR_line lino) {
	CSTR_rast rst;
	RecVersions vrs;

	rst = CSTR_GetNext(CSTR_GetFirstRaster(lino));
	if (CSTR_GetNext(rst))
		return FALSE;
	CSTR_GetCollection(rst, &vrs);
	if (!vrs.lnAltCnt)
		return FALSE;
	if (!strchr("-+", vrs.Alt[0].Code))
		return FALSE;
	return TRUE;
}

Bool32 rstr_is_plusminus(CSTR_line lino) {
	CSTR_rast rst;
	RecVersions vrs;
	CSTR_attr lattr;

	CSTR_GetLineAttr(lino, &lattr);
	if (lattr.Flags & CSTR_STR_PlusMinus)
		return TRUE;
	rst = CSTR_GetNext(CSTR_GetFirstRaster(lino));
	if (CSTR_GetNext(rst))
		return FALSE;
	CSTR_GetCollection(rst, &vrs);
	if (vrs.lnAltCnt && strchr("+-", vrs.Alt[0].Code)) {
		lattr.Flags |= CSTR_STR_PlusMinus;
		CSTR_SetLineAttr(lino, &lattr);
		return TRUE;
	}
	return FALSE;
}

void rstr_set_kegl(CSTR_line lino) {
	CSTR_rast rst;
	CSTR_rast_attr attr;
	CSTR_attr lattr;

	CSTR_GetLineAttr(lino, &lattr);
	rst = CSTR_GetNext(CSTR_GetFirstRaster(lino));
	CSTR_GetAttr(rst, &attr);
	attr.keg = (uchar) lattr.Ps;
	CSTR_SetAttr(rst, &attr);
	return;
}

Bool32 rstr_bad_recog_line(CSTR_line lout) {
	CSTR_rast rst;
	UniVersions uni;
	int32_t pmax = 0, pav = 0, n = 0, nbad = 0;

	for (rst = CSTR_GetNext(CSTR_GetFirstRaster(lout)); rst; rst
			= CSTR_GetNext(rst)) {
		CSTR_GetCollectionUni(rst, &uni);
		if (uni.lnAltCnt) {
			pav += uni.Alt[0].Prob;
			if (pmax < uni.Alt[0].Prob)
				pmax = uni.Alt[0].Prob;
		} else
			nbad++;
		n++;
	}
	if (!n)
		//return FALSE;
		return TRUE; // Nick 19.03.2001 -Saus032

	pav /= n;
	return (pav < 140 && pmax < 180 || pav < 100 && pmax < 200 && nbad);
}

//int32_t test_count_lines = 0;

RSTR_FUNC(Bool32) RSTRRecognize(
		CSTR_line lin, // pointer to raw string
		CSTR_line lino )
{
	RSTRRecognizeMain(lin, lino);

	RSTR_Save2CTB(lino, 0, page_st.line_number);

	RSTRRecognizePostMain(lin, lino);

	// Andrey (10.06.2003): divided into 3 parts: 1. RSTRRecognizeMain, 2. RSTR_Save2CTB, 3. RSTRRecognizePostMain

	return TRUE;
}

//*********************************************
//* part 1 of RSTRRecognize (before clusters) *
//*********************************************
// again: the line was read as digits and the result is bad, it is to be read as text
static Bool32 recognize_line(CSTR_line lin, CSTR_line lino, CSTR_attr &lattr, bool &again)
{
	int rc;

	if( status_st.multy_language && language==PUMA_LANG_ENGLISH )
	language=PUMA_LANG_RUSSIAN;
	if( status_st.multy_language && language==PUMA_LANG_RUSSIAN )
	{
		CSTR_SetLineAttr (lin, &lattr);
		if( status_st.p2_active )
		correct_let_tables();
	}
	if( status_st.p2_active )
	{
		if( free_line(lino) )
		return TRUE;
		if( !enable_pass2 )
		return TRUE;
	}
	if( lattr.Flags & CSTR_STR_CapDrop )
	{
		page_st.line_number++;
		if( !status_st.p2_active )
		if( !copy_cap_drop(lin, lino) )
		{
			lattr.Flags -= CSTR_STR_CapDrop;
			CSTR_SetLineAttr (lin, &lattr);
			CSTR_SetLineAttr (lino, &lattr);
		}
		return TRUE;
	}
	try
	{
		if( status_st.p2_active )
		{
			if( stop_user )
			ErrorExit(RSTR_ERR_USERBREAK);
		}
		stop_user = FALSE;
		rmem.kit_curr= rmem.kit_start;
		rmem.kit_end = rmem.kit_curr + kit_size;

		cur_line.ResetAttributes();
		status_st.enable_table_recog=FALSE;
		page_st.line_number++;
		line_ms.erection_inc=0;
		rcm_st.valid_word_number=0;
		if( page_st.line_number==1 )
		{
			page_st.nIncline = page_st.nPageIncline;
		}
		if( !status_st.spec_camera )
		{
			CSTR_UnpackLine(lin);
			if( status_st.p2_active )
			CSTR_UnpackLine(lino);
		}
		bool ready=false;
		if( (lattr.Flags & CSTR_STR_PlusMinus) ||
				(lattr.Flags & CSTR_STR_ReadyResults) )
		{
			if( !status_st.p2_active )
			CSTR_CopyLine(lino,lin);
			if( rstr_is_plusminus(lin) &&
					(lattr.Flags & CSTR_STR_ReadyResults) )
			{
				rstr_set_kegl(lino);
			}
			ready = rstr_rerecog_plusminus(lin);
			if( !ready && !status_st.p2_active )
				CSTR_ClearLine(lino,-16000,32000);
		}
		if( !ready )
		{
			pass3( lin, lino ); // recognize
			if( (lattr.Flags & (CSTR_STR_Digital |CSTR_STR_DigitalFuzzy )) &&
					rstr_bad_recog_line(lino) )
			{
				CSTR_DeleteLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_SAVE));
				CSTR_DeleteLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_ENGOUT));
				CSTR_DeleteLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_ENG));
				CSTR_DeleteLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_PASS2));
				CSTR_ClearLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_MAINOUT),-16000,32000);

				if( lattr.Flags & CSTR_STR_Digital )
				lattr.Flags -= CSTR_STR_Digital;
				if( lattr.Flags & CSTR_STR_DigitalFuzzy )
				lattr.Flags -= CSTR_STR_DigitalFuzzy;
				CSTR_SetLineAttr (lin, &lattr);
				page_st.line_number--;
				cur_line.rerecog=TRUE;
				pass2_line_odd=true;
				again=true; // recognize
				return TRUE;
			}
			// Nick 14.05.2001
			// удалить мелочь, если есть точечные линии
			RemoveDustIfPointLine( lino );
		}

		set_empty_line(lino);
		store_colors(lino);

		if( !status_st.spec_camera )
		{
			CSTR_PackLine(lin);
		}

		return TRUE;
	}
	catch (const RstrAbort &abort)
	{
		rc = abort.code;
		pass2_line_odd=true;
		if( rc == RSTR_ERR_NOPLACE ) // can be warning
			return TRUE;
		stop_user =( rc==RSTR_ERR_USERBREAK );
		wLowRC = rc;
		set_empty_line(lino);
		return FALSE;
	}
}

RSTR_FUNC(Bool32) RSTRRecognizeMain(
		CSTR_line lin, // pointer to raw string
		CSTR_line lino )
{
	CSTR_attr lattr= {0};

	//test_count_lines++;
	p2_BoldBeginLine();
	p2_BeginLine();
	pass2_line_odd=false;

	local_ret_error_code=0;
	cur_line.BL=FALSE;
	cur_line.handfragment=FALSE;
	cur_line.rerecog=FALSE;
	CSTR_GetLineAttr (lin, &lattr);
	cur_line.rerecog=FALSE;
	bool again;
	Bool32 rc;
	do
	{
		again=false;
		rc=recognize_line(lin, lino, lattr, again);
	} while( again );
	return rc;
}

//********************************************
//* part 3 of RSTRRecognize (after clusters) *
//********************************************
RSTR_FUNC(Bool32) RSTRRecognizePostMain(
		CSTR_line lin, // pointer to raw string
		CSTR_line lino )
{
	CSTR_attr lattr= {0};

	CSTR_GetLineAttr (lin, &lattr);

	if( !p2_disable )
	{
#ifdef _USE_FON_
		if( !status_st.p2_active )
		{
			CSTR_ligas(lino);
		}
#endif
	}

	if( !status_st.p2_active )
	{
		rstr_make_multylang_loops(lino);
		CSTR_DeleteLine(CSTR_GetLineHandle(lattr.number, CSTR_LINVERS_ENGOUT));
		rsrt_del_dupes(lino);
	}

	if( !status_st.spec_camera )
	{
		CSTR_PackLine(lino);
	}
	CSTR_GetLineAttr (lino, &lattr);
	lattr.pageSkew2048=page_st.nPageIncline;
	lattr.ResolutionY=(int16_t)nResolutionY;
	if( status_st.fax1x2 )
	lattr.Flags |= CSTR_STR_Fax100x200;
	if( matrix )
	lattr.Flags |= CSTR_STR_Matrix;
	CSTR_SetLineAttr (lino, &lattr);
	return TRUE;
}


RSTR_FUNC(void) RSTRDone(void)
{
	std::vector<uchar>().swap(CellsPageStorage);
	std::vector<uchar>().swap(KitStorage);
	std::vector<uchar>().swap(MemoryPoolStorage);
	rmem = RstrMemory();
	memory_pool = NULL;
	if( !p2_disable )
	{
#ifdef _USE_FON_
#ifndef _FON_CLU_MEMORY_
		rstr_close_cont();
#endif
#ifdef _STORE_LETTERS
		rstr_close_cont1();
#endif
		FONDone();
#endif
	}
#ifdef     _USE_SPELLING_
	RLING_Done();
#endif
#ifdef _USE_LEO_
	LEODone();
#endif
	p2_msk_done();
	return;
}


void ErrorExit(int Code) {
	throw RstrAbort {Code};
}


////// OLEG for PUMA
RSTR_FUNC(Bool32) RSTR_Init(uint16_t wHightCode, Handle hStorage)
{
	wHeightRC = wHightCode;
	wLowRC = RSTR_ERR_NO;
	return RSTRInit();
}

RSTR_FUNC(Bool32) RSTR_Done(void)
{
	RSTRDone();
	wLowRC = RSTR_ERR_NO;
	wHeightRC=0;
	return TRUE;
}

RSTR_FUNC(uint32_t) RSTR_GetReturnCode(void)
{
	if( wLowRC == RSTR_ERR_NO )
	return 0;

	return (wHeightRC<<16)|(wLowRC-RSTR_ERR_MIN);
}


RSTR_FUNC(Bool32) RSTR_NewPage(int32_t resolutiony, CPAGE_page Page)
{
	return RSTRNewPage( resolutiony, Page);
}

Bool32 Reload_lang_vocs(uchar lang) {
#ifdef     _USE_SPELLING_
	//if( lang==LANG_DIG )
	//    return TRUE;
	RLING_UnloadDictonary();
	if( lang == PUMA_LANG_RUSENG )
	lang = PUMA_LANG_RUSSIAN;
	if ( !RLING_LoadDictonary( lang , (pchar)lnOcrLingPath) )
	{
		wLowRC = RSTR_ERR_NOINITRSTR;
		local_ret_error_code=RLING_GetReturnCode();
		return FALSE;
	}
#endif
	return TRUE;
}

Bool32 Reload_lang_vocs_aux(uchar lang) {
#ifdef     _USE_SPELLING_
	//if( language==LANG_DIG )
	//    return TRUE;
	RLING_UnloadSecDictonary();
	if( lang == PUMA_LANG_RUSSIAN || lang == PUMA_LANG_ENGLISH )
	{
		if ( !RLING_LoadSecDictonary( lang , (pchar)lnOcrLingPath) )
		{
			wLowRC = RSTR_ERR_NOINITRSTR;
			local_ret_error_code=RLING_GetReturnCode();
			return FALSE;
		}
	}
#endif
	return TRUE;
}

RSTR_FUNC(Bool32) RSTR_SetOptions (RSTR_Options *opt)
{
	char *p;
	int i;
	Bool32 ret=TRUE;
	uchar slanguage;

	if( opt->language )
	{
		p=opt->szAlphaString;
		for(i=0;i<256;i++)
		if( rcm_st.alphabet[i] )
		*p++ =(char)i;
		*p=0;
	}
	else if( opt->Alphabet )
	{
		p=opt->szAlphaString;
		for(i=0;i<256;i++)
		if( opt->Alphabet[i] )
		*p++ =(char)i;
		*p=0;
	}
	language = opt->language;
	page_st.nPageIncline=(int16_t)opt->pageSkew2048;
	page_st.actual_resolution=300;
	nResolutionY=page_st.actual_resolution;
	page_st.current_fragment=0;
	status_st.fax1x2=0;
	double_fax=status_st.fax1x2;
	cur_line.ResetAttributes();
	cur_line.rerecog=FALSE;
	status_st.langSer=status_st.langUkr=status_st.langBul=0; // langBul 01.09.2000 E.P.

	if( mmx )
	set_MMX_addr();
	else
	set_all_addr();
	chdir((const char*)(lnOcrPath));
	status_st.multy_language=FALSE;
	slanguage=language;

	if( language==PUMA_LANG_RUSENG )
	{
		language = PUMA_LANG_RUSSIAN;
		status_st.multy_language=TRUE;
	}
	if( language==PUMA_LANG_UKRAINIAN )
	{
		language = PUMA_LANG_RUSSIAN;
		status_st.langUkr =TRUE;
	}
	if( language==PUMA_LANG_SERBIAN )
	{
		language = PUMA_LANG_RUSSIAN;
		status_st.langSer =TRUE;
	}
	if( language==PUMA_LANG_BULGAR ) // 01.09.2000 E.P.
	{
		language = PUMA_LANG_RUSSIAN;
		status_st.langBul =TRUE;
	}
	// Ukrainian, Serbian or Bulgarian with English: the tables and the
	// two-language reading of Russian with English (rus+eng is RUSENG)
	if( second_english && language==PUMA_LANG_RUSSIAN && slanguage!=PUMA_LANG_RUSSIAN )
		status_st.multy_language=TRUE;

	// Every page starts as the first of a session does (and so as in the CLI,
	// one page a process): the classifiers MSK and R35 with no alphabet (the
	// fields of a page set theirs, and the next page kept the last one) and
	// the tables of the language read again (the dictionaries, only when the
	// language changes).
	{
		char none[256] = {};
		MSKSetAlphabet(none);
		R35SetAlphabet(none);
	}
	if( !trees_load() )
	{
		wLowRC = RSTR_ERR_NOINITRSTR;
		return FALSE;
	}
	if( old_language!=opt->language + (status_st.multy_language ? 256 : 0) )
	{
		if( !Reload_lang_vocs(slanguage) )
		{
			wLowRC = RSTR_ERR_NOINITRSTR;
			return FALSE;
		}
		if( language==PUMA_LANG_RUSSIAN && status_st.multy_language )
		{
			if( !Reload_lang_vocs_aux(PUMA_LANG_ENGLISH) )
			{
				wLowRC = RSTR_ERR_NOINITRSTR;
				return FALSE;
			}
		}
	}
	if( language== PUMA_LANG_RUSSIAN )
	{
		status_st.cuts_glues_methode = 1;
		status_st.cuts_point_methode = 1;
	}
	else
	{
		status_st.cuts_glues_methode = 0;
		status_st.cuts_point_methode = 0;
	}
	old_language=opt->language + (status_st.multy_language ? 256 : 0);
	trees_load_fict();
	return ret;
}


RSTR_FUNC(void) RSTR_GetPass2State(RSTR_Pass2State *state)
{
	memset(state,0,sizeof(*state));
	state->line=page_st.line_number;
	state->incline=page_st.nIncline;
	state->pageIncline=page_st.nPageIncline;
	state->language=language;
	state->wordLanguage=p2_GetWordLanguage(page_st.line_number);
	state->wordFont=p2_GetWordFont();
	font_GetState(state);
	state->pageLines=page_st.num_of_lines;
	p2_BoldGetState(state);
}

RSTR_FUNC(void) RSTR_SetPass2State(const RSTR_Pass2State *state)
{
	page_st.line_number=(int16_t)state->line;
	page_st.nIncline=(int16_t)state->incline;
	page_st.nPageIncline=(int16_t)state->pageIncline;
	language=(uchar)state->language;
	p2_SetWordLanguage(state->line,state->wordLanguage);
	p2_SetWordFont(state->wordFont);
	font_SetState(state);
	p2_BoldSetState(state);
}

RSTR_FUNC(Bool32) RSTR_SamePass2State(const RSTR_Pass2State *a, const RSTR_Pass2State *b)
{
	return memcmp(a,b,offsetof(RSTR_Pass2State,thick))==0;
}

RSTR_FUNC(void) RSTR_GetPass2Line(RSTR_Pass2Line *line)
{
	p2_BoldGetLine(line);
	line->askedFont=p2_AskedWordFont();
	line->setsFont=p2_LeftWordFont();
	line->whole=!pass2_line_odd;
}

// (page_st.page_lines apart: there are num_of_lines of them)
template<class F> static void page_learnt(F &&value)
{
	value(page_st.line_number);
	value(page_st.current_fragment);
	value(page_st.nIncline);
	value(page_st.nPageIncline);
	value(page_st.actual_resolution);
	value(page_st.Flag_Courier);
	value(page_st.num_of_lines);
	value.raw(page_st.page_lines,MAX(0,MIN(page_st.num_of_lines,MAX_LINE_COUNT))*sizeof(page_st.page_lines[0]));
	value(nResolutionY);
	value(enable_pass2);
	value(prop_st);
	value(fon_alphabet_language);	// (of the languages read before, too)
}

RSTR_FUNC(void) RSTR_SaveLearnt(std::vector<uchar> &bytes)
{
	LearntSaver save(bytes);
	page_learnt(save);
	erect_SaveLearnt(save);
	p2_BoldSaveLearnt(save);
	bases_SaveLearnt(save);
	RSTR_Pass2State state;
	RSTR_GetPass2State(&state);
	save(state);
	BAL_SaveLearnt(bytes);
	FONSaveLearnt(bytes);
	LEOSaveLearnt(bytes);
	EVNSaveLearnt(bytes);
}

RSTR_FUNC(Bool32) RSTR_LoadLearnt(const uchar *bytes, size_t size)
{
	const uchar *at=bytes, *end=bytes+size;
	LearntLoader load(at,end);
	page_learnt(load);
	erect_LoadLearnt(load);
	p2_BoldLoadLearnt(load);
	bases_LoadLearnt(load);
	RSTR_Pass2State state;
	load(state);
	if( !load.ok() || !BAL_LoadLearnt(at,end) || !FONLoadLearnt(at,end) || !LEOLoadLearnt(at,end)
		|| !EVNLoadLearnt(at,end) )	// (after LEO, which sets its alphabet)
		return FALSE;
	RSTR_SetPass2State(&state);
	// as RSTR_EndPage of the first pass: no more letters are stored
#if defined _USE_FON_ && !defined _FON_CLU_MEMORY_
	if( !p2_disable )
		rstr_close_cont();
#endif
	status_st.p2_active=1;
	return TRUE;
}

RSTR_FUNC(Bool32) RSTR_Recog (CSTR_line lini, CSTR_line lino)
{
	return RSTRRecognize( lini, lino);
}


RSTR_FUNC(Bool32) RSTR_RecogOneLetter (RecRaster *Rs,uchar Language,RecVersions *Vs)
{
	extern Bool32 RecogLEOcap(RecRaster *Rs,uchar Language,RecVersions *Vs);
	return RecogLEOcap(Rs,Language,Vs);
}

RSTR_FUNC(Bool32) RSTR_RecogOneLetter_all (RecRaster *Rs,char *letters,RecVersions *Vs,int32_t nType)
{
	extern Bool32 RecogLEOall(RecRaster *Rs,RecVersions *Vs,int32_t nType);
	extern Bool32 RecogLEO_SetAlphabet(char *letters);
	RecogLEO_SetAlphabet(letters);
	return RecogLEOall(Rs,Vs,nType);
}





///////////////////////////////////////

//////////////////////////////////////////


RSTR_FUNC(Bool32) RSTR_SetSpecPrj(uchar nSpecPrj)
{
	status_st.db_special_project = nSpecPrj;
	return TRUE;
}


RSTR_FUNC(Bool32) RSTR_SetImportData (uint32_t dwType, const void * pData)
{
	wLowRC = RSTR_ERR_NO;
#define CASE_DATA(a,b,c)        case a: c = *(b *)pData; break
#define CASE_PDATA(a,b,c)       case a: c = (b)pData; break
#define CASE_ADATA(a,c) case a: strcpy(c,(char *)pData); break

	switch(dwType)
	{
		case RSTR_Word8_Language:
		language=*(uchar*)pData;
		status_st.multy_language=FALSE;
		if( language==PUMA_LANG_RUSENG )
		{
			language= PUMA_LANG_RUSSIAN;
			status_st.multy_language=TRUE;
		}
		if( language==PUMA_LANG_SERBIAN )
		{
			language= PUMA_LANG_RUSSIAN;
			status_st.langSer=TRUE;
		}
		if( language==PUMA_LANG_UKRAINIAN )
		{
			language= PUMA_LANG_RUSSIAN;
			status_st.langUkr=TRUE;
		}
		if( language==PUMA_LANG_BULGAR ) // 01.09.2000 E.P.
		{
			language= PUMA_LANG_RUSSIAN;
			status_st.langBul=TRUE;
		}
		if( second_english && language==PUMA_LANG_RUSSIAN &&
			(status_st.langUkr || status_st.langSer || status_st.langBul) )
			status_st.multy_language=TRUE;

		break;
		CASE_DATA( RSTR_Word8_SecondEnglish,uchar ,second_english);
		CASE_DATA( RSTR_Word16_Resolution ,uint16_t,page_st.actual_resolution);
		CASE_DATA( RSTR_Word8_Fax1x2,uchar ,status_st.fax1x2);
		CASE_DATA( RSTR_Word8_P2_disable,uchar ,p2_disable);
		CASE_DATA( RSTR_Word8_Matrix,uchar ,matrix);
		CASE_DATA( RSTR_Word8_P2_active,uchar ,status_st.p2_active);
		CASE_DATA( RSTR_Word8_Spell_check,uchar ,spell_check);
		CASE_DATA( RSTR_Word8_spec_camera,uchar ,status_st.spec_camera);
		CASE_DATA( RSTR_Word8_spec_nolinpen,uchar ,status_st.no_linpen);
		CASE_ADATA(RSTR_pchar_user_dict_name ,user_dict_name);
		case RSTR_OcrPath:
		strcpy((char*)(lnOcrPath),(char *)pData);
		strcpy((char*)(lnOcrLingPath),(char *)pData);
		/*strcat(lnOcrLingPath,"\\BIN\\");*/
		strcat((char*)(lnOcrLingPath), "/");
		break;
		case RSTR_Word8_mmx:
		mmx=*(uchar*)pData;
		if( mmx )
		set_MMX_addr();
		else
		set_all_addr();
		break;
		case RSTR_pchar_temp_dir:
		{
			char tmp_dir[256] = "";
			char* tmp_ctb_name = strrchr(local_ctb_name, '/');
			char* tmp_gray_name = strrchr(local_grey_ctb, '/');
			char tmp_ctb[256] = "";
			char tmp_gray[256] = "";
			if (strlen((char*)pData) > 256)
			{
				wLowRC = RSTR_ERR_VALUE;

				return FALSE;
			}

			strcpy(tmp_dir, (char *)pData);

			if( tmp_dir[strlen(tmp_dir)-1]!='/' )
			{
				if (strlen(tmp_dir) < 255)
				strcat(tmp_dir,"/");
				else
				{
					wLowRC = RSTR_ERR_VALUE;

					return FALSE;
				}
			}

			if (!tmp_ctb_name)
			tmp_ctb_name = local_ctb_name;
			else
			tmp_ctb_name++;

			if (!tmp_gray_name)
			tmp_gray_name = local_grey_ctb;
			else
			tmp_gray_name++;

			if (MAX(strlen(tmp_ctb_name), strlen(tmp_gray_name)) + strlen(tmp_dir) > 256)
			{
				wLowRC = RSTR_ERR_VALUE;

				return FALSE;
			}

			strcpy(tmp_ctb, tmp_ctb_name);
			// strcpy(local_ctb_name, tmp_dir);
			// strcat(local_ctb_name, tmp_ctb);

			strcpy(tmp_gray, tmp_gray_name);
			// strcpy(local_grey_ctb, tmp_dir);
			// strcat(local_grey_ctb, tmp_gray);
			/*
			 strcpy(local_ctb_name,(char *)pData);
			 if( local_ctb_name[strlen(local_ctb_name)-1]!='\\' )
			 strcat(local_ctb_name,"\\");
			 strcat(local_ctb_name,LOCAL_CTB_NAME);
			 strcpy(local_grey_ctb,(char *)pData);
			 if( local_grey_ctb[strlen(local_grey_ctb)-1]!='\\' )
			 strcat(local_grey_ctb,"\\");
			 strcat(local_grey_ctb,LOCAL_GREY_CTB);
			 strcpy(windows_tmp_dir,(char *)pData);
			 */
			break;

		}
		case RSTR_FNIMP_GETCOLORS:
		my_get_colors=(void (*)(short int, short int, short int, short int, int32_t*, int32_t*))((void*)pData);
		break;
		case RSTR_CTB_BASE_NAME:
		if (strlen((char*)pData) > 256)
		{
			wLowRC = RSTR_ERR_VALUE;

			return FALSE;
		}

		strcpy(local_ctb_name,(char *)pData);
		break;
		case RSTR_CTB_GRAY_NAME:
		if (strlen((char*)pData) > 256)
		{
			wLowRC = RSTR_ERR_VALUE;

			return FALSE;
		}

		strcpy(local_grey_ctb,(char *)pData);
		break;

		default:
		wLowRC = RSTR_ERR_NOTIMPLEMENT;
		return FALSE;
	}
#undef CASE_DATA
#undef CASE_PDATA

	return TRUE;
}

void store_colors(CSTR_line lino) {
	CSTR_rast rst = CSTR_GetFirstRaster(lino);
	CSTR_rast_attr attr;

	for (rst = CSTR_GetNext(rst); rst; rst = CSTR_GetNext(rst)) {
		CSTR_GetAttr(rst, &attr);
		my_get_colors(attr.row, attr.col, attr.w, attr.h, &attr.ColorLtr,
				&attr.ColorBack);
		CSTR_GetAttr(rst, &attr);
	}

	return;
}

int16_t text_findstat(char * w) {
#ifdef     _USE_SPELLING_
	int32_t Check = 0;
	if( strlen(w)>32 )
	return 0;
	if( !RLING_CheckWord((pchar)w, &Check) )
	return 0;
	return (int16_t)Check;
#else
	return 0;
#endif
}

int16_t text_findstat_aux(char * w) {
#ifdef     _USE_SPELLING_
	int32_t Check = 0;
	if( strlen(w)>32 )
	return 0;
	if( !RLING_CheckSecWord((pchar)w, &Check) )
	return 0;
	return (int16_t)Check;
#else
	return 0;
#endif
}



/////////////
static int32_t RemoveDustIfPointLine(CSTR_line lin) {
	CSTR_attr lattr;
	CSTR_rast rast, end;
	CSTR_rast_attr attr;
	int32_t ret = 0;

	CSTR_GetLineAttr(lin, &lattr);

	// удалить мелочь от начала до первого большого
	if (lattr.Flags & CSTR_STR_BEGIN_POINTED) {
		rast = CSTR_GetNext(CSTR_GetFirstRaster(lin));
		end = CSTR_GetLastRaster(lin);
		for (; rast && rast != end;) {
			CSTR_GetAttr(rast, &attr);
			if (attr.flg & (CSTR_f_let | CSTR_f_bad))
				break;
			rast = CSTR_DelRaster(rast);
		}

		ret++;
	}

	// удалить мелочь от конца до первого большого
	if (lattr.Flags & CSTR_STR_END_POINTED) {
		rast = CSTR_GetPrev(CSTR_GetLastRaster(lin));
		end = CSTR_GetFirstRaster(lin);
		for (; rast && rast != end;) {
			CSTR_GetAttr(rast, &attr);
			if (attr.flg & (CSTR_f_let | CSTR_f_bad))
				break;
			rast = CSTR_DelRaster(rast);
			rast = CSTR_GetPrev(rast);
		}

		ret++;
	}

	return ret;
}
