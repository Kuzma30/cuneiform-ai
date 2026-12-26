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

#ifndef __LINDEFS_H
#define __LINDEFS_H

#include "wind32.h"

#define FILE_PCX         900
#define ONLY_STRETCH     910
#define ONLY_LINE        911
#define ONLY_BOX_LINE    912
#define NO_RASTER        920
#define YES_RASTER       921
#define YES_OUT_LIN      930
#define NO_OUT_LIN       931
#define YES_OUT_BIN      940
#define NO_OUT_BIN       941
#define ID_USER          999

typedef struct lines_par{
  int vmaxwid;
	int vminlen;
	int vlsarea;
	int vlconnill;
	int vlconnils;
  int vlconniss;
	int vstartlenf;
	int vstartlens;
	int gmaxwid;
  int gminlen;
	int glsarea;
	int glconnill;
	int glconnils;
  int glconniss;
	int gstartlenf;
	int gstartlens;
	int lcont;
  int minboxw;
	int bsarf;
	int psarf;
	int psarb;
  int gangl;
	int langl;
	int linnm;
}	PAR_LINE;

#define STRETCH struct h_STRETCH //Один отрезок
#define LINE struct h_LINE //Описание одной линии
#define BOX struct h_BOX
#define KNOTL struct h_KNOTL //Узлы, возникающие при пересечении линий
#define LINES struct h_LINES //Вся структура линий, боксов и узлов.
STRETCH
{
	POINT Beg,End;       //начало и конец отрезка после поворота
  POINT BegOld,EndOld; //начало и конец отрезка до поворота
  float k;             //наклон линии y=kx+b
  float b;             //смещение
  short thickness; //средняя толщина отрезка
};
LINE
{
	int NumStretch;
  STRETCH *Stretch; //[NumStretch] - число отрезков одной линии
};
BOX
{
	short Top;   //Индекс верхней линии бокса
  short Left;  //Индекс левой линии бокса
  short Bottom;//Индекс нижней линии бокса
  short Right; //Индекс правой линии бокса
  short Diag13, Diag24;
};
KNOTL
{
  short InVertLine;   //номер вертикальной линии
  short InVertStretch;//и номер отрезка в порядке обхода ее отрезков
  short InHorLine;    //номер горизонтальной линии
  short InHorStretch; //и номер отрезка в порядке обхода ее отрезков
  POINT PointIntersection;//точка пересечения линий
  short TypeIntersection;//тип пересечения линий
};
LINES
{
	short NumAll;  //общее число линий
  short NumVert; //число вертикальных линий
  short NumHor;  //число горизонтальных линий
  short NumOther;//число остальных линий
  LINE *Line;        //[NumAll] - массив линий
  short NumBox;  //число прямоугольников
  BOX *Box;          //[NumBox] - массив прямоугольников
  short NumKnot;//число узлов
  KNOTL *Knotl;      //[NumKnotl] - массив узлов
};

typedef struct h_BMPL
{
	int widthBit;
  int height;
  int widthByte;
  int NumBuf;
  uchar **bmp; //bmp[NumBuf][64000]
} BMPL;
//typedef int (*FUN_POMP)(void);
//typedef void (*FUN_MESS)(uint16_t wPar,DWORD lPar);

#include "undef32.h"

#endif
