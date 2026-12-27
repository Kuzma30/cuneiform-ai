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
#include "resource.h"
#include "cpage.h"
#include "backup.h"
#include "namedata.h"

#define SAVE_COMPRESSED  // Сохранять данные в блоках в упакованном виде

extern PtrList<PageWithHistory,CPAGE_page> Page;
extern CPAGE_page              hCurPage;
extern PtrList<TypeNameTable,CPAGE_type>	NameData;

#define PAGE_H(page) Page.GetItem(page)
#define PAGE_N(page) PAGE_H(Page.GetHandle(page))

#define _BLOCK_H(page,block) page.Block.GetItem(block)
#define _BLOCK_N(page,block) _BLOCK_H(page,page.Block.GetHandle(block))

#define BLOCK_H_H(page,block) _BLOCK_H(PAGE_H(page),block)
#define BLOCK_H_N(page,block) _BLOCK_N(PAGE_H(page),block)
#define BLOCK_N_N(page,block) _BLOCK_N(PAGE_N(page),block)

//###########################################
CPAGE_FUNC(CPAGE_page) CPAGE_CreatePage(CPAGE_type type,void * lpdata, uint32_t size)
{
	PROLOG;
	PageWithHistory tail;
  SetReturnCode_cpage(IDS_ERR_NO);

  auto hPage = Page.AddTail(tail);


  if(hPage)
  {
	if(!Page.GetItem(hPage).SetData(type,lpdata,size))
	{
		Page.Del(hPage);
		hPage = NULL;
		if(hCurPage == hPage)
			hCurPage = NULL;
	}
	else
		hCurPage = hPage;
  }
  EPILOG;
  return hPage;
}
//###########################################

//###########################################
CPAGE_FUNC(CPAGE_block)	CPAGE_CreateBlock(CPAGE_page page, CPAGE_type Type, uint32_t UserNum , uint32_t Flags,void * lpData, uint32_t Size)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);

#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(Type));
#endif

	CPAGE_block rc = PAGE_H(page).CreateBlock(Type ,UserNum ,Flags ,lpData , Size);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(Bool32) CPAGE_SetPageData(CPAGE_page page, CPAGE_type type, void * lpdata, uint32_t size)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(type));
#endif
	Bool32 rc = PAGE_H(page).SetData( type, lpdata, size);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t) CPAGE_GetPageData(CPAGE_page page, CPAGE_type type, void * lpdata, uint32_t size)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);

#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(type));
#endif

	DefConvertInit();
	uint32_t rc = PAGE_H(page).GetData( type, lpdata, size);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(CPAGE_type)  CPAGE_GetBlockType(CPAGE_page page,CPAGE_block block)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	CPAGE_type rc = BLOCK_H_H(page,block).GetType();
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetBlockUserNum(CPAGE_page page,CPAGE_block block)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	uint32_t rc = BLOCK_H_H(page,block).GetUserNum();
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(void)    CPAGE_SetBlockUserNum(CPAGE_page page,CPAGE_block block,uint32_t user)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	BLOCK_H_H(page,block).SetUserNum(user);
	EPILOG;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetBlockFlags(CPAGE_page page,CPAGE_block block)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	uint32_t rc = BLOCK_H_H(page,block).GetFlags();
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(void)    CPAGE_SetBlockFlags(CPAGE_page page,CPAGE_block block,uint32_t flags)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	BLOCK_H_H(page,block).SetFlags(flags);
	EPILOG;
}
//###########################################
CPAGE_FUNC(Bool32)  CPAGE_SetBlockData(CPAGE_page page, CPAGE_block block, CPAGE_type Type, void * lpData, uint32_t Size)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(Type));
#endif
	Bool32 rc = BLOCK_H_H(page,block).SetData(Type,lpData, Size);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetBlockData(CPAGE_page page, CPAGE_block block, CPAGE_type Type, void * lpData, uint32_t Size)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(Type));
#endif
	DefConvertInit();
	uint32_t rc = BLOCK_H_H(page,block).GetData(Type, lpData, Size);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t) CPAGE_GetCountBlock(CPAGE_page page)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	uint32_t rc = PAGE_H(page).Block.GetCount();
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(void)  CPAGE_DeleteBlock(CPAGE_page page,CPAGE_block block)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	PAGE_H(page).Block.Del(block);
	EPILOG;
}
//###########################################
#define VERSION_FILE            0xF002
#define VERSION_FILE_COMPRESSED 0xF003

//###########################################
CPAGE_FUNC(CPAGE_page)  CPAGE_GetHandlePage(uint32_t page)
{
	PROLOG;
	CPAGE_page rc = Page.GetHandle(page);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(CPAGE_block)  CPAGE_GetBlockFirst(CPAGE_page page, CPAGE_type type)
{
	PROLOG;
	int count = PAGE_H(page).Block.GetCount();
	int i;
/*
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(type));
#endif
*/
	DefConvertInit();
	for(i = 0;i<count;i++)
	{
		if(!type ||
			BLOCK_H_N(page,i).GetType()==type ||
		    BLOCK_H_N(page,i).Convert(type,NULL,0))
			break;
	}
	CPAGE_block rc = i < count ? PAGE_H(page).Block.GetHandle(i):NULL;
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(CPAGE_block)  CPAGE_GetBlockNext(CPAGE_page page,CPAGE_block block, CPAGE_type type)
{
	PROLOG;
	int count = PAGE_H(page).Block.GetCount();
	int pos   = PAGE_H(page).Block.GetPos(block) + 1;
	int i;
/*
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(type));
#endif
*/
	DefConvertInit();
	for(i = pos; i<count && i>=0 ;i++)
	{
		if(!type ||
		    BLOCK_H_N(page,i).GetType()==type ||
		    BLOCK_H_N(page,i).Convert(type,NULL,0))
			break;
	}
	CPAGE_block rc = i < count ? PAGE_H(page).Block.GetHandle(i):NULL;
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(Bool32)  CPAGE_DeleteAll()
{
	CPAGE_CONVERTOR ConvertorPages = {0,DefConvertPage}; // Piter
	PROLOG;
	Bool32 rc = TRUE;
	Page.Clear();
	NameData.Clear();
	SetConvertorPages(ConvertorPages); // Piter
	hCurPage = NULL;
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetCurrentPage( )
{
	PROLOG;
	uint32_t rc = CPAGE_GetNumberPage(hCurPage);
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetNumberPage( CPAGE_page hPage )
{
	PROLOG;
	uint32_t rc = (uint32_t)-1;
	if(hPage)
		rc = (uint32_t)Page.GetPos(hPage);
	EPILOG;
	return rc;
}
//###########################################
// Если блоки конвертируемы один в другой, тогда имеет смысл оставить только один,
// наиболее полный тип. Именно это и делает эта функция.
//
CPAGE_FUNC(Bool32)  CPAGE_UpdateBlocks( CPAGE_page hPage, CPAGE_type type )
{
	PROLOG;
	Bool32  rc = TRUE;
	uint32_t	size = 0;
	std::vector<char> data;	// buffer of the converted block data
	CPAGE_type  temporaray = 0;

	SetReturnCode_cpage(IDS_ERR_NO);
#ifdef _DEBUG
	_ASSERT(CPAGE_GetNameInternalType(type));
#endif

	SetReturnCode_cpage(IDS_ERR_NO);

	auto hBlock = CPAGE_GetBlockFirst(hPage,type);
	if(!hBlock)
	{
		rc = TRUE;
		goto lOut;
	}
	// Создадим временные блоки и удалим старые.
	// Тем самым предотвращаем зацикливание.
	temporaray = CPAGE_GetInternalType("temporary");
	while(hBlock)
	{
		auto hNextBlock = CPAGE_GetBlockNext(hPage,hBlock,type);// type - запрашиваемый тип блока
		auto dwType	  = CPAGE_GetBlockType(hPage,hBlock); // dwType - Реальный тип блока
		if(dwType != type) // Была произведена конвертация из типа dwType !
		{
			uint32_t UserNum = CPAGE_GetBlockUserNum(hPage,hBlock);
			uint32_t Flags   = CPAGE_GetBlockFlags(hPage,hBlock);
			if(data.empty())
			{ // Определим необходимый размер и отведем память.
				size = CPAGE_GetBlockData(hPage,hBlock,type,NULL,0);
				if(size)
					data.resize(size);
				else
				{
					SetReturnCode_cpage(IDS_ERR_DISCREP);
					rc = FALSE;
					break;
				}
			}
			if(CPAGE_GetBlockData(hPage,hBlock,type,data.data(),size)==size)
			{
				CPAGE_DeleteBlock(hPage,hBlock);
				if(!CPAGE_CreateBlock(hPage,temporaray, UserNum , Flags, data.data(), size))
				{
					SetReturnCode_cpage(IDS_ERR_NO_MEMORY);
					rc = FALSE;
					break;
				}
			}
		}
		hBlock = hNextBlock;
	}
	// Переименуем временные блоки
	if(!data.empty()) // Проверка на существование таких блоков
	{
		for(hBlock = CPAGE_GetBlockFirst(hPage,temporaray);
			hBlock;
			hBlock = CPAGE_GetBlockNext(hPage,hBlock,temporaray))
		{
			BLOCK_H_H(hPage,hBlock).SetType(type);
		}
	}
lOut:EPILOG;
return rc;
}
//###########################################
CPAGE_FUNC(uint32_t)  CPAGE_GetBlockInterNum(CPAGE_page page,CPAGE_block block)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	uint32_t rc = BLOCK_H_H(page,block).GetInterNum();
	EPILOG;
	return rc;
}
//###########################################
CPAGE_FUNC(void)    CPAGE_SetBlockInterNum(CPAGE_page page,CPAGE_block block,uint32_t inter)
{
	PROLOG;
	SetReturnCode_cpage(IDS_ERR_NO);
	BLOCK_H_H(page,block).SetInterNum(inter);
	EPILOG;
}
//###########################################
CPAGE_FUNC(CPAGE_type)  CPAGE_GetInternalType(const char * name)
{
	PROLOG;
	CPAGE_type rc = 0;
	TypeNameTable nd(name);
	SetReturnCode_cpage(IDS_ERR_NO);
	rc = NameData.FindFirst(nd);
	if(!rc)
		rc = NameData.AddTail(nd);
	EPILOG;
	return rc;
}
