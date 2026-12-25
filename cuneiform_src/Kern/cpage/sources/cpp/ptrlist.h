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

#ifndef __PTRLIST_H__
#define __PTRLIST_H__

#include <stdio.h>
#include <memory.h>

#include "mymem.h"

#ifndef IS_VALID
	#define IS_VALID(a)
#endif

// Doubly linked list whose element handles (H, an opaque pointer type) are
// node pointers that stay valid until the element is deleted. The list
// owns its nodes.
template<class TYPE, class H> class PtrList
{
	struct Node
	{
		TYPE Data;
		Node * Next = nullptr;
		Node * Prev = nullptr;

		void * operator new ( size_t stAllocateBlock ) { return myAlloc(stAllocateBlock); }
		void   operator delete( void * mem ) { myFree(mem); }
	};

	Node * Head = nullptr;
	Node * Tail = nullptr;

	static Node * node(H h) { IS_VALID(h); return reinterpret_cast<Node *>(h); }
	static H handle(Node * n) { return reinterpret_cast<H>(n); }

public:
	PtrList() = default;
	PtrList(const PtrList &) = delete;
	PtrList & operator=(const PtrList &) = delete;
	~PtrList() { Clear(); }

	void Clear()
	{
		while(Head)
			Del(handle(Head));
	}

	H AddTail(TYPE & tpData)
	{
		Node * n = new Node;
		n->Data = tpData;
		n->Prev = Tail;
		(Tail ? Tail->Next : Head) = n;
		Tail = n;
		return handle(n);
	}

	H AddHead(TYPE & tpData)
	{
		Node * n = new Node;
		n->Data = tpData;
		n->Next = Head;
		(Head ? Head->Prev : Tail) = n;
		Head = n;
		return handle(n);
	}

	bool   Del(H ptr)
	{
		if(!ptr)
			return false;
		Node * n = node(ptr);
		(n->Prev ? n->Prev->Next : Head) = n->Next;
		(n->Next ? n->Next->Prev : Tail) = n->Prev;
		delete n;
		return true;
	}

	// The list must not be empty.
	TYPE & GetHead(H & hPos) { hPos = handle(Head); return Head->Data; }
	TYPE & GetTail(H & hPos) { hPos = handle(Tail); return Tail->Data; }

	// The item at pos; pos moves to the next (previous) one if there is one.
	TYPE & GetNext(H & pos)
	{
		Node * n = node(pos);
		if(n->Next)
			pos = handle(n->Next);
		return n->Data;
	}
	TYPE & GetPrev(H & pos)
	{
		Node * n = node(pos);
		if(n->Prev)
			pos = handle(n->Prev);
		return n->Data;
	}

	int	GetCount()
	{
		int i = 0;
		for(Node * n = Head; n; n = n->Next)
			i++;
		return i;
	}

	TYPE & GetItem(H hPos) { return node(hPos)->Data; }

	// Index of the item, -1 if it is not in the list.
	int    GetPos(H hPos)
	{
		int i = 0;
		for(Node * n = Head; n; n = n->Next, i++)
			if(handle(n) == hPos)
				return i;
		return -1;
	}

	// Handle of the item with that index, NULL if there is none.
	H GetHandle(int Number)
	{
		Node * n = Head;
		for(int i = 0; n && i != Number; i++)
			n = n->Next;
		return handle(n);
	}

	H FindFirst(TYPE & type)
	{
		for(Node * n = Head; n; n = n->Next)
			if(type == n->Data)
				return handle(n);
		return NULL;
	}

	H FindNext(TYPE & type,H hPos)
	{
		for(Node * n = node(hPos)->Next; n; n = n->Next)
			if(type == n->Data)
				return handle(n);
		return NULL;
	}
};

#endif
