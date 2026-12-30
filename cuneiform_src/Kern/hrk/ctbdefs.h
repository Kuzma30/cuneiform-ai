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

#ifndef __CTBDEFS_H
#define __CTBDEFS_H


#include "recdefs.h"

#define CTB_VERSION 7
#include <stdio.h>
#ifndef _MSC_VER
#include <unistd.h>
#endif

/***********************   header structure ****************************/
inline constexpr auto CTB_DATA_SIZE = 256;

inline constexpr auto CTB_PRINT_FONT = 0x01;
inline constexpr auto CTB_PRINT_ITALIC = 0x02;
inline constexpr auto CTB_PRINT_BOLD = 0x04;
inline constexpr auto CTB_PRINT_SERIFIC = 0x08;
inline constexpr auto CTB_PRINT_GELV = 0x10;
inline constexpr auto CTB_PRINT_NARROW = 0x20;
typedef struct  {
	uchar   charset;        // 0) font charset
	uchar   width;          // 1) 0-255
	uchar   height;         // 2) 0-127
	uchar   let;            // 3) letters or ligature
    uchar   typedface;      // 4) typeface. 0 for standart letter
    uchar   IsPrint;        // 5) print type of font (and others feats)
	uchar   reserved[CTB_DATA_SIZE-6];
	} CTB_data_standart;

typedef struct  {
	uchar   charset;        // 0) not free for version <=5
	uchar   width;          // 1) 0-255
	uchar   height;         // 2) 0-127
	uchar   let;            // 3) letters or ligature      Alt[0].Code
    uchar   nLns;           // 4) num of lines
    uchar   IsPrint;        // 5) print type of font (and others feats)
    uchar   rect16[8];      // 6-13) rectangle16 - box on the image
    uchar   Prob;           // 14) Alt[0].Prob
    uchar   Valid;          // 15) main validate code
    uchar   lnAltCnt;       // 16) number of alternates
    uchar   Alt0Code;       // 17) Alt[0].Code
    uchar   Alt0Prob;       // 18) Alt[0].Prob
    uchar   Alt1Code;       // 19) Alt[1].Code
    uchar   Alt1Prob;       // 20) Alt[1].Prob
    uchar   Alt2Code;       // 21) Alt[2].Code
    uchar   Alt2Prob;       // 22) Alt[2].Prob
    uchar   Alt3Code;       // 23) Alt[3].Code
    uchar   Alt3Prob;       // 24) Alt[3].Prob
    uchar   field_number;   // 25) number of recognized field
    uchar   alphabet;       // 26) number of alpha in local table
    uchar   CaseType;       // 27) control for case change
    uchar   Alt0Method;     // 28) Alt[0].Method
    uchar   Alt1Method;     // 29) Alt[1].Method
    uchar   Alt2Method;     // 30) Alt[2].Method
    uchar   Alt3Method;     // 31) Alt[3].Method
	} CTB_data_container5;


typedef struct  {
	uchar   charset;        // 0) not free for version <=5
	uchar   width;          // 1) 0-255
	uchar   height;         // 2) 0-127
	uchar   let;            // 3) letters or ligature      Alt[0].Code
    uchar   typedface;      // 4) typeface. 0 for standart letter
    uchar   IsPrint;        // 5) print type of font (and others feats)
    uchar   rect16[8];      // 6-13) rectangle16 - box on the image
    uchar   Prob;           // 14) Alt[0].Prob
    uchar   Valid;          // 15) main validate code
    uchar   lnAltCnt;       // 16) number of alternates
    uchar   Alt0Code;       // 17) Alt[0].Code
    uchar   Alt0Prob;       // 18) Alt[0].Prob
    uchar   Alt1Code;       // 19) Alt[1].Code
    uchar   Alt1Prob;       // 20) Alt[1].Prob
    uchar   Alt2Code;       // 21) Alt[2].Code
    uchar   Alt2Prob;       // 22) Alt[2].Prob
    uchar   Alt3Code;       // 23) Alt[3].Code
    uchar   Alt3Prob;       // 24) Alt[3].Prob
    uchar   field_number;   // 25) number of recognized field
    uchar   alphabet;       // 26) number of alpha in local table
    uchar   CaseType;       // 27) control for case change
    uchar   Alt0Method;     // 28) Alt[0].Method
    uchar   Alt1Method;     // 29) Alt[1].Method
    uchar   Alt2Method;     // 30) Alt[2].Method
    uchar   Alt3Method;     // 31) Alt[3].Method
    uchar   nLns;           // 32) num of lines
    uchar   res;            // 33) num of lines
	} CTB_data_container7;

typedef struct  {
	uchar   charset;        // 0)    not free for version <=5
	uchar   width;          // 1)    0-255
	uchar   height;         // 2)    0-127
	uchar   let;            // 3)    letters or ligature      Alt[0].Code
    uchar   typedface;      // 4)    typeface. 0 for standart letter
    uchar   IsPrint;        // 5)    print type of font (and others feats)
    int16_t   b0;             // 6,7
    int16_t   b1;             // 8,9   firts base lines
    int16_t   b2;             // 10,11 second base lines
    int16_t   b3;             // 12,13 third base lines
    int16_t   b4;             // 14,15 fourth base lines
    int16_t   bm;             // 16,17 middle line
    int16_t   ps;             // 18,19 point size
    int16_t   n1;             // 20,21
    int16_t   n2;             // 22,23
    int16_t   n3;             // 24,25
    int16_t   n4;             // 26,27
    } CTB_data_container7_puma; // saved from PUMA-snap (key Alt_F8)

typedef struct  {
	uchar	attr_size;      // Number of attributes
	uchar	label[CTB_DATA_SIZE-1];
	} CTB_global_data;

typedef struct 	{
    uchar sign[2];          // can be "CT"
    int16_t version;          // version number
    int16_t size_x, size_y;   // frame sizes
    uchar dot_per_byte;
    int32_t volume;           // number of images
    uchar signums;          // special bits
    uchar need_compress;    // need_comp-bit 1, sort -2
    uchar attr_size;        // num of attributes
    uchar data[CTB_DATA_SIZE]; // global attributes
    } H_CTB_file;



// CTB-file types : WIDTH_HEIGHT_COLORS
inline constexpr auto CTB_UNKNOWN = 0;
inline constexpr auto CTB_128_96_2 = 1;
inline constexpr auto CTB_128_64_2 = 2;
inline constexpr auto CTB_128_64_4 = 3;
inline constexpr auto CTB_128_96_16 = 4;
inline constexpr auto CTB_128_64_16 = 5;
inline constexpr auto CTB_256_96_2 = 6;
inline constexpr auto CTB_256_96_16 = 7;
inline constexpr auto CTB_384_64_2 = 8;
inline constexpr auto CTB_384_32_2 = 9;
inline constexpr auto CTB_128_96_4 = 10;
inline constexpr auto CTB_256_128_4 = 11;
inline constexpr auto CTB_256_96_4 = 12;
inline constexpr auto CTB_256_128_2 = 13;
inline constexpr auto CTB_256_128_16 = 14;
inline constexpr auto CTB_128_128_16 = 15;
inline constexpr auto CTB_256_128_256 = 16;

inline constexpr auto CTB_NON_SIGNUMS = 0x00;
inline constexpr auto CTB_GRAY_SCALE = 0x01;
inline constexpr auto CTB_PLANE = 0x02;

inline constexpr auto CTB_GRAY = (CTB_GRAY_SCALE|CTB_PLANE);

inline constexpr auto CTB_COMP_NONE = 0;
inline constexpr auto CTB_COMP_PCX = 1;

inline constexpr auto BASE_MAX_W = 255;
inline constexpr auto BASE_MAX_H = 127;

//****************** FILES ***********************

//******** stream Input/Output *******************
#define FCREAT(S,T)     fopen(S,"wb")
#define RET_FREAD(a,b)  (b)
#define RET_FWRITE(a,b) (b)
#define BAD_FOPEN       NULL
inline constexpr char R_B[] = "rb";
inline constexpr char R_B_PLUS[] = "rb+";

typedef FILE*          FFILE;

#define UNLINK(S)       chmod(S,S_IWRITE);unlink(S)
#define STAT(a,b)       stat(a,b)

//****************** MEMORY **********************

#ifndef MEMSET
#define MEMSET(a,b,c)   memset(a,b,c)
#endif

//***************** STRINGS ********************
#define SPRINTF         sprintf
#define STRRCHR         strrchr
#define STRCPY(a,b)          strcpy((a), (b))
#define STRCAT(a,b)          strcat((a), (b))
#define STRLEN          strlen

typedef struct 	{
	FFILE  bas,ndx;       // file desriptions
    int32_t  num;           // number of images
    int32_t  len;           // length of binary frame
    int16_t  type;          // type : sizes & resolution
    int16_t  width,height,colors,version,dpb;
    uchar  signums;       // global attributes
    uchar  need_compress; // need call compress()
    uchar  attr;          // 'r' or 'w'
    uchar  is_sort;       // base is sorted
    uchar  attr_size;     // number of attributes
    } CTB_handle;
inline constexpr auto CTB_OEM_CHARSET = 255;



#endif
