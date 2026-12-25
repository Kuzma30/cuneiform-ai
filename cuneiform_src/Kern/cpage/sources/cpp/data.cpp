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

#include <stdio.h>
#include <memory.h>
#include <string.h>

#include "cpage.h"
#include "data.h"
#include "mymem.h"
#include "backup.h"

//##############################
Bool32   DATA::SetData(CPAGE_type type, void * lpdata, uint32_t size)
{
	Type = type;
	if(lpdata)
		Buf.assign((const char *)lpdata, (const char *)lpdata + size);
	else
		Buf.assign(size, 0);	// was: Size set with no buffer behind it
	return TRUE;
}
//##############################
uint32_t   DATA::GetData(CPAGE_type type, void * lpdata,uint32_t size)
{
	if(type==Type)
	{
		if(lpdata==NULL)
			return Size();
		if(!Buf.empty())
			memcpy(lpdata,Buf.data(),Buf.size());
	}
	else
		return Convert(type,lpdata,size);

return Size();
}
//#################################
DATA & DATA::operator = (DATA & data)
{
	Type = data.Type;
	Buf = data.Buf;
return *this;
}
//#################################
Bool32 DATA::operator == (DATA & data)
{
	return Type == data.Type && Buf == data.Buf;
}
//#################################
Bool32 DATA::Save(Handle to)
{
	char * lpName = CPAGE_GetNameInternalType(Type);
	_ASSERT(lpName);
	uint32_t len = strlen(lpName) + 1;
	uint32_t size = Size();

	if(myWrite(to,&len,sizeof(len)) == sizeof(len) &&
	   myWrite(to,lpName,len) == len &&
	   myWrite(to,&size,sizeof(size)) == sizeof(size) &&
	   (size==0 ||	myWrite(to,Buf.data(),size)==size))
		return TRUE;
	return FALSE;
}
//#################################
Bool32 DATA::Restore(Handle from)
{
	uint32_t len = 0;
	char Name[260];
	if(myRead(from,&len,sizeof(len)) == sizeof(len) &&
	   len <= sizeof(Name) &&
	   myRead(from,Name,len) == len)
	{
		Name[sizeof(Name) - 1] = 0;
		Type = CPAGE_GetInternalType(Name);
		uint32_t size = 0;
		if(myRead(from,&size,sizeof(size)) == sizeof(size))
		{
			// (an empty record used to keep the previous contents)
			Buf.assign(size, 0);
			return size == 0 || myRead(from,Buf.data(),size) == size;
		}
	}
	return FALSE;
}
//#################################
Bool32 DATA::SaveCompress(Handle to)
{
	if (Buf.empty())
		return 	Save(to);

	CleanData(Type,Buf.data(),Size());
	std::vector<char> compressed;
	if (!Compress(Buf,compressed))
		return FALSE;
	Buf.swap(compressed);
	Bool32 rv=Save(to);
	Buf.swap(compressed);
	return rv;
}

//#################################
Bool32 DATA::RestoreCompress(Handle from)
{
	if (!Restore(from))
		return FALSE;

	if (Buf.empty())
		return TRUE;

	std::vector<char> decompressed;
	if (!Decompress(Buf,decompressed))
		return FALSE;
	Buf.swap(decompressed);

	return ComplianceVersions(Type,Buf);
}
