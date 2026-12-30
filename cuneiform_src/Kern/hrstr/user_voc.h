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

thread_local static uchar *english_voc[]={
  (uchar*)("at")  ,          (uchar*)("on")  ,
  (uchar*)("pro") ,          (uchar*)("more"),
  (uchar*)("an")  ,          (uchar*)("mr")  ,
  (uchar*)("many"),          (uchar*)("him") ,
  (uchar*)("ran") ,          (uchar*)("any") ,
  (uchar*)("or")  ,          (uchar*)("open"),
  (uchar*)("one") ,          (uchar*)("once"),
  (uchar*)("be")  ,          (uchar*)("can") ,
  (uchar*)("of")  ,          (uchar*)("we")  ,
  (uchar*)("the") ,          (uchar*)("him") ,
  (uchar*)("are") ,          (uchar*)("it")  ,
  (uchar*)("dos") ,          (uchar*)("ocr") ,
  (uchar*)("ibm") ,          (uchar*)("group"),
  (uchar*)("by")  ,          (uchar*)("is")  ,
  (uchar*)("in")  ,          (uchar*)("if")  ,
  (uchar*)("very"),          (uchar*)("cdrom"),
  (uchar*)("fax"),           (uchar*)("cd"),
  (uchar*)("rom"),           (uchar*)("new"),
  (uchar*)("old"),           (uchar*)("svga"),
  (uchar*)("vga"),           (uchar*)("computer"),
  (uchar*)("multimedia"),    (uchar*)("hp"),
  (uchar*)("ascii"),         (uchar*)("soft"),
  (uchar*)("copy"),          (uchar*)("sorry"),
  (uchar*)("as"),            (uchar*)("system"),
  (uchar*)("isn"),           (uchar*)("samsung"),
  (uchar*)("infoseek"),      (uchar*)("rtf"),
  (uchar*)("dbf"),           (uchar*)("odbc"),
  (uchar*)("api"),           (uchar*)("sdk"),
  (uchar*)("csv"),           (uchar*)("xls"),
  (uchar*)("html"),          (uchar*)("pci"),
  (uchar*)("pentium"),       (uchar*)("ide"),
  (uchar*)("vesa"),          (uchar*)("cisco"),
  (uchar*)("scsi"),          (uchar*)("eisa"),
  (uchar*)("cashe"),
  (uchar*)("\0") // end of word list
};
thread_local static uchar *russian_voc[]={
  (uchar*)("\xaa\xa0\xaa"),            (uchar*)("\xa5\xa3\xae"),
  (uchar*)("\xa7\xa0"),             (uchar*)("\xe2\xa0\xaa"),
  (uchar*)("\xad\xa0"),             (uchar*)("\xad\xa5"),
  (uchar*)("\xa5\xa5"),             (uchar*)("\xad\xae"),
  (uchar*)("\xae\xad"),             (uchar*)("\xae\xad\xa0"),
  (uchar*)("\xa2\xae\xe2"),            (uchar*)("\xa8"),
  (uchar*)("\xe1\xae"),             (uchar*)("\xa2\xe1\xa5"),
  (uchar*)("\xa2"),              (uchar*)("\xa2\xe1\xa5\xa9"),
  (uchar*)("\xa2\xae"),             (uchar*)("\xaf\xae\xab\xa5"),
  (uchar*)("\xaf\xae"),             (uchar*)("\xad\xe3"),
  (uchar*)("\xe7\xa0\xe1"),            (uchar*)("\xae"),
  (uchar*)("\xe7\xa5\xa3\xae"),           (uchar*)("\xa0"),
  (uchar*)("\xe1\xa5\xa1\xa5"),           (uchar*)("\xa6\xa5"),
  (uchar*)("\xaf\xe0\xae\xe1\xe2\xae"),         (uchar*)("\xaa\xae\xa3\xae"),
  (uchar*)("\xaf\xe0\xae"),            (uchar*)("\xe7\xe2\xae"),
  (uchar*)("\xe2\xe0\xae\xa5"),           (uchar*)("\xe1\xe8\xa0"),
  (uchar*)("\xae\xe2"),             (uchar*)("\xac\xa3\xe6"),
  (uchar*)("\xa3\xa1\xa0\xa9\xe2"),          (uchar*)("\xae\xad\xa8"),
  (uchar*)("\xaa\xe2\xae"),
  (uchar*)("\0") // end of word list
};
thread_local static uchar *english_voc_all[]={
(uchar*)("for"),
(uchar*)("ole"),
(uchar*)("win"),
(uchar*)("\0")
};
thread_local static uchar *russian_voc_all[]={
(uchar*)("\xe8\xeb\xe8"),
(uchar*)("\xeb\xe5\xf2"),
(uchar*)("\xf1\xe8\xeb"),
(uchar*)("\xed\xe8\xec"),
(uchar*)("\xe8\xe7\xee"),
(uchar*)("\xf1\xf2\xf0"),
(uchar*)("\xed\xe5\xb8"),
(uchar*)("\xe5\xb8"),
(uchar*)("\xed\xb8\xec"),
(uchar*)("\xf8\xb8\xeb"),
(uchar*)("\xe1\xee\xe3"),
(uchar*)("\0")
};

thread_local static uchar *russian_voc_short[]={
(uchar*)("\xf2\xfb\xf1"),
(uchar*)("\xf1\xee\xf7"),
(uchar*)("\xf1\xf2\xf0"),
(uchar*)("\xf0\xf3\xf1"),
(uchar*)("\0")
};
