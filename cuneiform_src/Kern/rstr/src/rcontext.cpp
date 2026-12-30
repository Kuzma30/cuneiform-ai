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


#include "context.h"
#include "linutil.h"
#include "func.h"
#include "tuner.h"
#include "status.h"
#include "linear.h"

int16_t final_crit_russian(cell * c);
int16_t russian_context_process(cell * c);

static int16_t help_spelling_checker(cell * c);

int16_t russian_context_process(cell * c)
{
int16_t return_code, nv;

  return_code = NO_ACTION;
if (wctx.n_ltr == 1 )             /** single letter case: **/
  {
  nv = get_nvers(c, (uchar)'\x8e');
  if( nv>0 && memchr("0",c->vers[0].let,1) &&
      ((c->prev->flg&c_f_let)||
       (c->next->flg&c_f_let)||
       (c->next->nvers>0&&memchr(".,",c->next->vers[0].let,2)) ) )
     {
     vers_to_first_place ( c,get_nvers(c,(uchar)'\x8e') ); // make it first
     sort_vers(c);
     return_code = CONTINUE_ACTION;
     }

  nv = get_nvers(c, (uchar)'3');
  if( nv>0 && memchr("\xa7\x87",c->vers[0].let,2) )
     {
     vers_to_first_place ( c,get_nvers(c,(uchar)'3') ); // make it first
     sort_vers(c);
     return_code = CONTINUE_ACTION;
     }

   nv = get_nvers(c, (uchar)'\xa8');
   if(((c->font|c->font_new) & c_fp_it) || (c->cg_flag & c_cg_comp))
    if(  nv > 0 && get_nvers(c,(uchar)'\xef')!=0 ) // Oleg : 12-07-1994 : 'џ'in first
    {
    if(c->vers[nv].prob > 120 )
     {
     promote( 0,c,(uchar)'\xa8',30 );
     sort_vers(c);
     return_code = CONTINUE_ACTION;
     }
    }
    else if( memchr("\xad\xaf",c->vers[0].let,2) )
         {  //return return_code;
          promote(0,c,(uchar)'\xa8',0);   //  add vers
    vers_to_first_place ( c,get_nvers(c,(uchar)'\xa8') ); // make it first
          sort_vers(c);
          return_code = CONTINUE_ACTION;
	 }
  }

  else
  {   // more then 1 letter in word
  cell * wc;
  int16_t i;
  int16_t num_dig;
  uchar let;
#ifdef INTERSEPTOR
  for( wc=c,num_dig=i=0; i < wctx.n_ltr;wc=wc->nextl,i++ ) // scan to word end
   if( memchr("1234567890+-/\x8e\xa1\x87\x92\x82.,",wc->vers[0].let,20) )
    num_dig++;
  if( num_dig==wctx.n_ltr )
    { // russian word
    for( wc=c,num_dig=i=0; i < wctx.n_ltr;wc=wc->nextl,i++ ) // scan to word end
      if( memchr("\x8e\x87\xa1\x82",wc->vers[0].let,4) )
             {  // add russian versions
             switch( wc->vers[0].let )
                {
                case '\x82': let=(uchar)'8'; break;
                case '\x8e': let=(uchar)'0'; break;
                case '\x87': let=(uchar)'3'; break;
                case '\xa1': let=(uchar)'6'; break;
                }
             nv = get_nvers(wc, let);
             if( nv==-1 )
                {
                promote(0,wc,let,0);   //  add vers
                vers_to_first_place ( wc,get_nvers(wc,let) ); // make it first
                sort_vers(wc);
                }
             else
                {
                vers_to_first_place ( wc,nv ); // make it first
                sort_vers(c);
                }
             }
    }
#endif
   for( wc=c,num_dig=i=0; i < wctx.n_ltr;wc=wc->nextl,i++ ) // scan to word end
   if( memchr("036\x8e\x87\xa1",wc->vers[0].let,6) )
    num_dig++;
  if( num_dig!=wctx.n_ltr )
    { // russian word
    for( wc=c,num_dig=i=0; i < wctx.n_ltr;wc=wc->nextl,i++ ) // scan to word end
      if( memchr("036",wc->vers[0].let,3) )
             {  // add russian versions
             switch( wc->vers[0].let )
                {
                case '0': let=(uchar)'\x8e'; break;
                case '3': let=(uchar)'\x87'; break;
                case '6': let=(uchar)'\xa1'; break;
                }
             nv = get_nvers(wc, let);
             if( nv==-1 )
                {
                promote(0,wc,let,0);   //  add vers
                promote(0,wc,let,-48); // spell checker may correct this word
                sort_vers(wc);
                }
             }
    }
  if( wctx.n_ltr > 3 )
   for( wc=c,i=0; i < wctx.n_ltr;wc=wc->nextl,i++ ) // scan to word end
   {
    if( wc->nvers==1 && wc->vers[0].let==(uchar)'\xe1' &&
        wc->vers[0].prob < 254 && !(wc->cg_flag & c_cg_cut) &&
        wc->recsource & c_rs_ev
      )
      {
      promote(0,wc,(uchar)'\xa5',0);   //  add vers
      promote(0,wc,(uchar)'\xa5',-48); // spell checker may correct this word
      sort_vers(wc);
			return_code = NO_ACTION;	// Oleg : 12-07-1994 : go complex word
      }
         if(wc->vers[0].let==(uchar)'\xea')
         {
		  // Малый твердый знак в Болгарском основная буква.  08.09.2000 E.P.
          if( !status_st.langBul &&
			  i == wctx.n_ltr-1 && wc->vers[0].prob > 150 ) // last letter in word
            {  wc->vers[0].let=(uchar)'\xec';
        /*  else  wc->vers[0].prob=MAX(0,wc->vers[0].prob-20); // decrease prob
          sort_vers(wc);*/
					return_code = NO_ACTION; // Oleg : 12-07-1994 : go complex word
            }
         }
   }
  }

 return return_code;
}

int16_t final_crit_russian(cell * c)
{
int16_t cnt=0;

cnt += help_spelling_checker(c);
return cnt > 0;
}

thread_local static uchar predessor[]="\xae\xee\xa5\xe1\xe3\xed";

int16_t help_spelling_checker(cell * c)
{
if( !(c->flg&(c_f_let|c_f_bad)) )
  return 0;
if(c->vers[0].let != (uchar)'\xa3')
  return 0;

if( memchr(predessor,c->prevl->vers[0].let,sizeof(predessor)) &&
    (c->cg_flag & c_cg_cutl) )
   {
    if(c->vers[0].prob > 120 )
     { version * v0;
     for (v0=c->vers; v0->let != 0; v0++)
      if( v0->let ==(uchar)'\xe2' ) return 0;     // already exist - OK
       promote(0,c,(uchar)'\xe2',0);   //  add vers
       promote(0,c,(uchar)'\xe2',-48); // promotion
       c->vers[c->nvers].let=c->vers[c->nvers].prob=0;
       return 1;
     }
   }
 return 0;
}
//
// TRY CONVERT CASE FOR ANY CELL





