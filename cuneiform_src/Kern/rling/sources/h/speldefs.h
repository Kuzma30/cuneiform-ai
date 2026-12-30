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


// 08-13-93 08:41pm, Mike
//
// Updating:  Command < #include "speltab.h" > has been added at the
//            bottom of the file.
//
// Additional updating: see 08-13-93
#ifndef __SPEL__DEFS__
#define __SPEL__DEFS__

#if _MSC_VER > 1000
   #pragma once
#endif // _MSC_VER > 1000


#include "ligas.h"

// AK removing this stupid macros!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//#define Q SPQ
//////////////////////////////////////////////////////////////////////////////
// ED tegs
#define SS_BITMAP_REF          0x00
#define SS_TEXT_REF            0x01
#define SS_FONT_KEGL           0x02
#define SS_KEGL                0x03
#define SS_SHIFT               0x04
#define SS_RETR_LEVEL          0x05
#define SS_UNDERLINE           0x06
#define SS_DENS_PRINT          0x07
#define SS_TABUL               0x08
#define SS_TABL_TABUL          0x09
#define SS_SHEET_DESCR         0x0a
#define SS_FRAGMENT            0x0b
#define SS_STEP_BACK           0x0c
#define SS_LINE_BEG            0x0d
#define SS_POSITION            0x0e
#define SS_LANGUAGE            0x0f
#define SS_TABL_CONFORM_SIZES  0x10
#define SS_GROUP_WORDS         0x11
#define SS_GROUP_SYMBOLS       0x12
#define SS_AKSANT              0x1d
#define SS_NEG_HALF_SPACE      0x1e
#define SS_POS_HALF_SPACE      0x1f
///////////////////////////////////////////////////////////////////////////
inline constexpr auto MAX_SHEET = 1;
inline constexpr auto MAX_FRAGM = 128;
inline constexpr auto TOO_MANY_FRAGMS = -2;
inline constexpr auto MAX_LINE_LTH = 1000;
inline constexpr auto ALL = 1;
inline constexpr auto SIZE_NEW_SEGM = 128;
inline constexpr auto EXIST = 1;
inline constexpr auto NONEXIST = 0;
#define RIGHT                  1
#define LEFT                   0
inline constexpr auto FRAGM_EL_TYPE = 3;
inline constexpr auto END = 0x4f;
inline constexpr auto TAB = 0x09;
inline constexpr auto RETURN = 0x0D;
#define DEL                    0x53
#define NEW_LINE               1
inline constexpr auto CONT_LINE = 2;
inline constexpr auto FRAGM = 0;
inline constexpr auto SHEET = 1;
inline constexpr auto LINE = 2;
#define YES                    1
#define NO                     0
inline constexpr auto LAST_LETTER = -1;
///////#define BUFSIZE 8192
#define MAX_STRING_LTH         80
inline constexpr auto SPACE = 0x20;
#define ON                     1
#define OFF                    0
inline constexpr auto LARGE = 0;
#define UPPER                  0
#define LOWER                  1
#define OFF                    0
#define ON                     1

#define DELTA                  50
/////////////////////////////////////////////////////////////////////////////
inline constexpr auto MAX_PARTS = 16; /* max basic parts of object stored*/
inline constexpr auto MAX_WORDS = 32; /* max nmb of words to compare    */
#define MAX_WORD_SIZE          32       /* max size of an inputing word   */
inline constexpr auto OK = 1; /* standart reply of a function   */
inline constexpr auto FAIL = 0; /* standart reply of a function   */
//////////////////////////////////////////////////////////////////////////////
//                    E D C O N V   C O N S T A N T S                      //
//////////////////////////////////////////////////////////////////////////////
#define BLANK                  (uchar)bad_char
inline constexpr auto CR = (uchar)0xFF;
#define TRADEMARK              0X7E
inline constexpr auto WRDDIV = (uchar)'-';
inline constexpr auto EOLIST = (uchar)0x01;
#define User_dicts             4          /* word has to be checked only according
                                           * user dictionaries. */
#define All_dicts              3          /* word has to be checked according all
                                           * available dicts. */
inline constexpr auto Stop = 2; /* proc reply: stop loop routine     */
inline constexpr auto Ok = 1; /* proc reply: OK (cond is satisfied)*/
inline constexpr auto No = 0; /* proc reply: BAD (not satisfied)   */
/**************************************************************************/
/* VOCABULARY: constant definitions.                                      */
/**************************************************************************/
inline constexpr auto VOC_W = 1; /* write in vocabulary                 */
inline constexpr auto VOC_R = 2; /* read from vocabulary (search in voc)*/
#ifdef ENGLISH_L
   #define MAX_VOC_SIZE        0xf000      /*  */
#else
   #define MAX_VOC_SIZE        0x6000      /*  24K */
#endif
inline constexpr auto VOC_MEM_OVERFLOW = -2;
inline constexpr auto VOC_WRONG_ACCESS = -3;
inline constexpr auto VOC_ACCNT_OVERFLOW = -4;
inline constexpr auto VOC_ACCNT_ZERO = -5;
inline constexpr auto VOC_TOO_SMALL = -6; /* MAX_VOC_SIZE less then sizeof(vert) */
/**************************************************************************/
typedef uchar byte;

/* ED file records (see hhh/edfile.h): byte-packed, as on disk. */
#pragma pack(push,1)
struct bit_map_ref
{
 byte code;
 byte reserv;
 int16_t row;
 int16_t col;
 int16_t width;
 int16_t height;
};

struct text_ref                        /*type 0- letter     */
{
 byte code;
 byte type;                            /*     2- word       */
 int16_t object;                           /*     3-string      */
};

struct font_kegl
{
 byte code;
 byte new_kegl;
 int16_t  new_font;
};

struct kegl
{
 byte code;
 byte new_kegl;
};

struct shift_struct
{
 byte code;
 byte kegl;
 int16_t clearance;                         /*value of lift or descent */
};                                     /*  lift positive          */
                       /* descent negative*/
struct retrieve_level
{
 byte code;
 byte kegl;
};

                       /* 0 - thin straight */

                       /* 1- half thick straight */
                       /* 2- thick straight      */
                       /* 3- thin cursive        */
                       /* 4- half thick cursive  */
                       /* 5- thick cursive       */
                       /* 6- beg of underline    */
                       /* 7- end of underline    */

struct EdTagLanguage //for russian-english recognize
 {
 uchar code; // 0x0F
 uchar language;
 };

struct underline                       /* 0 - straight font            */
{                                      /* 1 - half fat or fat straight */
 byte code;                            /* 2 - thin cursiv              */
 byte type;                            /* 3 -  thick straight          */
};                                     /* 4- beg of underline          */
                       /* 5- end of underline          */
struct dens_print
{
 byte code;
 byte dens_atr;                         /*attribute of print's
                     density*/
};

struct  tabul
{
 byte code;
 byte numb_in_tab_tabul;               /*number of position in*/
};
                     /* table of tabulation*/
struct tabl_tabul
{
 byte code;
 byte lth;                              /* lth- scale of arow*/
 int16_t arow_pos[1] ;                      /* tabl_tabul->lth ????????*/
};

struct  step_back
{
 byte code;                                       /* step_back-value of backstep*/
 byte step_back;
};

struct  line_beg
{
 byte code;
 byte store;
 int16_t displacement;                     /*displacement -displ. for cur.*/
};                                     /* line to upper frame of fragm*/

struct  position
{
 byte code;
 byte store;
 int16_t pos;                              /* pos-position in line for*/
};                                     /* left frame of  fragm*/

struct  tabl_conform_sizes
{
 byte code;
 byte store;
 char tab_val_A [9*2];                 /*tab_val_A-table of sizes*/
};                                      /*   of letter A for kegles */
                    /*  from 4 to 12 */
struct fragm_disk
{
 byte code;
 byte fragm_numb;
 int16_t depth;                           /*depth -displ. for cur.       */
};                                /*line to upper frame of fragm*/

struct group_words
{
 byte code;
 byte  gr_wd_type;                     /*type-
                          0-beg of group
                          1-cur. word of group
                          2-end
                          3-partition between groups}*/
};

struct  group_symbols
{
 byte code;
 byte  gr_sb_type;
 };

struct  aksant
{
 byte code1;
 byte code;
};

struct  neg_half_space
{
 byte code;
 byte  authenticity_degree;
};

struct pos_half_space
{
 byte code;
 byte authenticity_degree;
};

#pragma pack(pop)

struct segm
 {                                     /* dynamic memory segment's header */
  char el_type;                        /* = 4 */
  struct segm  *next_in_fragm;     /* next segment in fragment */
  struct segm  *prev_in_fragm;     /* previous segment in fragment */
  struct segm  *next_in_sheet;
  struct segm  *prev_in_sheet;
  int16_t busy_lth;                        /* busy length of string */
  int16_t string_lth;                      /* length of string in segm */
  int16_t q_vis_symb;                      /* quantity of visibal symbols*/
  int16_t q_v_s_l;                         /* the same in line*/
  char type;                           /* 1- tail of line in the next segm
                                          2- that's tail of line */
  int16_t font;                            /* font */
  char kegl;                           /* kegl */
  char font_type;                      /* type of font */
  char density;                        /* printing density */
  struct bit_map_ref  map_ref;          /* reference to bit-map */
  int16_t line_ref;                  /* reference to the line of schedule */
  char store[3];                       /* expand */
  uchar string[1];                      /* text itself */
 };

struct sheet_descr
{                                     /* sheet header */
 char el_type;                        /* = 2 */
 int16_t sheet_numb;                      /* sheet number */
 struct segm  *first_segm;      /* address of first segment of first
                                         line in sheet */
 struct sheet_descr  *prev_sheet; /* address of previous sheet */
 struct sheet_descr  *next_sheet; /* address of next sheet */
 struct sheet_descr  *sheet;      /* address of sheet */
 uchar quant_fragm;                      /* quant. of fragments in sheet */
 int16_t lth;                               /*length of descriptor with fragm*/
 struct fragm_descr *fragm[256];  /* addresses of sheet's fragments */
};

struct file_descr
{                                     /* file header */
 char el_type;                        /* = 1 */
 struct sheet_descr * first_sheet;  /* address of first sheet of file */
 int16_t file_handle;                     /* file handle */
 char file_name[40];                  /* file name */
 char  *pool_start;               /* adrress of pool for page */
 int32_t  pool_lth;                 /* Q.w_lenth of pool (in bytes) */
 int16_t n_free;                   /* number of free segments in pool */
 char  *pool_free;      /* address of first free block in pool */
};

#pragma pack(push,1)
struct sheet_disk_descr
{
 byte code;
 uchar quant_fragm;
 int16_t sheet_numb;
 int16_t descr_lth;
 uchar byte_flag;
 char tabl[17];
};


#pragma pack(pop)

struct fragm_descr
 {                                     /* fragment header */
  char el_type;                        /* = 3 */
  int16_t row;                             /* coordinates of left upper */
  int16_t col;                             /* angle of fragment's frame */
  int16_t height;                          /* height of fragment */
  int16_t w_width;                         /* Q.w_width of fragment */
  char type;                           /* fragment's type */
  byte kegl;
  byte font;
  byte font_type;
  struct segm  *first_segm;        /* address of first segm (line) */
  struct segm  *last_segm;         /* address of last segm */
 };

#pragma pack(push,1)
struct fragm_disk_descr
 {
  byte code;
  int16_t row;                             /* coordinates of left upper */
  int16_t col;                             /* angle of fragment's frame */
  int16_t height;                          /* height of fragment */
  int16_t w_width;                         /* Q.w_width of fragment */
  char type;
  byte kegl;                           /*kegl for following fragm*/
  byte font;                            /*font name number~~~~~~~~*/
  byte language;                        // 03-29-94 02:42pm,Pit
  byte  font_type;                     /*type specifications of font
                     for additional information
                     look at underline */
 };

#pragma pack(pop)

/* sizes must match the on-disk records of hhh/edfile.h */
static_assert(sizeof(struct bit_map_ref) == 10, "ED bit_map_ref");
static_assert(sizeof(struct text_ref) == 4, "ED text_ref");
static_assert(sizeof(struct font_kegl) == 4, "ED font_kegl");
static_assert(sizeof(struct shift_struct) == 4, "ED shift");
static_assert(sizeof(struct line_beg) == 4, "ED line_beg");
static_assert(sizeof(struct position) == 4, "ED position");
static_assert(sizeof(struct tabl_conform_sizes) == 20, "ED table_conform_sizes");
static_assert(sizeof(struct fragm_disk) == 4, "ED fragm_disk");
static_assert(sizeof(struct sheet_disk_descr) == 24, "ED sheet_disk_descr");
static_assert(sizeof(struct fragm_disk_descr) == 14, "ED fragm_disk_descr");

struct int_row_col
 {
  int16_t row;
  int16_t col;
 };

struct state_stack_elem
 {                                     /* element of state_stack */
  char stack_type;                     /* ??????? */
  int16_t line_row;                        /* ??????? */
  int16_t position;
  byte font;                            /* font */
  byte language;                        // language for fragment
  char kegl;                           /* kegl */
  char font_type;                      /* font type */
  char density;                        /* printing density */
  char underline;                      /* presence of underline */
  struct bit_map_ref map_ref;          /* address of cur_symb in bit_map */
 uchar  *ns_ref_ptr;       /*address of current map_ref*/
  int16_t letter_ref;                      /* ??????? */
  int16_t halo_ref;                        /* ??????? */
  int16_t word_ref;                        /*  */
  int16_t line_ref;                        /* numb of symb incl. all symb */
  struct state_stack_elem  *next;  /*addres of stack next level*/
 };

struct letter
 {
  byte code;
  byte attr;
 };

typedef struct state
 {                        /* description of state characteristics */
  struct segm *cur_segm;          /* address of current segm */
  uchar  *cur_symb;            /* address of current non control symbol */
  char stack_level;           /* level of state stack */
  char size_tab[18];                   /* values of tabulation */
  int16_t position;                        /* ?????? */
  int16_t pos_line;                   /* number of symb including all symb. */
  struct file_descr  *file;        /* ?????? */
  struct sheet_descr  *sheet;      /* ?????? */

 } dst;

typedef struct tab
 {
  struct sheet_descr tab_sheet_descr[MAX_SHEET];
  struct fragm_descr tab_fragm[MAX_SHEET][MAX_FRAGM];
 } dt;

/* 21-02-93 10:55pm, Mike */
/*  I have exclude static dictionary internal structures from this file   */
/*  and have create new header file SPELLDICT.H.                          */

#include "speldict.h"

/***************************************************************************/
/*          data types & definitions for edconv()                          */
/***************************************************************************/

typedef struct letter LT;               /* code & probability of letter     */

inline constexpr auto POS = 0;

typedef struct stdhlt {
/*    POS stdh;   */                     /*header                          */
    struct letter stdlt[ABCSIZE];         /*standard alphabetic list (const)*/
     } STD;

struct ltimg {
    struct letter  *lt;                    /* ref to curr LT in list              */
    uchar  *source;     /* reference to header & list          */
    STD std;                        /* ref to standard header & list       */
    int16_t blank;                      /* =1, if alternatives are not set     */
            /* alt indices in respective pos (obj->pos[i].alt[]): */
    uchar altn[ABCSIZE];
               /* all pos[] for the wrdimg are in obj->part->pos   */
           /* if blank=1, altn[]={0,1,2,...,ABCSIZE}                   */
      } ;
 typedef struct ltimg LTIMG;
/***************************************************************************/
/*                                                                         */
/***************************************************************************/

/* VSTRUCT.H                                                              */
/**************************************************************************/
/* DYNAMIC VOCABULARY : data structure                                             */
/**************************************************************************/

/***************************************************************************/
/********  Word description in voc structure                      **********/
/***************************************************************************/
typedef struct word_descr_in_voc
     {  uint16_t                 next;
    int16_t                   nmb;
    struct segm   *segm;
    char          *symb;
    uchar                 type;
    uchar              type_sp;
    uchar                  voc;
    uchar               l_cont;
    uchar               r_cont;
      } WTOKEN;
/*********************      CONTEXT FLAGS      *****************************/


/***********************      uint16_t   FLAGS     *****************************/

                 /*  during the second pass                    */
                 /*  there is no statm  terminators before it  */
                 /*  not name or first word in statement       */

/***************************************************************************/
/*           Vocabulary vertex structure ( 8 bytes , near pointers )       */
/***************************************************************************/

struct v {
  uchar key;                  /*  key of vertex                    */
  uchar wrdterm :1;            /*  flag of word termination         */
  uchar accnt :7;              /*  statistics account               */
  uint16_t left;                  /*  pointer to left brother          */
  uint16_t right;                 /*  pointer to right brother         */
  uint16_t down;                  /*  pointer to down brother ( son )  */
  uint16_t wtoken;
    };

typedef struct v vert;                /* type of vocabulary vertexes       */

/***************************************************************************/
/* Vocabulary gobal var's structure ( MAX_WORD_SIZE*2+6 bytes )            */
/***************************************************************************/

inline constexpr char DYN_DICT_HEADER[] = "CTC USD";

struct vstate
{
	int16_t lev;                            /* current level in voc. 0 : M_W_S-1 */
	uint16_t path [MAX_WORD_SIZE];  /* path from root to current vertex  */
	/*  uint16_t vocseg;    */        /* base register of vocabulary       */

	uchar * vocseg;
	uint16_t vocfree;               /* size of unused space in voc.      */
	uchar state;
};
                  /*           Voc states definitions */
inline constexpr auto VOC_CHANGED = 0x01;

typedef struct vstate voc_state;
/**************************************************************************/

inline constexpr auto MAX_VOC_NUMBER = 2;

typedef struct
{
  char       voc_name[1];
  voc_state  voc;
  int16_t        type;

} user_voc;


/***************************************************************************/
/*                                                                         */
/***************************************************************************/
/* CONDDEF>H */   /* Constants for dictionary sgueeze */
/*
#define  MAX_WORD_SIZE 32
*/
#define  NO        0
/*======================================================================*/

 struct super_ed
  {
  int16_t x;
  int16_t y;
  int16_t x_a;
  int16_t y_a;
  int16_t miss;
  int16_t f_e;
  int16_t flag;
  int16_t col;
  };

  struct super_next
  {
   uint16_t rec;
   uint16_t beg_next;
   uint16_t last_altern;
   uint16_t end_altern;
   uint16_t st;
   };



typedef struct super
 {
  uint16_t tif_top_y;
  uint16_t tif_small_top_y;
  struct int_row_col tif_pos;
  uint16_t active_window;
  uint16_t beg_sheet;
  uint16_t beg_next;
  uint16_t real_num;
  uint16_t move;
  int16_t add_row;
  int16_t add_col;
  int16_t add_width;
  int16_t add_height;
  uint16_t corner;
   uint16_t end_altern;
  uint16_t last_altern;
  uchar text_line[sizeof(struct letter)*MAX_STRING_LTH];  //  2 * 80
  dt  *tab_ptr;
  char * text_buff;
  //////// char text_buff_pool[BUFSIZE];   // 8192
  char ins_status;
  char  *beg_alloc_mem;
  char  *end_alloc_mem;
  char  *free_alloc_mem;
  char  *ptr_tab;
  uint16_t  cur_fragm;
  uint16_t qt_fm;
  uint16_t  cur_sheet;
  uint16_t  cur_sheet_number;
  uint16_t  stack_level;
  struct segm  * last_del_line;
  struct segm  *ptr_cur_segm;
  struct segm  *ptr_next_segm;
  uchar *buff_ptr;
  struct segm  *new_segm;
  char atr;
  char bgc;
  int32_t buff_l;
  int32_t l;                               /*length of done way in next_symb*/
  uint16_t new_s;                       /*sign of new segm of curr line*/
  char ed_fname[6];
  int16_t ed_file;
  int32_t file_lth;
  int16_t start_sheet_number;
  char  *str_ptr;
  uint16_t ram_change_status;
  uint16_t end_l;
  uint16_t end_s;
  uint16_t curs_x_a;
  uint16_t curs_y_a;
  uint16_t curs_x_w;
  uint16_t curs_y_w;
  uint16_t w_x;
  uint16_t w_y;
  uint16_t w_width;
  uint16_t w_height;
  uint16_t tif_x;                      /*coordinates of tif window */
  uint16_t tif_y;
  uint16_t tif_width;
  uint16_t tif_height;
  int16_t tif_file;
  char tif_file_name[40];
  int16_t tif_line_lth;
  int16_t tif_n_lines;
  uint16_t large_height;
  uint16_t small_height;
  int16_t q_pg_right; /* quantity of pages that we have passed moving right */
  uint16_t sw_symb;/* sw_symb = 1 shows that was recurs. call of next_symb()*/
  uint16_t esc_n_s;
  char fragm_flag[MAX_FRAGM];
  char sheet_flag[MAX_SHEET];
  struct bit_map_ref *bit_map_ref_ptr;
  struct bit_map_ref  *h_bit_map_ref_ptr;
  struct text_ref *text_ref_ptr;
  struct text_ref  *h_text_ref_ptr;
  struct font_kegl *font_kegl_ptr;
  struct font_kegl  *h_font_kegl_ptr;
  struct kegl *kegl_ptr;
  struct kegl  *h_kegl_ptr;
  struct shift_struct *shift_ptr;
  struct shift_struct  *h_shift_ptr;
  struct underline *underline_ptr;
  struct underline  *h_underline_ptr;
  struct dens_print *dens_print_ptr;
  struct dens_print  *h_dens_print_ptr;
  struct position  *position_ptr;
  struct position  *h_position_ptr;
  struct fragm_disk *fragm_disk_ptr;
  struct fragm_disk  *h_fragm_disk_ptr;
  struct fragm_disk_descr *fragm_disk_descr_ptr;
  struct fragm_disk_descr  *h_fragm_disk_descr_ptr;
  struct sheet_disk_descr *sheet_disk_descr_ptr;
  struct sheet_disk_descr  *h_sheet_disk_descr_ptr;
  struct state_stack_elem  *stack;
  int32_t alloc_size;
  int16_t shift_status;
  int16_t key;
  struct segm  *ns_segm;        /* segm_ptr corresponding to next_symb() */
  uchar  *ns_symb;      /* symbol corresponding to next_symb() */
  int16_t skip_line_x;
  int16_t flag_out;
  char edit_file_name[40];
  int16_t end_page_numb;
  char stack_change_flag;
  int16_t word_attr;
  int16_t tiny_small_height;
  int16_t tiny_w_x;
  int16_t tiny_w_y;
  int16_t tiny_w_width;
  int16_t tiny_w_height;
  int16_t tiny_large_height;
  int16_t tiny_tif_x;
  int16_t tiny_tif_small_top_y;
  int16_t tiny_tif_top_y;
  int16_t tiny_tif_width;
  int16_t tiny_tif_height;
  int16_t tiny_top_y;
  int16_t w_status;
  int16_t big_small_height;
  int16_t big_w_x;
  int16_t big_w_y;
  int16_t big_w_width;
  int16_t big_w_height;
  int16_t big_large_height;
  int16_t big_tif_x;
  int16_t big_tif_small_top_y;
  int16_t big_tif_top_y;
  int16_t big_tif_width;
  int16_t big_tif_height;
  int16_t save_flag;
  struct dict_state d_state;
 /* voc_state v_state;      */
 /* char vocfile [40];      */
 /* char temp_voc_file[40]; */
  int16_t conv_call;
  char  *w_c;
  char check_word[40];
  char right_part[20];
  char* r_p;
  char *buff_out;
  int16_t ed_out;
  ////// char text_buff_out[BUFSIZE];  // 8192
  char word_out[6][20];
  char* w_out;
  dst st;
  dt   t;
  struct super_ed E;
  struct super_next N;
 } dQ;
 //AK
 //#define st Q.st
 //#define E Q.E
 //#define t Q.t
 //#define N Q.N



 /**************************************************************************/
 /*****************  defines & structures for spelling itself (tg_spell) ***/
 /**************************************************************************/
 struct tre_state
        {
     uint16_t             font;
     uint16_t             kegl;
     uint16_t        font_type;
     char      file_name[40];
     uchar *   buf;
     uint16_t         buf_size;
     uint16_t              lth;
        };
  struct tif_state
          {
       uint16_t          shift;    /*  shift (in tif lines ) */
       uchar  *buf;
       uint16_t       buf_size;
       uint16_t            lth;
     } ;

 /*******************************************************************/

       /*  Constants for fill_raster()         */



inline constexpr auto FIR_CHECKED = 1; /*             spelling is done    */

char  *find_byte_flag(void);

/* ======================== */
  /* max size of an object view field (max nmb of positions) : */

#define MAX_VIEW_SIZE 28
/*
#define MAX_VIEW_SIZE 16
*/
  /* special position number used for to store artificialy constructed alts:*/
inline constexpr auto SPEC_POS = MAX_VIEW_SIZE;
  /* min difference in probabilities to consider alts to be similar: */
inline constexpr auto MIN_DIFF_PROB = 8;
  /* min prob to consider alt, pos,...  */
inline constexpr auto PROB_MIN = 100;
  /* prob allowed to use the estimation of alt, pos,...  */
inline constexpr auto PROB_ALLOWED = 199;
  /* min prob to be sure in the back_recog result (BOX) */
  /* ...... ??       */
//////////////////////////////////////////////////////////////////////////////
// Diferences for correct words
// Allex 26.04.99             rise MD_for_not_name
inline constexpr auto PROB_TO_BRK = 164; /* 152 */
inline constexpr auto MD_for_name = 50; /*  40 */
inline constexpr auto MD_for_not_name = 50; /*50 Lepik, 27 dec 93, 110  */
inline constexpr auto MD_for_one_char = 25;
inline constexpr auto MD_for_first_in_name = 60;
inline constexpr auto MD_for_first = 50;
//////////////////////////////////////////////////////////////////////////////
                                /* alternatives is less than this one,     */
                                /* alternatives may be subsituted one by another*/
/* ======================== */

struct tifref
 {
  uint16_t row;                   /* envelope specification  */
  uint16_t col;                   /*  ...                    */
  uint16_t width;                 /*  ...                    */
  uint16_t height;                /*  ...                    */
  uchar *env_ref;    /* ref to envelope specification in tif */
  struct segm * segm;        /*        Q.ns.segm        */
  char *symb;               /*        Q.ns.symb        */
 };

/* ===================================================================== */
/*              defines for spelling checker's FLAGS :                   */
/* ===================================================================== */
  /* ASCII-codes' identification (see all_lt in spellfun.c) : */
inline constexpr auto _BLK = 2;
inline constexpr auto _SPC = 3;
inline constexpr auto _WDV = 4;
inline constexpr auto _TRM = 5;
inline constexpr auto E_CP = 6;
inline constexpr auto E_OD = 7;
inline constexpr auto R_CP = 8;
inline constexpr auto R_OD = 9;
inline constexpr auto _APF = 10;
inline constexpr auto _DIG = 11;
inline constexpr auto _SP1 = 12;
inline constexpr auto _SP2 = 13;
inline constexpr auto E_DL = 14;

  /* context flags (type): */
inline constexpr auto T_CHEESE = 0x01; /* this means part might  be a quantity */
inline constexpr auto T_ALPHA = 0x02; /* all alphabetic              */
inline constexpr auto T_DIG = 0x04; /* all digital                 */
inline constexpr auto T_DELIM = 0x08; /* an alt-delimiter            */
inline constexpr auto T_CAP = 0x10; /* all capitals must be or are */
inline constexpr auto T_LOW = 0x20; /* all low case must be or are */
inline constexpr auto T_STMT = 0x40; /* beg of sentence             */
inline constexpr auto T_NAME = 0x80; /* name                        */

  /* newline, blank, alts, space, hyphen flags (type_sp): */
inline constexpr auto T_LINE = 0x01; /* new line begins here                      */
inline constexpr auto T_BLANK = 0x02; /* blank (originally)                        */
inline constexpr auto T_MYBLANK = 0x04; /* there is a blank (T_BLANK) assigned by me */
inline constexpr auto T_SP1 = 0x08; /* suspected space&it's available            */
inline constexpr auto T_SP2 = 0x10; /* suspected space&it's not avail            */
inline constexpr auto T_HYPHEN = 0x20; /* hyphen                                    */
inline constexpr auto T_MIXED = 0x40; /* mixed (alphabetic+digital)  */

// 08-13-93 09:11pm, Mike
// Added after Lepik.
inline constexpr auto T_APF = 0x80; /* apostrof ' occured                        */


  /* change, spec repl, glue-cut, alts  - flags (type_art): */
inline constexpr auto T_CHANGE = 0x01; /* word change (only within dict intewrface) */
inline constexpr auto T_REPL = 0x02; /* special replacement                       */
inline constexpr auto T_GC = 0x04; /* glue-cut                                  */
inline constexpr auto T_ALTS = 0x08; /* alts available or not 1-st alts are considered*/
inline constexpr auto T_BRK = 0x10; /* fall a badly recognized symbol into  blank */
/* ===================================================================== */
/*               Spelling Checker Data Structure Chart                   */
/* ===================================================================== */
/*
    ROOTS:      obj (objstr)             part (partstr)     word (wrdstr)
    ------      ---                       [MAX_PARTS]       (dynamic list,
                     --------------       see below)
        obj info (blanks,...)    [1] types info      -------------
                         beg, end pos
        pos_part [ 0,x,x,N ]         pos[]: pos-list
                 |           art[]: art-id-list
        pos_part_nmb--->-             wrd (wordstr *) ->---                    |
        part (current, ref)->--  [2]  .....                |
        part_nmb (curr,nmb)->--|   ........                |
        part_max (max nmb, M)  |   ........                |
                   |    -->........                |
        pos (posstr)       |                               |
      [MAX_VIEW_SIZE+MAX_ART_SIZE]  -->  [M]  .....                |
    [1]   pos info :                                           |
         type                                              |
         orig_lt                                           |
         cur_alt                                           |
         tif_ref                                           |
         repl & glue-cut info                                     |
         .......                                           |
         alt_nmb [K]                                       |
         alt (altstr)                                      |
          [ABCSIZE]                                        |
          [1] alt info :                                       |
        * lt ------------> { ltr, prob }                   |
          orig sequential nmb in alt-list                  |
          orig prob                                        |
          type                                             |
          [2] ...........                                      |
          ...............                                      |
          [K] ...........                                      |
                                   |
    [2]   pos info                                             |
        ......                                             |
          [1] alt info                                         |
          ............                                         |
          [K] ........                                         |
                                   |
    .....................................                      |
   -->  .....................................                      |
  |     .....................................                      |
  |                                                                |
  |     [N]   pos info                                             |
  |           ......                                               |
  |           [1] alt info                                         |
  |           ............                                         |
  |           [k] ........                                         |
  |                                                                |
  |    *********************************************************   |
  |                                                                |
  |               word (wordstr)                                   |
  |       (dynamic list, pointers to imets are:  part[i]->wrd)     |
  |              ---------------                                   |
  |          <1>  next (wordstr *,    --->--------------           |
  |                     NULL for the last item)         |          |
  |               word info:                            |          |
  |                 type                                |          |
  |                 lth                                 |          |
  |                 voc prob                            |          |
  |                 estimations                         |          |
  |                 altn[]: alt-num-list                |          |
  |                 alt prob (descending order)         |          |
  |                                                     |          |
  |               pos (posstr *)                        |          |
  |              [MAX_WORD_SIZE]                        |          |
  |                [1] ..........                       |          |
   -----------<---     ..........                       |          |
           [P] ..........                       |          |
                            |          |
         <2>  ...............  <--------------------           |
         ....................                                  |
         <X>  .............  <---------------------------------
         ....................

         <Z>  ...............


  Note: P = part.end-part.end+1;

*/
/* ===================================================================== */
/*   object (set of positions) & values (alternatives) management info   */
/* ===================================================================== */


/*  for each alternative:                              */
/* --------------------------------------------------- */

 typedef struct altstr {

    struct letter orig;    /* original code & probability              */
    struct letter  * lt; /* ref to alt & prob                      */
    uchar seqnum;  /* sequential nmb in original alt list      */
                   /* 0, if was not available (then generated) */
    int16_t dif_wt;            /* weight of discrepancy with orig alts     */
/* ???
    uint16_t prob_BOX;
   ??? */
    uchar type;
                   /* T_ALPHA - alphabetic   */
                   /* T_DIG   - digital      */
                   /* T_CAP   - capital      */
                   /* T_LOW   - low case     */
/*    uchar type_sp;*/              /* T_DELIM  */
        } SALT;


/* ================================================= */
/* for each position                                 */
/* ------------------------------------------------- */

   typedef struct posstr {

    struct letter orig;         /* original ltr & prob                  */
    struct letter  * lt;    /* ref to current ltr & prob            */
    int16_t dif_wt;                 /* weight of discrepancy with orig alts */
/* ???
    struct matrBOX e_BOX;
     ??? */
                    /*   context info:   */
    uchar type;
                    /* T_ALPHA - all alts alphabetic   */
                    /* T_DIG   - all alts digital      */
                    /* T_MIXED - mixed (alphabet+digit)*/
                    /* T_CAP   - all capitals          */
                    /* T_LOW   - all low case          */
                    /* T_STMT  - beg of sentence       */
                    /* T_NAME  - name                  */

                    /*   blank, alts, space, hyphen info: */
    uchar type_sp;      /* T_LINE - new line begins here         */
                    /* T_BLANK   - blank (originally)        */
                    /* T_MYBLANK - T_BLANK is assigned by me */
                    /* T_ALTS  - alternatives available      */
                    /* T_SP1 - suspected space&it's available*/
                    /* T_SP2 - suspected space&it's not avail*/
                    /* T_HYPHEN - hyphen                     */
                    /* T_DELIM - an alt-delimiter takes place*/

    uchar type_art; /* artificial change (repl & glue-cut) flags:*/
                    /* T_REPL - special replacement          */
                    /* T_GC   - glue-cut                     */
    uchar art;          /* artificial change id                  */

    float prop_ind;             /*  proportionality index          */
    struct tifref tif_ref;      /* tiff specifications             */
    int16_t alt_nmb;                /* nmb of alternatives             */
    struct altstr alt[ABCSIZE]; /* list of alternatives' info      */

            } SPOS;

/* ================================================ */

/* for a set of positions (basic object):           */
/* ---------------------------------------          */

typedef struct objstr {
                   /* object's context specification:    */
    uchar type;
                  /* T_ALPHA -   pure alphabetic          */
                  /* T_DIG   - pure digital               */
                  /* T_MIXED - mixed (alphabetic+digital) */
                  /* T_CAP   - all capitals               */
                  /* T_LOW   - all low case               */
                  /* T_STMT - beg of sentence             */
                  /* T_NAME - name                        */

                  /*   blank, alts, space, hyphen info:  */
    uchar type_sp;    /* T_LINE - new line begins here            */
                  /* T_BLANK   - blanks (originally) exist    */
                  /* T_MYBLANK - blank assigned by me exist   */
                  /* T_ALTS - alternatives available          */
                  /* T_SP1 - suspected space & it's available */
                  /* T_SP2 - suspected space & it's not avail */
                  /* T_HYPHEN - hyphen exists                 */

    int16_t nmb;                  /* obj number in the input flow (read)      */
    struct tifref tif_ref;    /* tiff specification                       */
    int16_t pos_line;             /* new line position (if type_sp|=T_LINE)   */
    int16_t pos_hyphen;           /* hyphen position                          */
    int16_t blank_nmb;            /* nmb of blanks                            */
    int16_t pos_myblank;          /* position of blank generated by me, if any*/
    int16_t dif_wt;               /* weight of discrepancy with original alts */
    int16_t alt_nmb;              /* nmb of alternatives                      */

    struct posstr pos [MAX_VIEW_SIZE+1];/* positions: the last one is SPEC*/

    int16_t pos_part [MAX_WORD_SIZE]; /* list of object partitioning positions:
                   0,N       - if no partitioning,
                   0,x,x,x,N - if partitioning available
                   (because of hyphens & suspected spaces) */
    int16_t pos_part_nmb;         /* nmb of elements in the list above         */


   /* current state of the object: */
   /* ---------------------------- */

    struct partstr * part; /* ref to current item in part[]                 */
    int16_t part_nmb;      /* current item number in part[]                     */
    int16_t part_max;      /* max part number in part-array                     */
    int16_t part_beg;      /* curr part beg pos                                 */
    int16_t part_end;      /* curr part end pos                                 */
    int16_t part_begi;     /* beg index in obj->pos_part[] */
    int16_t part_endi;     /* end index in obj->pos_part[] */
    int16_t opt_part [MAX_WORD_SIZE]; /* list of best obj partitioning positions:
                   it is the copy of pos_part[], but
                   0,..x,0,x,0,x,..N - partitioning, so that
                    0 => no end & beg of parts,
                    x => end & beg of best parts chosen     */
    int16_t opt_mark;      /* mark of the best part chain, specified by opt_part*/
    int16_t opt_pen;       /* penalty of the best part chain                    */
    int16_t opt_entire;    /* nonzero, if the opt part-chain is entire          */
    int16_t voc_kind;      /* kind of voc where the word found:                 */
               /* 2 - dict (static)                                 */
               /* 1 - voc  (dynamic)                                */
    int16_t lthok;         /* lth of curr word piece found in dict/voc          */
    int16_t allowedlth;

    uchar type_art;  /* artificial change (repl & glue-cut) kind:   */
               /* T_REPL - special replacement                      */
               /* T_GC   - glue-cut                                 */
    int16_t art [MAX_VIEW_SIZE]; /* artificial change identifiers               */
    int16_t artn;          /* curr index in art[artn]                           */
    int16_t min_art;       /* curr min art id (left  bound of artbase)          */
    int16_t max_art;       /* curr max art id (right bound of artbase)          */
    int16_t art_minpos;    /* min pos of obj->pos[] curr used for part-changes  */

    uchar type_orig; /* original type (context) of curr part        */
    struct wordstr * word; /* ref to current word under treatment           */
    uchar wordchar [MAX_WORD_SIZE]; /* word as a char-chain         */
    int16_t nmb_wrdfound;  /* a nmb of words found for a current part           */

          } SOBJ;

 /*                 Reading object status                                  */
 inline constexpr auto S_NEWOBJ = 0;
 inline constexpr auto S_OLDOBJ = 1;

/* ============================================================ */
/*  words to choose the best:                                   */
/*    (word - a certain set of positions' representatives)      */
/* ============================================================ */

/*  for a word:                                    */
/* ----------------------------------------------- */

 typedef struct wordstr {

      struct wordstr * next;           /* ref to next word in part-word-list */
      struct posstr * pos[MAX_WORD_SIZE]; /* refs to obj pos-s               */
      uchar altn [MAX_WORD_SIZE]; /* alt numbs for correspondent poss*/
      uchar alt_doubt [MAX_WORD_SIZE]; /* alt doubt values, received */
                    /* by back_recog (for corresp pos-s  */
      uchar type;
                  /* T_ALPHA - all alts alphabetic       */
                  /* T_DIG   - all alts digital          */
                  /* T_CAP   - all capitals (in fact)    */
                  /* T_LOW   - all low case (in fact)    */
      uchar type_sp;
                 /* T_BLANK   - blank (originally)        */
                 /* T_DELIM - an alt-delimiter takes place*/
      int16_t lth;                /* word length                         */
      int16_t voc_prob;           /* voc (static or dynamic) probability */
      int16_t voc_kind;           /* kind of voc where the word found:   */
                  /* 3 - pure digital word (consid.to be in voc) */
                  /* 2 - dict (static)                   */
                  /* 1 - voc  (dynamic)                  */
      uchar type_art; /* artificial change (repl & glue-cut) kind:*/
                  /* T_REPL - special replacement take place  */
                  /* T_GC   - glue-cut take place             */
      uchar art [MAX_WORD_SIZE]; /* artificial change identifiers */

      int16_t dif_wt;             /* weight of discrepancy with original alts */
      int16_t low_alt_nmb;        /* nmb of alts with prob < PROB_ALLOWED */
      int16_t bad_alt_nmb;        /* nmb of alts with prob < PROB_MIN     */
/*??? int16_t gen_alt_nmb;*/      /* nmb of alts generated from blanks    */
      int16_t mark;               /* generalized word estimation          */
      int16_t mark_doubt;         /* estimation of word's uncertainty :   */
                  /* is set by post-recog when the word   */
                  /* isn't the best by mark               */
         } SWORD;

/* ============================================================ */
/*  best words within object parts:                             */
/*  (partitioning may be caused by hyphens & suspected spaces)  */
/* ============================================================ */

typedef struct partstr
 {
  int16_t beg;                        /* part id: beg position    */
  int16_t end;                        /* part id: end position    */
  int16_t begi;                       /* beg index in obj->pos_part[] */
  int16_t endi;                       /* end index in obj->pos_part[] */
  uchar posn[MAX_WORD_SIZE]; /* part positions - list */
  int16_t lth;                        /* nmb of elements in the list above    */
                  /* part context specification:          */
  uchar type;             /* T_CHEESE   - quantity ( set of digits suspected.)*/
                  /* T_ALPHA -   pure alphabetic          */
                  /* T_DIG   - pure digital               */
                  /* T_MIXED - mixed (alphabetic+digital) */
                  /* T_CAP   - all capitals               */
                  /* T_LOW   - all low case               */
                  /* T_STMT - beg of sentence             */
                  /* T_NAME - name                        */

                  /*   blank, alts, space, hyphen info:  */
                  /* only blanks are valuable for a part */
  uchar type_sp;      /* T_LINE - new line begins here            */
                  /* T_BLANK   - blanks (originally) exist    */
                  /* T_MYBLANK - blank assigned by me exist   */
                  /* T_ALTS - alternatives available          */
                  /* T_SP1 - suspected space & it's available */
                  /* T_SP2 - suspected space & it's not avail */
                  /* T_HYPHEN - hyphen exists                 */

  int16_t blank_nmb;              /* nmb of blanks                            */
  int16_t dif_wt;                 /* weight of discrepancy with original alts */
  int16_t alt_nmb;                /* nmb of alternatives                      */

  uchar type_art;     /* artificial change (repl & glue-cut) kind:*/
                  /* T_REPL - special replacement take place  */
                  /* T_GC   - glue-cut take place             */
  uchar art [MAX_WORD_SIZE]; /* artificial change identifiers     */

  struct wordstr * word;      /* ref to curr word: last is 1-st in list   */
 }  SPART;

/* ============================================================ */
/*  struct of special replacements & glue-cut definition:       */
/* ============================================================ */
// 08-13-93 08:50pm, Mike
//
//typedef struct artstr
// {
//  uchar sr1;       /* code1 of what replace */
//  uchar sr2;       /* code2 of what replace */
//  uchar obj1;      /* code1 by what replace */
//  uchar obj2;      /* code2 by what replace */
//  uchar objt1;     /* type of obj1          */
//  uchar objt2;     /* type of obj2          */
//  uchar objts1;    /* type_sp of obj1       */
//  uchar objts2;    /* type_sp of obj2       */
//  uchar cond_sr1;  /* cond1 for sr1         */
//  uchar cond_sr2;  /* cond2 for sr2         */
//  uchar cond_sr12; /* cond12 for sr1&sr2    */
//  uchar cond_obj12x;/* cond12 for obj1&obj2 to check before */
//  uchar cond_obj12r;/* cond12 for obj1&obj2 to check after  */
// } ARTS;

inline constexpr auto MAX_ARTS = 41;

/* ====================================================================== */
/* Multipliers for estimation of object, word, positions, letters         */
/* They are used both for object & words rejection and making best choice */
/* ====================================================================== */
/*                      Object rejection multipliers:                     */
/* ====================================================================== */
inline constexpr auto RMobj_no = 67;
inline constexpr auto RMobj_max_blank = 3;
inline constexpr auto RMobj_min_lth = 2;

inline constexpr auto MINlth_for_space = 3; /* Min lth of part to convert appropriate   */
                /* Susp space into space if another bounding*/
                /* part was not found.                     */


inline constexpr auto RMobj_blank_pen = 100;
inline constexpr auto RMobj_spsp_pen = 40;
/* ====================================================================== */
/*                      Part rejection multipliers:                       */
/* ====================================================================== */

/*
*/
inline constexpr auto RMpart_blank_pen = 80;

inline constexpr auto RMpart_artno = 45;
inline constexpr auto RMpart_art_max_blank = 2;
#define RMpart_art_minlth_low RMobj_min_lth+1
#define RMpart_art_minlth_cap RMobj_min_lth+2
#define RMpart_art_minlth_nam RMobj_min_lth+2
/* ====================================================================== */
/*                      Word rejection multipliers:                       */
/* ====================================================================== */
inline constexpr auto RMwrd_stop = 261;
inline constexpr auto RMwrd_no = 241;
#define RMwrd_minlth_low RMobj_min_lth

#define RMwrd_minlth_cap RMobj_min_lth+1
#define RMwrd_minlth_nam RMobj_min_lth+1
 /*
#define RMwrd_minlth_cap RMobj_min_lth
#define RMwrd_minlth_nam RMobj_min_lth
  */
inline constexpr auto RMwrd_bad_alt_nmb = 80;
inline constexpr auto RMwrd_low_alt_nmb = 40;
inline constexpr auto RMwrd_dif_alt_wt = 20;
inline constexpr auto RMwrd_repl_alt = 10; /* negative: special replacement done      */
inline constexpr auto RMwrd_gc_alt = 15; /* negative: glue-cut            done      */
/* ====================================================================== */
/*                      Object evaluation multipliers:                    */
/* ====================================================================== */
/* ====================================================================== */
/*                      Word evaluation multipliers:                      */
/* ====================================================================== */
inline constexpr auto VMwrd_min = 15; /* positive - negative (min to accept)     */
inline constexpr auto VMwrd_sure = 25; /* positive - negative (mark+mark_doubt)   */
                /* (min to be sure if no alternative words)*/
inline constexpr auto VMwrd_bad_alt_nmb = 10; /* negative */
inline constexpr auto VMwrd_low_alt_nmb = 5; /*8*/  /* negative */
#define VMwrd_voc_prob     70  /* 60*/  /* positive -- Lepik set up to 60 from 50
                * due to stdc20-8  (INMOS                */
inline constexpr auto VMwrd_contxt_ok = 9; /* positive: context of word = cont of obj */
inline constexpr auto VMwrd_dif_alt_wt = 6; /* negative */
inline constexpr auto VMwrd_repl_alt = 5; /* negative: special replacement done      */
inline constexpr auto VMwrd_gc_alt = 7; /* negative: glue-cut            done      */
inline constexpr auto VMwrd_change = 5; /* negative: change of word      done      */
inline constexpr auto VMwrd_delim = 30; /* negative: delimeter in a word chain     */
inline constexpr auto VMwrd_alts = 2; /* negative: not first alts are presented  */
/* ====================================================================== */
/*                      Position evaluation multipliers:                  */
/* ====================================================================== */
/* ====================================================================== */
/*                      Letter evaluation multipliers:                    */
/* ====================================================================== */
/* ====================================================================== */

/*********************************************************/
#define R_H 48          /* raster height */
#define R_W 128         /* raster width (in dots) */
#define R_S R_H*R_W/8   /* raster size */


/* #define WIDE_LETTER   1.90 */        /*  see spellart.c */
/* #define WIDE1_LETTER  0.55 */        /*  see spellart.c */
/* #define NARROW_LETTER 0.2  */        /*  see spellart.c */


/**********************************************************/
#define batch_run sp_batch_run
//#define list sp_list
//#define tableBOX sp_tableBOX

inline constexpr auto TWICE_ERR = 0x3; /* spelling rerun on the page */
inline constexpr auto WRONG_FILE = 0x5; /* incorrect ed-file */
/************************************************************/
/****                   STATISTIC COLLECTION             ****/
/************************************************************/
typedef struct stat_of_replace
    { uchar   was;
      uchar    be;
      int16_t     no;
    } RSTAT;


typedef struct wordstack
    { WTOKEN  * * last;
      int16_t          depth;
    } WSTACK;


//#include "msgerr.h"

// 08-13-93 08:41pm, Mike
// 6-bit dictionary ...
#include "speltab.h"

#endif   //#ifndef __SPEL__DEFS__
