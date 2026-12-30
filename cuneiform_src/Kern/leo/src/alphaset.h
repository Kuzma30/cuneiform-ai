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

inline constexpr auto ALPH_ALL = 0x00;
inline constexpr auto ALPH_RUS = 0x01;
inline constexpr auto ALPH_DIG = 0x02;
inline constexpr auto ALPH_ROM = 0x04;
inline constexpr auto ALPH_R_E = 0x08;
inline constexpr auto ALPH_ENG = 0x10;
inline constexpr auto ALPH_RALL = 0x20;
//
// 1 - Capital Russian letters
// 2 - Digital
// 4 - Roma digit
//
thread_local inline uchar typ_of_alpha[256] = {
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 0f
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 1f
     0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1,
//     ! " # $ % & ' ( ) * + , - . /           last = 2f
     2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,
//   0 1 2 3 4 5 6 7 8 9 : ; < = > ? @         last = 40
     8,8,8,8,8,8,8,8,4,8,8,8,8,8,8,8,8,8,8,8,8,4,8,4,8,8,0,0,0,0,0,0,
//   A B C D E F G H I J K L M N O P Q R S T U V W X Y Z [ \ ] ^ _ `                                 last: 60
     8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,0,0,0,0,0,
//   a b c d e f g h i j k l m n o p q r s t u v w x y z
     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
//   А Б В Г Д Е Ж З И Й К Л М Н О П
     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
//   Р С Т У Ф Х Ц Ч Ш Щ Ъ Ы Ь Э Ю Я
     32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,
//   а  б  в  г  д  е  ж  з  и  й  к  л  м  н  о  п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//
     32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,
//   а  б  в  г  д  е  ж  з  и  й  к  л  м  н  о  п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
//
   };


thread_local inline uchar up_of_alpha[256] = {
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 0f
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 1f
     0,0,0,'#',0,'%',0,0,0,0,0,0,0,0,0,'/',
//     ! "  #  $  %  & ' ( ) * + , - . /           last = 2f
     (uchar)'0',(uchar)'1',(uchar)'2',(uchar)'3',(uchar)'4',(uchar)'5',(uchar)'6',(uchar)'7',(uchar)'8',(uchar)'9',0,0, 0,0, 0, 0, 0,
//    0   1   2   3   4   5   6   7   8   9 : ; <  =  >  ?  @         last = 40
     'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z', 0,0, 0,0,0,0,
//   A B C D E F G H I J K L M N O P Q R S T U V W X Y Z [  \  ] ^ _ `                                 last: 60
     'a','b','C','d','e','f','g','h','i','j','k','l','m','n','O','P','q','r','S','t','u','V','W','X','Y','Z',0,(uchar)'|',0,0,0,
//   a b c d e f g h i j k l m n o p q r s t u v w x y z {  |  } ~
     (uchar)'\x80',(uchar)'\x81',(uchar)'\x82',(uchar)'\x83',(uchar)'\x84',(uchar)'\x85',(uchar)'\x86',(uchar)'\x87',(uchar)'\x88',(uchar)'\x89',(uchar)'\x8a',(uchar)'\x8b',(uchar)'\x8c',(uchar)'\x8d',(uchar)'\x8e',(uchar)'\x8f',
//    А   Б   В   Г   Д   Е   Ж   З   И   Й   К   Л   М   Н   О   П
     (uchar)'\x90',(uchar)'\x91',(uchar)'\x92',(uchar)'\x93',(uchar)'\x94',(uchar)'\x95',(uchar)'\x96',(uchar)'\x97',(uchar)'\x98',(uchar)'\x99',(uchar)'\x9a',(uchar)'\x9b',(uchar)'\x9c',(uchar)'\x9d',(uchar)'\x9e',(uchar)'\x9f',
//    Р   С   Т   У   Ф   Х   Ц   Ч   Ш   Щ   Ъ   Ы   Ь   Э   Ю   Я
     (uchar)'\xa0',(uchar)'\xa1',(uchar)'\x82',(uchar)'\x83',(uchar)'\x84',(uchar)'\xa5',(uchar)'\x86',(uchar)'\x87',(uchar)'\x88',(uchar)'\x89',(uchar)'\x8a',(uchar)'\x8b',(uchar)'\x8c',(uchar)'\x8d',(uchar)'\x8e',(uchar)'\x8f',
//    а   б   в   г   д   е   ж   з   и   й   к   л   м   н   о   п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//
     (uchar)'\x90',(uchar)'\x91',(uchar)'\x92',(uchar)'\x93',(uchar)'\x94',(uchar)'\x95',(uchar)'\x96',(uchar)'\x97',(uchar)'\x98',(uchar)'\x99',(uchar)'\x9a',(uchar)'\x9b',(uchar)'\x9c',(uchar)'\x9d',(uchar)'\x9e',(uchar)'\x9f',
//    а   б   в   г   д   е   ж   з   и   й   к   л   м   н   о   п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
//
   };

thread_local inline uchar leo_accepted[256]={
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 0f
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//                                                         last 1f
     0,0, 0, 0, 0,0,0,0, 0, 0,0, 0,0,0,0, 0,
//     !  " #  $  % & ' (   ) *  + , - . /           last = 2f
     1,1,1,1,1,1,1,1,1,1,0,0, 0,0, 0, 0, 0,
//   0 1 2 3 4 5 6 7 8 9 : ; <  =  >  ?  @         last = 40
     1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1, 1, 1,1,1,1,1, 1,1, 1,1,1, 0,0, 0,0,0,0,
//   A B C D E F G H I J  K L M N O P  Q  R S T U V  W  X Y Z [  \  ] ^ _ `                                 last: 60
     1,1,1,1,1, 1, 1,1,1,1,1,1,1,1,1, 1,1,1,1, 1,1,1,1,1,1, 1,0,0,0,0,0,
//   a b c d e f  g  h i j k l m n o p  q r s t  u v w x y z
     1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,
//   А Б В Г Д  Е Ж З И Й К Л М Н О П
     1,1,1,1,1,1, 1,1,1, 1,1,1,1,1,1, 1,
//   Р С Т У Ф Х Ц  Ч Ш Щ  Ъ Ы Ь Э Ю Я
     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
//   б в г д  е ж з и й  к л м н о п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
//
     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
//
     1,1,1,1,1,1, 1,1,1, 1,1,1,1,1,1,1,
//   а б в г д е ж  з и й  к л м н о п
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
//
};
