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


#include <vector>
#include "wind32.h"
#include "recdefs.h"

//typedef unsigned char uchar;


	#ifdef WIN_MOD
	    #define FUL
	#endif
//#define MAX_ALT 4
inline constexpr auto DELTA_TITLE = 4;
//#define CMP
//------Значения поля TITLE_WORD.W_GEN.W_Spell-------
// SPELL_NOT - слово не пропущено через SPELL (либо вообще не было обращения
//   к SPELL_CHECK, либо слово недостойное);
// SPELL_FIND - слово либо его производное по правилам словообразования найдено;
// SPELL_NOFIND - слово либо его производное по правилам словообразования не найдено;
// SPELL_CORR - в пределах данного радиуса поиска нашлись подсказки к слову
// SPELL_PART - данное слово есть часть слова
//     (либо за счет переноса, либо за счет слияния слов)
inline constexpr auto SPELL_NOT = 0;
inline constexpr auto SPELL_FIND = 1;
inline constexpr auto SPELL_CORR = 2;
inline constexpr auto SPELL_PART = 3;
inline constexpr auto SPELL_NOFIND = 4;
//---Кодировка языков (Может быть сумма нескольких слагаемых)---
//#define CYR 1
//#define UKR 2
//#define ENG 4

#define FIRST 0
inline constexpr auto NEXT = 1;

struct h_par_ful; using PAR_FUL = h_par_ful;


inline constexpr auto MAX_VALUE = 10;

/* In-memory structures: natural alignment (they hold pointers). Only
   TITLE_FUL is read from a file as a whole and stays packed. */

//#define ID_SYM struct h_id_sym /*Идентификатор символа*/
struct h_srect; using SRECT = h_srect;
struct h_zn; using ZN = h_zn;
struct h_title_zn; using TITLE_ZN = h_title_zn;
struct h_alt_spell; using ALT_SPELL = h_alt_spell;
struct h_title_word; using TITLE_WORD = h_title_word;
struct h_title_str; using TITLE_STR = h_title_str;
struct h_title_ful; using TITLE_FUL = h_title_ful;
struct h_w_gen; using W_GEN = h_w_gen;
struct h_alt_zn; using ALT_ZN = h_alt_zn;
struct h_s_gen; using S_GEN = h_s_gen;
struct h_recog_modes; using RECOG_MODES = h_recog_modes;
struct h_coor_comp; using COOR_COMP = h_coor_comp;
//ID_SYM { unsigned char col,str,comp,word; };
struct h_srect {int left,top,right,bottom;};
inline constexpr auto LEN_START = 3;
struct h_coor_comp
{
	uchar  start_pos[LEN_START];
	uchar  buf;
	short lenght;
};
struct h_title_zn { uchar Z_Code; // identification code header (= 0)
           ID_SYM Z_Id; // identification code
           uchar Z_Gen;  //Родословная знакоместа
           SRECT Z_Rect;// Frame
           SRECT Z_RealRect;// Real frame
           uchar Z_Num_Alt;// # of alternatives
           uchar Z_NumComp;
         };
struct h_alt_zn { uchar a_Code; //Код символа
         uchar a_Base; //Номер базы
         uchar a_Prob;
         uchar a_language;
         uchar a_SpellNoCarrying;
         uchar a_FlagCupDrop;
         uchar a_Spell;
         float a_Dist;//Дефект распознавания
       };
struct h_zn { TITLE_ZN Title;     //Заголовок знакоместа
     ALT_ZN Alt[REC_MAX_VERS];//Альтернативы
   };

struct h_w_gen { uint16_t W_NumSym; //Число символов
        uchar W_Spell;  //Spell-Check
        uchar Reserv[2];
		uint16_t FontNumber;
		uint16_t FontSize;
      };
struct h_alt_spell { uchar Len; //Длина подсказки с завершающим \0 (счет - с 1)
            uchar Reserv;
            int  Penalty;//Штраф в метрике SPELL до данной альтернативы
            char *Alt; //Сама альтернатива - строка в формате С
          };

struct h_title_word { uchar Z_Code; //Опознавательный код заголовка (=1)
             W_GEN W_Gen; //Родословная слова
             //SRECT W_Rect;//Рамка
             int NumAltSpell; //Число подсказок
             int PosFirstCorr;//позиция первой правки типа Ins,Del
             ALT_SPELL *AltSpell;//Подсказки
             uint16_t W_Attr; //Атрибуты слова
              uchar Dummy[DELTA_TITLE];
           };

struct h_s_gen {
			uint16_t S_NumWord;//Число слов в строке
		    uchar HeadLine;
			uchar Reserv[2];
      };

struct h_title_str {
			uchar     Z_Code;       //Опознавательный код заголовка (=2)
            S_GEN    S_Gen;        //Родословная строки
            SRECT    S_Rect;       //Base Line
			SRECT    S_Real_Rect;  //Координаты строки
            uint16_t     S_Attr;       //Атрибуты строки
			uint32_t   S_Flags;      //NEGA_STR vmk 10-06-2001
				uchar Dummy[DELTA_TITLE];
          };
struct h_recog_modes
{
	uchar s[10];
};

//Стр-ры описания узлов дерева колонок в файле
typedef struct h_addrXX
{
	short ind,lev;
} ADDR; //Древес.адрес=Nна уровне+Nуровня

typedef struct h_lev
{
	SRECT bnd; uint16_t SpecInt;
	int kp;
	ADDR *Addr;/*[kp+1],если kp>=0*/
} LEV;

#pragma pack(push,1)
struct h_title_ful
{ uint16_t wFHSize; //Размер заголовка файла
  uint16_t wZHSize; //Размер локал.заголовка знакоместа, слова или строки
uint32_t dNumZ;  //Количество знакомест в файле
  char StrLogo[16];
  char StrVer[2];//Номер версии без точки
  RECOG_MODES Recog_Modes;//Характеристики процесса распознавания
uint32_t FntNameOffset;//Смещение секции имен баз в файле
uint32_t ColOffset;//Смещение секции колонок в файле
uint32_t ZOffset;  //Смещение секции знакомест в файле
  uchar ProcSpell;//Признак обработки Spell
  uchar Reserv_1;
  uint16_t nWord;    // Число слов
  uint16_t nStr;     // Число строк
  uchar Reserv[26];
  //uchar *Reserv;//malloc(size=wFHSize-46)
};
#pragma pack(pop)
static_assert(sizeof(TITLE_FUL) == 80, "TITLE_FUL is the 80-byte file header");
struct h_par_ful; using PAR_FUL = h_par_ful;
struct h_par_ful
{ char KodNoRecog;//Код нераспознан. символа для b_find
  char KodNoRecogOut;//Код нераспознан. символа для выходного текста
  int  NumAlt; //Макс.число искомых подсказок для SPELL
  int IndexDelta; //Индекс набора функций расчета метрики на словах
  float RelKrit;//Критерий отношения ближайших соседей
  float RelDistAltOCR;//Критерий отношения дистанций OCR-Alt
  // 0 - стандартный SPELL-способ
  // 1 - модульная метрика Spell-OCR
  // 2 - квадратичная метрика Spell-OCR
  int AllowSpell;
  //Параметры корректора по однородности
  int AllowCorr; //Разрешение коррекции слова по признакам однородности
  int AllowCorrShift; //Разрешение коррекции Shift
  int AllowCorrChifLet; //Разрешение коррекции Б/Ц
  int AllowCorrRusLat; //Разрешение коррекции по языку
  int AllowCorrFnt; //Разрешение коррекции по шрифту
  float DelStick; //Критерий выпрыгивания за рамку строки
  int AllowTestChifCl;//Разрешение использования внеш.Alt при тесте Б/Ц
  int AllowTestLangCl;//Разрешение использования внеш.Alt при тесте Рус/Лат
  int AllowCorrChifCl;//Разрешение использования внеш.Alt при Corr  Б/Ц
  int AllowCorrLangCl;//Разрешение использования внеш.Alt при Corr  Рус/Лат
uint32_t IntervalTimer;
  //Пока не используются
  int  ThresholdDist;//Порог в словной метрике для SPELL(радиус поиска в базе)
  float k1; //Weight NoCoincide Char
  float k2; //Weight NoRecog Char
  float gam_Ins;
  float gam_Del;
};

//---Прототипы функций
//int OpenFullOut(char *FileName);
//int FormatStr(int nc,SRECT *Bnd,char ***Str,int **Ksym,int ncOut);
uchar KoderSym(uchar Base,uchar Kod);
int PASC GenFullTxt(char *FileNameFul,char *FileNameOut);
int AnalysLocationPairRect(SRECT b1,SRECT b2);
int BelongPointRect(SRECT b1,int x,int y);
int CalcMoveSep(SRECT b1,SRECT b2,int *dx1,int *dy1);
int OrderBndTxt(SRECT *BndColTxt);
void MoveOneCol(SRECT *Bnd,int dx,int dy);
int FreeStructFull(void);
int RtfFreeStructFull(void);
//int SaveFull(char *FileName);
void init1_par_ful(void);
//int ChooseBestWord(ZN *Zn,TITLE_WORD t,char *word,float k1,float k2,
//    float gam_Ins,float gam_Del);
//int ChooseRelationMin(TITLE_WORD t);
float FindPosDel(ZN *Zn,int kz,char *y,float k1,float k2,float D_Max,float gam,
      int *pos);
float FindPosIns(ZN *Zn,int kz,char *y,float k1,float k2,float D_Max,float gam,
      int *pos);
float DistDel(ZN *Zn,int kz,char *y,float k1,float k2,float D_Max,float gam,
      int pos);
float DistIns(ZN *Zn,int kz,char *y,float k1,float k2,float D_Max,float gam,
      int pos);
float DistEqNum(ZN *Zn,int kz,char *y,float k1,float k2,float D_Max);
float DistAltZn(ZN x,char y,float k1,float k2,float D_Max);
//float DistMaxWord(ZN *Zn,int kz);
//float Dist2MaxWord(ZN *Zn,int kz);
//--FullSpellFull--
//int GenFullSpellFull(char *FileNameFul,char *FileNameOut,int CodLang,
//    char *NameCorr);
int PASC GenFullSpellFull(char *FileNameFul,char *FileNameOut,INF_TREE *Inf);
int GetNextAltWord(ZN *WordAlt,int k,int Reg,int CodLang,uchar *word,float *dist);
int TstCarry(int nc,int ns,int nw);
//int TestPunctuationMarks(char sym);
//int init_ful();
int AllowWordLang(uchar *word,int CodLang);
int TstCarry(int nc,int ns,int nw);
int PutStructAltSpell(uchar *buf,uint16_t  *Dist,TITLE_WORD *t);
int InsertWord(int nc,int ns,int nw,ZN *zi,int kz);
//int TstNameOwr(uchar LastCod,uchar FirstCod);
//uchar GetAlt(int nc,int ns,int nw,int nz,int na);
//int PASC InitSpell(char *PathName,int cod,int TypeDoc1);
#ifndef WIN_MOD
//void AnsiToOem(const char *word1,char *word2);
//void OemToAnsi(const char *word1,char *word2);
#endif
//uint16_t Penalty1LenWord(int n);
int NormParSpellOCR(ZN *z,int kz,int flo,uint16_t *reinst,uint16_t *reinstb,uint16_t *redel,
    uint16_t *reelse,uint16_t *reunknow,float *del,uint16_t *porog);
int Norm2ParSpellOCR(ZN *z,int kz,int flo,uint16_t *reinst,uint16_t *reinstb,uint16_t *redel,
    uint16_t *reelse,uint16_t *reunknow,float *del,uint16_t *porog);
int FindWord(int flo,ZN *z,uchar *word,uchar *buf,uint16_t *DistMin,uint16_t *porog1,
TITLE_WORD *t,uint16_t MaxAltSpell);
//void SetTimerOwn(DWORD NumMs);
//int PASCAL _export killOwn(void);
//--SpelOneWord--
int CloseSpell(void);
int PASC SpellOneWord(uchar *in,uchar *out,int MaxAltSpell);
int PASC CorrOneWord(uchar *in,uchar *out,
         uchar LastCod,int fl_all,int HeadLine,SRECT *bnds);
//--SpelNewOneWord--
typedef int (CALLBACK *FUNC_GEN_FULWORD)(ID_SYM id,ZN *z,int MaxZn);
//int  PASC InitOneSpell(FUNC_GEN_FULWORD AddrFuncGenFulWord);
//void PASC CloseOneSpell(void);
int PASC FindOneWord(ID_SYM id,int Reg,char *OutWord);
int PASC FindOneWord1(ZN *zBuf,int NumZnWord, int Reg,char *OutWord);
//--Query FullFile--
int InsertWordFirstAlt(int nc,int ns,int nw,char *s,SRECT *frm);
//int DelWordFul(int nc,int ns,int nw);
//--util--
void bounds_rect(int ii,SRECT *bnd,int nx);
void image_r(SRECT *b);
//---КОРРЕКТОР ПО ОДНОРОДНОСТИ
//Возможные языки слова
inline constexpr auto RUS = 0;
//Признаки Ц/Б
#define LET 1
//Верхний/нижний регистры
inline constexpr auto UPP = 0;
inline constexpr auto LOW = 1;
//Возможные позиции знакомест в слове
#define FIRST 0
inline constexpr auto MIDDLE = 2;
//Значения параметра Action
#define TEST 0



typedef int (*REGLE)(uchar kod);

struct h_feat_let; using FEAT_LET = h_feat_let;
struct h_feat_let
{ uint Lang:1; // 0 - R, 1 - E
  uint Let:1;  // 1 - Letter, 0 - нет
  uint Chif:1; // 1 - цифра (0...9 * + - =)
  uint Shift:1;// 0 - Upper Case, 1 - Lower Case
  uint PosUpLine:1;//Позиция на верх.линейке:=UPP,если выступает и LOW,если на линейке
  uint PosDownLine:1;//Позиция на ниж.линейке:=UPP,если выступает и LOW,если на линейке
  uint ImUppLow:1;//Сходство начертания больших и малых букв
  uint DelimSubWord:1;// - ( ) [ ] { } " '
  uint IndCl:6;//Индекс кластера перепутыванмя,если > 0
  uint Reserv:2;
  //uchar RusLat;//Коды сходных по написанию букв др.яз. или 0
};

//int Init_FeatLet(void);
uchar Get1Alt(ZN *z,int na);
int GetFeatLet(ZN *z,int fl_all,int fl_Ext,REGLE Regle);
int R_Chif(uchar cod);
int R_Let (uchar cod);
int R_Rus (uchar cod);
int R_Lat (uchar cod);
int R_Upp (uchar cod);
int R_Low (uchar cod);
int TestWordFeat(ZN *z,int kz, int fl_all,REGLE Regle1, REGLE Regle2);
int TestWordChifLet(ZN *z,int kz,int fl_all);
int TestWordLang(ZN *z,int kz,int fl_all);
int CorrFeat(ZN *z,int kz,REGLE Regle);
int CorrWordChifLet(ZN *z,int kz,int fl_all);
int CorrWordLang(ZN *z,int kz,int fl_all);
int CorrWord(ZN *z,int kz,uchar LastCod,int fl_all,int HeadLine,SRECT *bnds);
int TestStickUpp(ZN *z,SRECT *bnds);
int GetFeatShift(ZN *z,int fl_all,SRECT *bnds);
int TestWordShift(ZN *z,int kz,int fl_all,SRECT *bnds);
int CorrWordShift(ZN *z,int kz,uchar LastCod,int fl_all,int fl_bnd,int fl_ExtAlt,
    int Lang,int HeadLine,SRECT *bnds);
int CorrShift(ZN *z,int flUppLow,int fl_bnd,int fl_ExtAlt,int fl_all,int Lang,
    int PosWord,SRECT *bnds);
int CorrWordFnt(ZN *z,int kz,int fl_all);
int TestWordFnt(ZN *z,int kz,int fl_all);
int GetAllowExtAlt(int Action,REGLE Regle);
int CorrFul(void);
int EstRectWordFul(int nc,int ns);
int EstRectWord(SRECT *frm,int ksym,SRECT *bnd);
int AllowRelDistAltOCR(ZN *z,int alt1,int alt2);
//---------RTF-converter----------
//int FullRtf(FILE *fpFileNameFul,char *FileNameOut);
void MyUnionRect(SRECT *s1,SRECT *s2,SRECT *u);

// (was #pragma pack(1))
//#ifdef FUL

  //#define PASCAL
  //#define FAR
  //#include "vocab.h"

//#endif
// (was #pragma pack(2), left active for every later declaration)
#include "tabl.h"

// The text of the page split into columns, strings and words;
// defined in util_spl.cpp.
struct FulText
{
  int16_t NumCol = 0;
  std::vector<int16_t> NumStr;       //[nc]: number of lines - 1
  std::vector<uint32_t> UserNumber;  //[nc]
  std::vector<uint32_t> FragFlag;    //[nc]
  int k_col[MAX_LEV+1] = {};    // the tree
  int k_lev = 0;
  ZN ****Zn = NULL;             //[nc][ns][nw][nz]
  TITLE_STR **TitleStr = NULL;  //[nc][ns]
  TITLE_WORD ***TitleWord = NULL; //[nc][ns][nw]
  PAR_FUL par_ful = {};
  SUB_ALLOC SubZn = {};         // memory of Zn, TitleStr, TitleWord
};
thread_local extern FulText ful;
void FreeClustOCR(void);
//#ifdef BLANK
//void ExtrKnot(KNOTT *Curr,KNOTT **back,KNOTT **next);
//void ReverseInsertKnot(KNOTT *Curr,KNOTT *back,KNOTT *next);
//int PASC GenFullTxtfromTree(char *FileNameFul,char *FileNameOut,INF_TREE *Inf);
void PASC OnBreakFrm(int ExtBreak_on);
//int FormatKnot(KNOTT *Knot,SRECT *Bnd,char ***Str,int **Ksym);
//int compKNOTT_RectBottom(KNOTT **a,KNOTT **b);
//int compKNOTT_RectRight(KNOTT **a,KNOTT **b);
int CorrFulCell(KNOTT **AllT,int nT,INF_TREE *Inf);
int CorrCol5_7(int nc);
//#endif
//Изменения Ful-формата
// 1.В заголовке файла после поля ZOffset (смещение секции знакомест)
// добавилось поле uchar ProcSpell;//Признак обработки Spell
// 2. После чтения OpenFul вместо поля W_Rect (8 байт) в TitleWord - другие поля
//TITLE_WORD { uchar Z_Code; //Опознавательный код заголовка (=1)
//             W_GEN W_Gen; //Родословная слова
//             //SRECT W_Rect;//Рамка
//             int NumAltSpell; //Число подсказок
//             int PosFirstCorr;//позиция первой правки типа Ins,Del
//             ALT_SPELL *AltSpell;//Подсказки
//             uint16_t W_Attr; //Атрибуты слова
//           };
//ALT_SPELL { uchar Len; //Длина подсказки с завершающим \0 (счет - с 1)
//            uchar Reserv;
//            int  Penalty;//Штраф в метрнике SPELL до данной альтернативы
//            char *Alt; //Сама альтернатива - строка в формате С
//          };

#include "undef32.h"


