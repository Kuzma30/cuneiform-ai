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

/*----------------  Блок настройки мусоросборника  -----------------*/

/* Термины
  "хорошая" - не палочная, подтверждена по эвентам или кластерам, оценка >=RELY_LET,
  "подтвержденная" - то же, но может быть палочная
*/

#define  RELY_LET  220       //граница высокой оценки

static const uchar stick_like[]={"/\\<>(){}[]!1\xc3\xe3\xd2\xf2IiJjlrTtf"};   //"палочные" буквы

//Для заведомо хорошего фрагмента

inline constexpr auto G_GOOD0 = 6; //безусловно достаточное число хороших
inline constexpr auto G_GOOD1 = 2; //достаточное число хороших при дополнительных условиях
inline constexpr auto G_HIGH_NOM = 1; //доля символов с высокой оценкой среди распознанных не палочных
inline constexpr auto G_HIGH_DENOM = 2;
inline constexpr auto G_PUNCT = 10; //доля пунктуаций при числе больших компонент <=NBIG
inline constexpr auto G_BIG = 2;

//

inline constexpr auto SMALL_FRAG = 20; //размер маленького фрагмента относительно большого

//condition1

inline constexpr auto CON1_HIGH = 3; //минимальное количество с высокой оценкой
inline constexpr auto CON1_HIGH_L_NOM = 1; //доля с высокой оценкой среди всех больших
inline constexpr auto CON1_HIGH_L_DENOM = 3; //
inline constexpr auto CON1_HIGH_M_NOM = 1; // то же в случае, когда все распознаны
inline constexpr auto CON1_HIGH_M_DENOM = 2; //
inline constexpr auto CON1_PUNCT_NOM = 2; //доля пунктуаций
inline constexpr auto CON1_PUNCT_DENOM = 1; //

inline constexpr auto CON1_LET_NOM = 1; //доля распознанных
inline constexpr auto CON1_LET_DENOM = 2; //
inline constexpr auto CON1_PUNCT = 5; //доля пунктуаций при числе распознанных >=CON1_LET
inline constexpr auto CON1_LET = 3;

//condition3

inline constexpr auto CON3_GOOD = 1; //количество хороших или
inline constexpr auto CON3_HIGH = 4; //количество с высокой оценкой и
inline constexpr auto CON3_HIGH_NOM = 3; //их доля среди всех больших
inline constexpr auto CON3_HIGH_DEHOM = 4; //
inline constexpr auto CON3_PUNCT = 5; //доля пунктуаций , когда больших >CON3_BIG
inline constexpr auto CON3_PUNCT_MIN = 4; //количество пунктуаций
//#define  CON3_BIG           2

//condition4

inline constexpr auto CON4_GOOD = 2; //количество хороших

//номер страницы

inline constexpr auto PN_KEGL = 4; //допуск на кегль 1/PN_KEGL
