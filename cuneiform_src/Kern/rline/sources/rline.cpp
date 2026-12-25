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

// ============================================================================
//
// ============================================================================


#include <vector>
#include <stdlib.h>
#include <memory.h>
#include <fstream>
#include <stdio.h>
#include <assert.h>

#include "resource.h"
#include "rline.h"
#include "cline.h"
#include "ctiimage.h"
#include "cpage.h"
#include "lns.h"
#include "pumadef.h"
#include "rshelllinescom.h"

#include "compat_defs.h"









int32_t hMinInterval = 10;
int32_t h1Interval = 25;
int32_t h2Interval = 63;
int32_t hMaxInterval = 150;
int32_t hSmallLineLen = 20;
int32_t hLongLineLen = 50;
int32_t hMaxDegreeDiff = 5;
int32_t hMaxShift = 36;
int32_t hRastDelta = 1;
int32_t hRLINE_Pass2Lost1 = 75;
int32_t hRLINE_Pass2Lost2 = 95;
//Handle    hUseCLine;


Bool32 gbNOFILLGAP3 = FALSE;
Bool32 gbNOHBORDER = FALSE;
Bool32 gbNOVBORDER = FALSE;

CIMAGEIMAGECALLBACK cbk;

Imxs* swp_imxs;
Imxs imxs;

uint16_t min_h_len = 40, min_v_len = 40;
uint16_t rc16;
uint32_t rc32;

//Almi 16.05.01
int MinHorLenForTrue = 129;//113;//было 100
int MinVerLenForTrue = 94;//58; //было  50
//////////////////////////////////////////////////////////////////////////////////////////////

void SetReturnCode_rline(uint32_t);
void SetReturnCode_rline(uint16_t);
void CleanLineData(void* pdata, int size);

Bool16 SampleImageOpen(CIMAGE_ImageInfo* lpImageInfo) {
	return swp_imxs->f_op((Imxs_ImageInfo*) lpImageInfo);
}
uint16_t SampleImageRead(pchar lpImage, uint16_t wMaxSize) {
	return swp_imxs->f_re((uchar*) lpImage, wMaxSize);
}
Bool16 SampleImageClose(void) {
	return swp_imxs->f_cl();
}

Bool16 DibOpen(Imxs_ImageInfo* lpImageInfo) {
	return cbk.CIMAGE_ImageOpen((CIMAGE_ImageInfo*) lpImageInfo);
}
int16_t DibRead(uchar* lpImage, uint16_t wMaxSize) {
	return cbk.CIMAGE_ImageRead((pchar) lpImage, wMaxSize);
}
Bool16 DibClose(void) {
	return cbk.CIMAGE_ImageClose();
}

Bool32 RLINE_SubInit(void) {








	//LDPUMA_Registry(&RLINE_NoFillgap,"Не выполнять 'размазывание' линий", RLINE_Root); // регистрация вершины отладки
	//LDPUMA_Registry(&RLINE_NoHorBorder,"Не выделять горизонтальные поля", RLINE_Root); // регистрация вершины отладки
	//LDPUMA_Registry(&RLINE_NoVerBorder,"Не выделять вертикальные поля", RLINE_Root); // регистрация вершины отладки




	/*	//вершина перенесена в RStuff
	 LDPUMA_Registry(&RLINE_ShowWithoutLines,"Показать изображение после снятия линий", RLINE_Root); // регистрация вершины отладки
	 LDPUMA_RegistryHelp(RLINE_ShowWithoutLines,
	 "Показать изображение после снятия линий", FALSE); // регистрация вершины отладки
	 */
	//    LDPUMA_Registry (&hUseCLine,"Работа с контейнером линий",NULL);
	/*
	 LDPUMA_Registry(&Parts,"Этапирование второго и третьего прохода",RLINE_Root);
	 LDPUMA_RegistryHelp(Parts,"Этапирование второго и третьего прохода по линиям",FALSE);
	 */
	//	LDPUMA_Registry(&Part2,"Второй проход",Parts);

	//	LDPUMA_Registry(&Part3,"Третий проход",Parts);

	//Almi 16.05.01








	//	LDPUMA_Registry(&hDebugShortLinesDrawRect, "Рисовать прямоугольники коротких линий", hRLINE_CorrectControl);
	//  LDPUMA_RegistryHelp(hDebugShortLinesDrawRect, "Рисовать прямоугольники растров линий или содержащих их компонент", FALSE);

#ifdef _DEBUG
	/*    ofstream outfile("lines.res", ios::out|ios::binary);
	 if (outfile) outfile.close();
	 */
	int err_no;
	if (remove("lines.res") == -1) err_no = errno;
	if (remove("lines.txt") == -1) err_no = errno;
	remove("lines2.res");
	remove("lines3.res");
#endif

	return TRUE;
}

//////////////////////////////////////////////////////////////////////////////////

Bool32 RLINE_SearchLines(CPAGE_page lpInPage, CLINE_container* phCLINE) {

	CLINE_container* PHCLINE = phCLINE;
	CLINE_DeleteContainer(*PHCLINE);
	LinesTotalInfo lti; // Структура хранения линий
	PAGEINFO PInfo; // Описание страницы
	char* pImage; // Указатель на изображение
	LnsSetupStr ls;

	int32_t result_h_count, result_v_count;

	// Получаем PAGEINFO текущей страницы
	if (!CPAGE_GetPageData(lpInPage, PT_PAGEINFO, (void*) &PInfo, sizeof(PInfo))) {
		rc32 = CPAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	// Копируем в pImage из PInfo указатель на изображение, связанное со страницей
	pImage = (char*) &PInfo.szImageName;

	min_h_len = (uint16_t) (PInfo.DPIX * 40 / 300);
	min_v_len = (uint16_t) (PInfo.DPIY * 40 / 300);

	if (!CIMAGE_GetCallbackImage((puchar) pImage, &cbk)) {
		rc32 = CIMAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	imxs.f_op = DibOpen; // Мы не можем из за разных названий одного
	imxs.f_re = DibRead; // и того же типа в CIMAGE и LNS32 присвоить
	imxs.f_cl = DibClose; // imxs->... cbk->... нужно преобразование типов.


	// Подготавливаем страницу
	LnsPageStart(&imxs);

	// Установка параметров работы LNS32.dll
	ls.nOptions = 0;
	LnsSetup(&ls);

	gbNOFILLGAP3 = FALSE;
	ls.nOptions |= gbNOFILLGAP3 ? 0 : LSS_NOFILLGAP3_FILTER;

	gbNOHBORDER = FALSE;
	ls.nOptions |= gbNOHBORDER ? 0 : LSS_NOHBORDER_FILTER;

	gbNOVBORDER = FALSE;
	ls.nOptions |= gbNOVBORDER ? 0 : LSS_NOVBORDER_FILTER;

	LnsSetup(&ls);

	// Работаем...
	if (!LnsExtractLines(min_h_len, min_v_len, &result_h_count, &result_v_count)) {
		//rc16 = LnsGetError ();
		SetReturnCode_rline(rc16);
		CLINE_DeleteContainer(*PHCLINE);
		*PHCLINE = CLINE_CreateContainer(TRUE);
		return FALSE;
	}

	std::vector<LineInfo> ltiHor(result_h_count);
	lti.Hor.Lns = ltiHor.empty() ? NULL : ltiHor.data();
	lti.Hor.Cnt = result_h_count;

	std::vector<LineInfo> ltiVer(result_v_count);
	lti.Ver.Lns = ltiVer.empty() ? NULL : ltiVer.data();
	lti.Ver.Cnt = result_v_count;

	if (!LnsUpload(&lti, min_h_len, min_v_len)) {
		SetReturnCode_rline(rc16);
		return FALSE;
	}


	///////////////////////////////////////////////////////////////////////////////////////////////////
	int i;

	CLINE_container hCLINE = CLINE_CreateContainer(TRUE);
	if (!hCLINE)
		return FALSE;
	CLINE_line hline;
	DLine data;
	int size_line = sizeof(DLine);
	LineInfo* linfo;
	for (i = 0; i < lti.Hor.Cnt; i++) {
		hline = CLINE_AddNewLine(hCLINE);
		if (!hline) {
			CLINE_DeleteContainer(hCLINE);
			return FALSE;
		}
		linfo = &(lti.Hor.Lns[i]);
		CleanLineData(&data, size_line);
		data.ProcessingType = HorizantalLine;
		data.Line.Beg_X = linfo->A.x;
		data.Line.Beg_Y = linfo->A.y;
		data.Line.End_X = linfo->B.x;
		data.Line.End_Y = linfo->B.y;
		data.Line.Wid10 = linfo->Thickness * 10;
		data.Dens = (linfo->Quality * 100) / 255;
		data.Flags = linfo->Flags;
		data.n_event = linfo->SegCnt;
		data.Dir = LD_Horiz;

		if (!CLINE_SetLineData(hline, (CPDLine)(&data))) {
			CLINE_DeleteContainer(hCLINE);
			return FALSE;
		}

	}
	for (i = 0; i < lti.Ver.Cnt; i++) {
		hline = CLINE_AddNewLine(hCLINE);
		if (!hline) {
			CLINE_DeleteContainer(hCLINE);
			return FALSE;
		}
		linfo = &(lti.Ver.Lns[i]);
		CleanLineData(&data, size_line);

		data.Line.Beg_X = linfo->A.x;
		data.Line.Beg_Y = linfo->A.y;
		data.Line.End_X = linfo->B.x;
		data.Line.End_Y = linfo->B.y;
		data.Line.Wid10 = linfo->Thickness * 10;
		data.Dens = (linfo->Quality * 100) / 255;
		data.n_event = linfo->SegCnt;
		data.Flags = linfo->Flags;
		data.Dir = LD_Verti;
		data.ProcessingType = VerticalLine;

		if (!CLINE_SetLineData(hline, (CPDLine)(&data))) {
			CLINE_DeleteContainer(hCLINE);
			return FALSE;
		}
	}
	*PHCLINE = hCLINE;



	// Завершаем работу со страницей
	LnsPageFinish();


	return TRUE;
}

Bool32 RLINE_DeleteLines(CPAGE_page lpInPage, const char* lpOutDIB) {
	LinesTotalInfo lti2;
	PAGEINFO PInfo; // Описание страницы
	char* pImage; // Указатель на изображение
	LnsSetupStr ls;
	int i;

	int32_t result_h_count, result_v_count;
	Bool DelAllLines;
	DelAllLines = FALSE;
	CLINE_container hCLINE = CLINE_GetMainContainer();

	// Получаем PAGEINFO текущей страницы
	if (!CPAGE_GetPageData(lpInPage, PT_PAGEINFO, (void*) &PInfo, sizeof(PInfo))) {
		rc32 = CPAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	// Копируем в pImage из PInfo указатель на изображение,
	// связанное со страницей
	pImage = (char*) &PInfo.szImageName;

	min_h_len = (uint16_t) (PInfo.DPIX * 40 / 300);
	min_v_len = (uint16_t) (PInfo.DPIY * 40 / 300);

	if (!CIMAGE_GetCallbackImage((puchar) pImage, &cbk)) {
		rc32 = CIMAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	imxs.f_op = DibOpen; // Мы не можем из за разных названий одного
	imxs.f_re = DibRead; // и того же типа в CIMAGE и LNS32 присвоить
	imxs.f_cl = DibClose; // imxs->... cbk->... нужно преобразование типов.

	// Подготавливаем страницу
	LnsPageStart(&imxs);

	// Установка параметров работы LNS32.dll
	ls.nOptions = 0;
	LnsSetup(&ls);

	gbNOFILLGAP3 = FALSE;
	ls.nOptions |= gbNOFILLGAP3 ? 0 : LSS_NOFILLGAP3_FILTER;

	gbNOHBORDER = FALSE;
	ls.nOptions |= gbNOHBORDER ? 0 : LSS_NOHBORDER_FILTER;

	gbNOVBORDER = FALSE;
	ls.nOptions |= gbNOVBORDER ? 0 : LSS_NOVBORDER_FILTER;

	LnsSetup(&ls);

	//работаем...
	if (!LnsExtractLines(min_h_len, min_v_len, &result_h_count, &result_v_count)) {
		SetReturnCode_rline(rc16);
		return FALSE;
	}

	std::vector<LineInfo> lti2Hor(result_h_count);
	lti2.Hor.Lns = lti2Hor.empty() ? NULL : lti2Hor.data();
	lti2.Hor.Cnt = result_h_count;

	std::vector<LineInfo> lti2Ver(result_v_count);
	lti2.Ver.Lns = lti2Ver.empty() ? NULL : lti2Ver.data();
	lti2.Ver.Cnt = result_v_count;

	if (!LnsUpload(&lti2, min_h_len, min_v_len)) {
		SetReturnCode_rline(rc16);
		return FALSE;
	}

	CLINE_line hline;
	if (DelAllLines) {
		for (i = lti2.Hor.Cnt - 1; i >= 0; i--)
			lti2.Hor.Lns[i].Flags = LI_SWEEP;
		for (i = lti2.Ver.Cnt - 1; i >= 0; i--)
			lti2.Ver.Lns[i].Flags = LI_SWEEP;
	} else {
		for (hline = CLINE_GetFirstLine(hCLINE); hline; hline
				= CLINE_GetNextLine(hline)) {
			CPDLine cpdata = CLINE_GetLineData(hline);
			if (!cpdata) {
				rc32 = CLINE_GetReturnCode();
				SetReturnCode_rline(rc32);
				return FALSE;
			}
			if (cpdata->Dir == LD_Horiz) {
				for (i = 0; i < lti2.Hor.Cnt; i++) {
					if ((lti2.Hor.Lns[i].A.x == cpdata->Line.Beg_X)
							&& (lti2.Hor.Lns[i].B.x == cpdata->Line.End_X)
							&& (lti2.Hor.Lns[i].A.y == cpdata->Line.Beg_Y)
							&& (lti2.Hor.Lns[i].B.y == cpdata->Line.End_Y)) {
						if (cpdata->Flags & LI_NOTWHOLE) {
							lti2.Hor.Lns[i].Anew = cpdata->lns_data.Anew;
							lti2.Hor.Lns[i].Bnew = cpdata->lns_data.Bnew;
						}
						lti2.Hor.Lns[i].Flags = cpdata->Flags;
						if (cpdata->Flags & LI_IsTrue)
							lti2.Hor.Lns[i].Flags |= LI_SWEEP;
						i = lti2.Hor.Cnt;
					}
				}
			} else {
				for (i = 0; i < lti2.Ver.Cnt; i++) {
					if ((lti2.Ver.Lns[i].A.x == cpdata->Line.Beg_X)
							&& (lti2.Ver.Lns[i].B.x == cpdata->Line.End_X)
							&& (lti2.Ver.Lns[i].A.y == cpdata->Line.Beg_Y)
							&& (lti2.Ver.Lns[i].B.y == cpdata->Line.End_Y)) {
						if (cpdata->Flags & LI_NOTWHOLE) {
							lti2.Ver.Lns[i].Anew = cpdata->lns_data.Anew;
							lti2.Ver.Lns[i].Bnew = cpdata->lns_data.Bnew;
						}
						lti2.Ver.Lns[i].Flags = cpdata->Flags;
						if (cpdata->Flags & LI_IsTrue)
							lti2.Ver.Lns[i].Flags |= LI_SWEEP;
						i = lti2.Ver.Cnt;
					}
				}
			}
		}
	}
	/////////////////////////////////////////////////////////////////////////////////////////////
	swp_imxs = LnsGetSweepedImage(&lti2);

	CIMAGEIMAGECALLBACK cbk1;
	cbk1.CIMAGE_ImageOpen = SampleImageOpen;
	cbk1.CIMAGE_ImageRead = SampleImageRead;
	cbk1.CIMAGE_ImageClose = SampleImageClose;

	if (!CIMAGE_GetCallbackImage((puchar) pImage, &cbk)) {
		rc32 = CIMAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	if (!CIMAGE_WriteCallbackImage((puchar) lpOutDIB, cbk1)) {
		rc32 = CIMAGE_GetReturnCode();
		SetReturnCode_rline(rc32);
		return FALSE;
	}

	LnsPageFinish();



	return TRUE;
}

void CleanLineData(void* pdata, int size) {
	uchar* mas = (uchar*) pdata;
	for (int i = size - 1; i >= 0; i--) {
		mas[i] = 0;
	}
}
