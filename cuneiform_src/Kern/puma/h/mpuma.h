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
#ifndef __MPUMA_H__
#define __MPUMA_H__

#include <memory>
#include "resource.h"
#include "puma.h"
#include "pumadef.h"
#include "mymem.h"
#include "ccom.h"
#include "ced.h"
#include "cfio.h"
#include "cpage.h"
#include "criimage.h"
#include "cstr.h"
#include "ctiimage.h"
#include "cline.h"
#include "exc.h"
#include "rblock.h"
#include "rline.h"
#include "rfrmt.h"
#include "rout.h"
#include "rpic.h"
#include "rpstr.h"
#include "rstr.h"
#include "rstuff.h"
#include "rverline.h"
#include "rmarker.h"
#include "rselstr.h"
#include "mpumatime.h"
#include "rsl.h"
#include "rreccom.h"
#include "rcorrkegl.h"

// What the caller sets through PUMA_SetImportData; defined in puma.cpp.
struct PumaOptions
{
    uint32_t nLanguage = 7;
    uint32_t nSecondLanguage = (uint32_t)-1;	// PUMA_Word32_SecondLanguage
    Bool32 bMendWords = TRUE;	// PUMA_Bool32_MendWords
    uint32_t nWorkers = 1;	// PUMA_Word32_Workers
    Bool32 bSpeller = TRUE;
    Bool32 bOneColumn = FALSE;
    Bool32 bFax100 = FALSE;
    Bool32 bDotMatrix = FALSE;
    Bool32 bBold = TRUE;
    Bool32 bItalic = TRUE;
    Bool32 bSize = TRUE;
    uint32_t nFormat = 1;
    uchar nUnrecogChar = '~';
    uint32_t nPictures = 1;
    uint32_t nTables = 1;
    const char *pUserDictName = "";
    const char *pSerifName = "Times New Roman";
    const char *pSansSerifName = "Arial";
    const char *pCourierName = "Courier New";
    Bool32 bAutoRotate = FALSE;
    Rect32 RectTemplate = { -1, -1, -1, -1 };  // the area to recognize
    char szLayoutFileName[256] = "Layout.bin";
    uchar nSpecialProject = 0;
};
thread_local extern PumaOptions puma_opt;

// The page being recognized and what recognition made of it; defined in puma.cpp.
struct PumaPage
{
    char szInputFileName[260] = {};
    puchar pRecogDIB = NULL;
    const char *pRecogName = NULL;      // the image name in CIMAGE
    CIMAGEBITMAPINFOHEADER info = {};   // of the user image
    CCOM_handle hCCOM = NULL;
    CPAGE_page hCPAGE = NULL;
    CED_page hEdPage = NULL;
    char global_buf[64000] = {};        // the special project text (PUMA_GetSpecialBuffer)
    int32_t global_buf_len = 0;
};
thread_local extern PumaPage puma_pg;

// The caller's progress callbacks; defined in puma.cpp.
struct ProgressFns
{
    FNPUMA_ProgressStart Start = NULL;
    FNPUMA_ProgressFinish Finish = NULL;
    FNPUMA_ProgressStep Step = NULL;
};
thread_local extern ProgressFns progress_fn;
//allex


Bool32 IsUpdate(uint32_t flg);
void SetUpdate(uint32_t flgAdd, uint32_t flgRemove);
//typedef struct
//	{
//	uint32_t dwBeg;   // Начало текущего диапозона
//	uint32_t dwEnd;	// Конец
//
//	uint32_t dwStep;  // текущий номер шага
//	char * name;	// текущее название шага
//	} PRGTIME;
//////////////////////////////////////////////////////////////////
// 07.07,2000 Allex
// Вынес Бинаризацию наверх из PreProcessImage
//////////////////////////////////////////////////////////Allex
/////////////////////////////////////////////////////////////////////////////////////////////////////
//functions
void SetReturnCode_puma(uint32_t rc);
char * GetModulePath();
char * GetModuleTempPath();
char * GetResourceString(uint32_t id);

Bool32 InitMem(void);
void DoneMem(void);
void GiveMainBuff(void **vvBuff, int *Size);
void GiveWorkBuff(void **vvBuff, int *Size);

//use SJTL.dll
void My_SJTL_Init(void);
void My_SJTL_Done(void);

Bool32 ModulesInit(Handle ghStorage);
Bool32 ModulesDone(Handle ghStorage);
char * GetModulesString(uint32_t dwError);

Bool32 Layout(puchar lpdata);
Bool32 Recognize();
void UnifyScripts(CED_page page);	// words.cpp
void MendWords(CED_page page);	// words.cpp
void ForgetOtherWords();	// words.cpp

void InitDebug();

// Enum.cpp
long _EnumFormats(long prev);
long _EnumCodes(long f, long prev);
long _EnumLanguage(long prev);
long _EnumFormatMode(long prev);
long _EnumTable(long prev);
long _EnumPicture(long prev);

// common.cpp
void ClearAll(void);
Bool32 rexcProgressStep(uint32_t);
Bool32 ExtractComponents(Bool32 bIsRotate, CCOM_handle * prev_ccom, puchar name);
Bool32 RemoveLines(Handle hccom, CPAGE_page hcpage, puchar * pDIB);
void SetOptionsToFRMT(void);
// Функции прогресс индикатора.
// 1. Для инициализации внутреннего счетчика надо вызвать InitPRGTIME. Возвращает TRUE, если выполняется впервые
// 2. Внутри одной функции разбиение идет всегда от 0 до 100 процентов
// 3. Перед вызовом функции надо установить диапозон прогресса для этой функции в масштабе 0 - 100
//		Для этого надо выполнить StorePRGTIME(uint32_t beg, uint32_t end);
// 4. После возврата из этой функции надо восстановить счетчик функцией RestorePRGTIME(PRGTIME prev)
//		Параметром этой функции должно быть возвращаемое значение функции StorePRGTIME
// 5. В конце функции вызвать DonePRGTIME
void ResetPRGTIME();
Bool32 InitPRGTIME();
Bool32 DonePRGTIME();
PRGTIME StorePRGTIME(uint32_t beg, uint32_t end);// Устанавливает дапозон изменений, который учитывается в  ProgressStep
void RestorePRGTIME(PRGTIME prev);// Устанавливает дапозон изменений, который учитывается в  ProgressStep

void ProgressStart();
void ProgressFinish();
Bool32 ProgressStep(uint32_t step, char*name, uint32_t percent);
Bool32 SetupRecognition(int language, const PAGEINFO &info, CPAGE_page hCPAGE);
// pass2lines.cpp: reads the lines again, in several threads when it may
// The second pass over the lines, with the threads that share it (pass2lines.cpp).
class Pass2Helpers
{
public:
	Pass2Helpers();
	~Pass2Helpers();	// waits for the threads
	void prepare();		// starts them, before the first pass
	Bool32 readLines();
private:
	class Threads;
	std::unique_ptr<Threads> threads_;
};
Bool32 ProgressStepLayout(uint32_t step, uint32_t percent);
Bool32 ProgressStepLines(uint32_t step, uint32_t percent);
Bool32 ProgressStepTables(uint32_t step, uint32_t percent);
Bool32 ProgressStepSearchTables(uint32_t step, uint32_t percent);
Bool32 ProgressStepAutoLayout(uint32_t step, uint32_t percent);
/////////////////////////////////////////////////////////////////////////////////////////////////////
// Allex (перенесено в pumadef.h
//#define NAME_IMAGE_INPUT		"Исходное изображение"
//#define NAME_IMAGE_BINARIZE    "Бинаризованное изображение"
//#define NAME_IMAGE_DELLINE		"Изображение со снятыми линиями"
/////////////////////////////////////////////////////////////////////////////////////////////////////
//
Bool32 PreProcessImage();
Bool32 BinariseImage();

Bool32 ConverROUT(char * lpOutFileName, int32_t lnFormat, int32_t lnCode,
		Bool32 bAppend);
// PDF, DOCX or LaTeX of the current page (document.cpp)
Bool32 SaveDocument(const char *lpOutFileName, int32_t lnFormat);
uint32_t ConverROUTtoMemory(CED_page hEd, int32_t lnFormat, int32_t lnCode,
		Byte * lpMem, uint32_t size);
//////////////////////////////////////////////////////////////////////////////////

#endif
