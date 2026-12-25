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

#include <assert.h>
#include <stdlib.h>

# include "dpuma.h"
# include "lcline.h"
# include "time.h"

#include "compat_defs.h"

//Главная отладка
#define SNAP_ROOT_MAIN_DEBUG                "Главная отладка"

//////////////////////////////////////////////////////////////////GLOBAL VARIABLES
Handle Root = NULL;
Handle MainDebug = NULL;
Handle MemStat = NULL;

CLINE_handle hcode;
int CLINE_Debug;
int CLINE_Debug_2;
int size_inv = 0;
int size_event = 0;
int size_cupoint = 0;
int size_comp = 0;
int size_line = 0;


int len_inv_mas = 10000;
int len_event_mas = 1000;
int len_cupoint_mas = 1000;
int len_comp_mas = 100;
int len_line_mas = 100;
int len_hline_mas = 10;


LIST<CHLine>* pLCont;
CHLine* pMainCont;

/////////////////////////////////////////

Bool InitData(void);
void DeleteData(void);

/////////////////////////////////////////
Bool APIENTRY DllMain(HINSTANCE, uint32_t ul_reason_for_call, void*) {
	switch (ul_reason_for_call) {
	case DLL_PROCESS_ATTACH:
		break;
	case DLL_THREAD_ATTACH:
		break;
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////
//
CLINE_FUNC Bool CLINE_Init(int, Handle) {
	LDPUMA_Init(0, NULL);

	pLCont = NULL;
	pMainCont = NULL;

	size_inv = sizeof(DInterval);
	size_event = sizeof(DEvent);
	size_cupoint = sizeof(DCutPoint);
	size_comp = sizeof(DComponent);
	size_line = sizeof(DLine);


	if (!InitData()) {
		return FALSE;
	}

	int time = clock();
	time = abs(time);
	hcode = (CLINE_handle)(intptr_t) time;
	CLINE_Debug = 0;
	CLINE_Debug_2 = 0;

	//    LDPUMA_Registry(&MainDebug,SNAP_ROOT_MAIN_DEBUG,NULL);

	LDPUMA_Registry(&Root, "Контейнер линий", NULL);
	LDPUMA_RegistryHelp(
			Root,
			"<Ответственный тов. Степаненков> \
                        \n Вершина отладки контейнера линий.",
			FALSE);
	LDPUMA_RegVariable(Root, "CLINE_DEBUG", &CLINE_Debug, "int");
	LDPUMA_RegVariable(Root, "CLINE_DEBUG_WEAK", &CLINE_Debug_2, "int");

	LDPUMA_Registry(&MemStat, "Отпись статистики по памяти", Root);
	LDPUMA_RegistryHelp(MemStat,
			"Разрешить отпись статистики по памяти в файл clstat.res", FALSE);

	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////
//
CLINE_FUNC Bool CLINE_Done() {
	DeleteData();
	LDPUMA_Done();
	return TRUE;
}
//////////////////////////////////////////////////////////////////////////////////
//
CLINE_FUNC int CLINE_GetReturnCode() {
	return 0;
}
//////////////////////////////////////////////////////////////////////////////////
//
CLINE_FUNC char * CLINE_GetReturnString(int /*error*/) {
	return NULL;
}
//////////////////////////////////////////////////////////////////////////////////
//
CLINE_FUNC Bool CLINE_SetImportData(int, void *) {
	return FALSE;
}

CLINE_FUNC int CLINE_SetReturnCode(int) {
	return 0;
}

