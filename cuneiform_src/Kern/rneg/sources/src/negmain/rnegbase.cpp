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

#include "rneg.h"
#include "rnegbase.h"
#include "compat_defs.h"

double inf_neg_black=.65;
double sup_neg_black_del=.7;
double weak_neg_black_del=.1;

Handle NegResD;
Handle MainWindowD;
Handle PrintResConsole;
double inf_prob=.6;



/*----------------------------------------------------------------------------*/

RNEG_FUNC(Bool32) RNEG_Init(uint16_t wHeightCode,Handle parent)
{


 const char *pText;
 /*  Корневая вершина  */
 pText = "<Ответственный тов. Степаненков> \
 \n Корневая вершина отладки поиска и распознавания негативов.";

 /*Вершина задания угла наклона*/
 pText = "Задать угол наклона страницы";

 /*Вершина поиска*/
 pText = "Поиск кандидатов в негативы";

 /*Вершина pacпознования*/
 pText = "Распознавание отловленных негативов";


 /*Вершина поиска по размерам*/
 pText = "Поиск кандидатов в негативы по размерам";

 /*Вершина отсева по размерам*/
 pText = "Отсев кандидатов в негативы по размерам";

 /*Вершина нормализации найденных кандидатов*/
 pText = "Нормализация найденных кандидатов в негативы";

 /*Вершина резки найденных кандидатов*/
 pText = "Резка найденных кандидатов в негативы";

 /*Вершина резки многострочных*/
 pText = "Резка найденных многострочных кандидатов в негативы";

 /*Вершина отсева по цветовой гамме*/
 pText = "Отсев по цветовой гамме найденных кандидатов в негативы";

 /*Вершина прорисовки найденных кандидатов в негативы по размерам*/
 pText = "Прорисовка найденных кандидатов в негативы по размерам";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки отсеянных кандидатов в негативы по размерам*/
 pText = "Прорисовка отсеянных кандидатов в негативы по размерам";

/*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки нормализованных кандидатов в негативы*/
 pText = "Прорисовка нормализованных кандидатов в негативы";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки разрезанных кандидатов в негативы*/
 pText = "Прорисовка разрезанных кандидатов в негативы";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки разрезанных многострочных кандидатов в негативы*/
 pText = "Прорисовка разрезанных многострочных кандидатов в негативы";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки после отсева по цветовой гамме*/
 pText = "Прорисовка кандидатов в негативы после отсева по цветовой гамме";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки компонент в негативе*/
 pText = "Прорисовка компонент в негативе";

 /*Надо ли подчищать ?*/
 pText = "Специально для ГРЯЗНУЛЬ";

 /*Вершина прорисовки результата*/
 pText = "Визуальный просмотр результата";
 PrintResConsole=NegResD;

 /*Показ компонент в вертикаьном негативе в различных направлениях*/

 /*Вершина печати в файл результата*/
 pText = "Печать в файл recneg.res результатов";

/*Вершина печати в консоль результата*/
/*
 LDPUMA_Registry (&PrintResConsole,"Печать в консоль результатов", NegRoot);
 pText = "Печать в консоль результатов распознавания и вероятностных оценок";
 LDPUMA_RegistryHelp (PrintResConsole, pText, FALSE);
*/
 /*Использовать функцию RecogOneLetter*/
 pText = "Использовать функцию RecogOneLetter";

 /*Тест контейнера CHSTR*/
 pText = "Положить в CHSTR объект с параметрами, заданными в данной вершине";

 /*Тест контейнера CHSTR*/
 pText = "Складывать приемлимые результаты в CHSTR";

 /*Складывать результаты в CPage*/
 pText = "Складывать приемлимые результаты в CPage";

 pText = "Контроль времени!";


 return TRUE;
}

/*---------------------------------------------------------------------------*/
RNEG_FUNC(Bool32) RNEG_Done()
{
	return TRUE;
}
/*---------------------------------------------------------------------------*/
RNEG_FUNC(uint32_t) RNEG_GetReturnCode()
{
	return (uint32_t)(0);
}
/*---------------------------------------------------------------------------*/
RNEG_FUNC(char *) RNEG_GetReturnString(uint32_t dwError)
{
	return NULL;
}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
RNEG_FUNC(Bool32) RNEG_SetImportData(uint32_t dwType, void *pData)
{

	return FALSE;
}
/*----------------------------------------------------------------------------*/
