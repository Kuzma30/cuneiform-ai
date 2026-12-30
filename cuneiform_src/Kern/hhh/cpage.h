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

#ifndef __CPAGE_H
#define __CPAGE_H

#include "globus.h"
#include "cttypes.h"

#ifdef __CPAGE__
  #define CPAGE_FUNC  FUN_EXPO
#else
  #define CPAGE_FUNC  FUN_IMPO
#endif


#pragma pack (push,8)

inline constexpr auto CPAGE_MAXNAME = 260;

#ifndef _Not_Cpagetyps  // Almi 30.08.00
#include "cpagetyps.h"
#endif

CPAGE_FUNC(Bool32) CPAGE_Init(uint16_t wHeightCode,Handle hStorage);
CPAGE_FUNC(Bool32) CPAGE_Done();
CPAGE_FUNC(uint32_t) CPAGE_GetReturnCode();
CPAGE_FUNC(char *) CPAGE_GetReturnString(uint32_t dwError);
/////////////////////////////////////////////////////////////

typedef uint32_t (*CPAGE_ExtConvert)(uint32_t dwContext,
								   CPAGE_type TypeIn ,void * lpDataIn,uint32_t SizeIn,
								   CPAGE_type TypeOut,void * LpDataOut, uint32_t SizeOut);
typedef struct {
	uint32_t				dwContext;		// Контекст конвертора
	CPAGE_ExtConvert	fnConvertor;	// Функция конвертировани
}	CPAGE_CONVERTOR;



#define DEC_FUN(a,b,c) typedef a (*FN##b)c; CPAGE_FUNC(a) b c

DEC_FUN(CPAGE_page,  CPAGE_CreatePage,(CPAGE_type Type, void * lpData, uint32_t Size));
DEC_FUN(void,    CPAGE_DeletePage,(CPAGE_page hPage));
DEC_FUN(uint32_t,  CPAGE_GetCountPage,());
DEC_FUN(CPAGE_page,  CPAGE_GetHandlePage,(uint32_t number));
DEC_FUN(uint32_t,  CPAGE_GetCurrentPage,( ));
DEC_FUN(Bool32,  CPAGE_SetCurrentPage,(uint32_t page));
DEC_FUN(uint32_t,  CPAGE_GetNumberPage,( CPAGE_page hPage ));

DEC_FUN(Bool32,  CPAGE_SavePage,(CPAGE_page page,char * lpName));
DEC_FUN(CPAGE_page,  CPAGE_RestorePage,(Bool32 remove,char * lpName));


DEC_FUN(CPAGE_type,  CPAGE_GetPageType,(CPAGE_page hPage));
DEC_FUN(Bool32,  CPAGE_SetPageData,(CPAGE_page page, CPAGE_type Type, void * lpData, uint32_t Size));
DEC_FUN(uint32_t,  CPAGE_GetPageData,(CPAGE_page page, CPAGE_type Type, void * lpData, uint32_t Size));

DEC_FUN(void,    CPAGE_ClearBackUp,(CPAGE_page page));   //Paul 19-01-2001
DEC_FUN(CPAGE_backup,  CPAGE_BackUp,(CPAGE_page page));
DEC_FUN(Bool32,  CPAGE_Undo,(CPAGE_page page,CPAGE_backup backup));
DEC_FUN(Bool32,  CPAGE_Redo,(CPAGE_page page,CPAGE_backup backup));

DEC_FUN(CPAGE_block,   CPAGE_CreateBlock,(CPAGE_page page, CPAGE_type Type, uint32_t UserNum , uint32_t Flags,void * lpData, uint32_t Size));
DEC_FUN(void  ,  CPAGE_DeleteBlock,(CPAGE_page page,CPAGE_block block));

DEC_FUN(uint32_t,  CPAGE_GetCountBlock,(CPAGE_page page));
DEC_FUN(CPAGE_block,  CPAGE_GetHandleBlock,(CPAGE_page page, uint32_t number));

DEC_FUN(CPAGE_type,  CPAGE_GetBlockType,(CPAGE_page page,CPAGE_block block));
DEC_FUN(uint32_t,  CPAGE_GetBlockUserNum,(CPAGE_page page,CPAGE_block block));
DEC_FUN(void  ,  CPAGE_SetBlockUserNum,(CPAGE_page page,CPAGE_block block,uint32_t user));

DEC_FUN(uint32_t,  CPAGE_GetBlockFlags,(CPAGE_page page,CPAGE_block block));
DEC_FUN(void  ,  CPAGE_SetBlockFlags,(CPAGE_page page,CPAGE_block block,uint32_t flags));
//Paul 09-08-99
inline constexpr auto CPAGE_BLOCK_USER = 0x1; //выделен пользователем
inline constexpr auto CPAGE_BLOCK_UNCERTAIN = 0x2; //грязь или нет ?
//
DEC_FUN(Bool32,  CPAGE_SetBlockData,(CPAGE_page page,CPAGE_block block, CPAGE_type Type, void * lpData, uint32_t Size));
DEC_FUN(uint32_t,  CPAGE_GetBlockData,(CPAGE_page page,CPAGE_block block, CPAGE_type Type, void * lpData, uint32_t Size));

DEC_FUN(CPAGE_CONVERTOR,  CPAGE_SetConvertorPages,(CPAGE_CONVERTOR func));
DEC_FUN(CPAGE_CONVERTOR,  CPAGE_SetConvertorBlocks,(CPAGE_page page,CPAGE_CONVERTOR func));

DEC_FUN(CPAGE_type,  CPAGE_GetUserPageType,());
DEC_FUN(CPAGE_type,  CPAGE_GetUserBlockType,());
DEC_FUN(uint32_t, CPAGE_GetBuckUpCount,(CPAGE_page page));
DEC_FUN(CPAGE_backup, CPAGE_GetBuckUpHandle,(CPAGE_page page,uint32_t number));
DEC_FUN(uint32_t, CPAGE_GetBuckUpCurPos,(CPAGE_page page));

DEC_FUN(CPAGE_page,  CPAGE_GetPageFirst,(CPAGE_type type));
DEC_FUN(CPAGE_page,  CPAGE_GetPageNext,(CPAGE_page page, CPAGE_type type));
DEC_FUN(CPAGE_block,  CPAGE_GetBlockFirst,(CPAGE_page page, CPAGE_type type));
DEC_FUN(CPAGE_block,  CPAGE_GetBlockNext,(CPAGE_page page,CPAGE_block block, CPAGE_type type));
DEC_FUN(Bool32,  CPAGE_DeleteAll,());

DEC_FUN(Bool32,  CPAGE_UpdateBlocks,( CPAGE_page hPage, CPAGE_type type ));

DEC_FUN(CPAGE_block,  CPAGE_PictureGetFirst,		(CPAGE_page hPage));
DEC_FUN(CPAGE_block,  CPAGE_PictureGetNext,		(CPAGE_page hPage,CPAGE_block hPicture));
DEC_FUN(Bool32,  CPAGE_PictureGetPlace,		(CPAGE_page hPage,CPAGE_block hPicture,int32_t Skew2048, Point32 * lpLr,Point32 * lpWh));
DEC_FUN(Bool32,  CPAGE_PictureGetMask,			(CPAGE_page hPage,CPAGE_block hPicture,int32_t Skew2048,char * lpData,uint32_t * lpSize));

DEC_FUN(uint32_t,  CPAGE_GetBlockInterNum,	(CPAGE_page page,CPAGE_block block));
DEC_FUN(void,    CPAGE_SetBlockInterNum,	(CPAGE_page page,CPAGE_block block,uint32_t inter));
DEC_FUN(Bool32,  CPAGE_GetBlockDataPtr,		(CPAGE_page page, CPAGE_block block, CPAGE_type Type, void ** lpData));

DEC_FUN(CPAGE_type,  CPAGE_GetInternalType,		(const char * name));
DEC_FUN(char *,  CPAGE_GetNameInternalType,	(CPAGE_type type));

#undef DEC_FUN


#pragma pack (pop)


#endif
