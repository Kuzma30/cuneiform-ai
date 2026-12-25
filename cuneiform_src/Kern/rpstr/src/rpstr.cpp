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

#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#include "cstr.h"
#include "ccom.h"
#include "rpstr.h"
#include "resource.h"
#include "cor_incl.h"
#include "cap_drop.h"
#include "ligas.h"	// 12.06.2002 E.P.

//#include "myrpstr.h"

#define  MAX_KEG    40
#define  KEG_RANGE  34
uint16_t              wHeightRC      = 0;
uint16_t              wLowRC         = RPSTR_ERR_NO;
Bool32      snap_enable = TRUE;
Bool32      gbFax100 = FALSE;
const char *       sp_err="no spell errors";
// from COR_SPEL.C
Bool32 correct_line_spell(CSTR_line line, CSTR_rast* re, CSTR_rast* rb, int32_t line_num,
						  Bool32 disable_new_dict, Bool32 disable_check_word, int32_t* rf);

extern Bool32   rpstr_correct_spell(CSTR_line ln,
    CSTR_rast *addbeg, CSTR_rast *addend, int32_t *linefrag,
    int32_t num_ln,Bool32 disable_new_dict, Bool32 disable_check_word);
extern Bool32 rpstr_txt_spell(char * s,uchar lang);

extern int Snap_Console(const char *text);;
uchar    language=3;

static uchar   s_lang4page = -1;

static uchar set_lang4page(const uchar lang)
{
   s_lang4page = lang;
   return s_lang4page;
}







/////////////////////
// common functions
/////////////////////
//void kegl_snap_init();

RPSTR_FUNC(Bool32)  RPSTR_Init( uint16_t wHeightCode , Handle hStorage)
{
wHeightRC = wHeightCode;
wLowRC    = RPSTR_ERR_NO;
snap_enable = TRUE;
//kegl_snap_init();


return TRUE;
}


RPSTR_FUNC(void)    RPSTR_Done(void)
{
wLowRC    = RPSTR_ERR_NO;
wHeightRC = 0;
snap_enable = TRUE;
return;
}


RPSTR_FUNC(uint32_t)   RPSTR_GetReturnCode(void)
{
if( wLowRC == RPSTR_ERR_NO )
    return 0;
return (wHeightRC<<16)|(wLowRC-RPSTR_ERR_MIN);
}

RPSTR_FUNC(char*)   RPSTR_GetReturnString(uint32_t dwError)
{
  uint16_t rc = (uint16_t)(dwError & 0xFFFF + RPSTR_ERR_MIN);
	static char szBuffer[512];

	if( dwError >> 16 != wHeightRC)
    wLowRC = RPSTR_ERR_NOTIMPLEMENT;

  if( rc > 0 && rc <= RPSTR_ERR_MAX-RPSTR_ERR_MIN  )
    strcpy((char *)szBuffer,RPSTR_error_name [rc]);
	else
		return NULL;

	return szBuffer;
}

RPSTR_FUNC(Bool32) RPSTR_NewPage(void)
{
wLowRC    = RPSTR_ERR_NO;
snap_enable = TRUE;
return TRUE;
}

//Bool32 CorrectKegl(int32_t version);

//RPSTR_FUNC(Bool32) RPSTR_CorrectKegl(int32_t version)
//{
//  return CorrectKegl(version);
//}



RPSTR_FUNC(Bool32) RPSTR_CorrectIncline(int32_t version)
{
int32_t   n=CSTR_GetMaxFragment(version),i;
for(i=0;i<=n;i++)
    {
    if( !incl_test_fragment(version,i) )
        {
        incl_ordering(version,i,incl_calculate(version,i));
        }
    }
return TRUE;
}

Bool32 correct_line_spell(CSTR_line line, CSTR_rast* re, CSTR_rast* rb, int32_t line_num,
						  Bool32 disable_new_dict, Bool32 disable_check_word, int32_t* rf)
{
	char            snapstr[256];
//	CSTR_attr       lattr;

	snap_enable=TRUE;

//    CSTR_GetLineAttr(line,&lattr);
//    if( !(lattr.Flags & CSTR_STR_CapDrop) )

    if( !rpstr_correct_spell(line,rb, re, rf,line_num,disable_new_dict, disable_check_word) )
        {
        sprintf(snapstr, "speller error : %s ",sp_err);
        Snap_Console(snapstr);
        return FALSE;
        }

	return TRUE;
}

RPSTR_FUNC(Bool32) RPSTR_CorrectLineSpell(CSTR_line line, int32_t line_num, CSTR_rast* re, CSTR_rast* rb, int32_t* rf)
{
//	CSTR_rast re=(CSTR_rast)0;
//	CSTR_rast rb=(CSTR_rast)0;
//	int32_t rf = -1;
	Bool32 disable_new_dict=FALSE, disable_check_word=FALSE;

	snap_enable=TRUE;

	// 12.06.2002 E.P.
	if (is_turkish_language(language))
		disable_new_dict = TRUE;

//	if (!correct_line_spell(line, &re, &rb, line_num, disable_new_dict, disable_check_word, &rf))
	if (!correct_line_spell(line, re, rb, line_num, disable_new_dict, disable_check_word, rf))
		return FALSE;
/*
	if( re )
    {
		CSTR_rast_attr  attr;
		CSTR_GetAttr(re,&attr);
		attr.flg_spell |= CSTR_fa_spell_nocarrying;
		CSTR_SetAttr(re,&attr);
    }
*/

	return TRUE;
}

RPSTR_FUNC(Bool32) RPSTR_CorrectSpell(int32_t version)
{
int32_t           n,  i, rf=-1;
CSTR_line       line;
//char            snapstr[256];
CSTR_rast       rb=(CSTR_rast)0, re=(CSTR_rast)0;
Bool32          disable_new_dict=FALSE, disable_check_word=FALSE;
//CSTR_attr       lattr;

snap_enable=TRUE;
n=CSTR_GetMaxNumber ();

// 12.06.2002 E.P.
if (is_turkish_language(language))
	disable_new_dict = TRUE;

for(i=1;i<=n;i++)
    {
    line = CSTR_GetLineHandle (i, version);
    if( !line )
        continue;

	if (!correct_line_spell(line, &re, &rb, i, disable_new_dict, disable_check_word, &rf))
		return FALSE;

/*  вынесено в функцию correct_line_spell

	CSTR_GetLineAttr(line,&lattr);
//    if( !(lattr.Flags & CSTR_STR_CapDrop) )
    if( !LDPUMA_SkipEx(hSnapSpell,TRUE,TRUE,1) && snap_enable )
        {
        sprintf(snapstr,"before spelling line %d",i);
        Snap_Console(snapstr);
        LDPUMA_RasterText("before spelling");
        LDPUMA_CSTR_Monitor(hSnapSpell,line,0,myMonitorProc);

        if( exit_enable )
            {
            LDPUMA_DestroyRasterWnd();
            return FALSE;
            }
        }


    if( !rpstr_correct_spell(line,&rb,&re,&rf,i,disable_new_dict, disable_check_word) )
        {
        sprintf("speller error : %s ",sp_err);
        Snap_Console(snapstr);
        LDPUMA_DestroyRasterWnd();
        return FALSE;
        }
    if( !skip_line && !LDPUMA_SkipEx(hSnapSpell,TRUE,TRUE,1) && snap_enable )
        {
        sprintf(snapstr,"after spelling line %d",i);
        Snap_Console(snapstr);
        LDPUMA_RasterText("after spelling");
        LDPUMA_CSTR_Monitor(hSnapSpell,line,0,myMonitorProc);
        }
    if( exit_enable )
        {
        LDPUMA_DestroyRasterWnd();
        return FALSE;
        }
*/
    }

if( re )
    {
    CSTR_rast_attr  attr;
    CSTR_GetAttr(re,&attr);
    attr.flg_spell |= CSTR_fa_spell_nocarrying;
    CSTR_SetAttr(re,&attr);
    }
return TRUE;
}

RPSTR_FUNC(Bool32) RPSTR_CollectCapDrops(int32_t version)
{
int32_t   n=CSTR_GetMaxFragment(version),i;
CSTR_line   ln_cd, ln_main;
for(i=0;i<=n;i++)
    {
    if( capdrop_test_fragment(version,i,&ln_cd,&ln_main) )
        {
        capdrop_collection(version,i,ln_cd,ln_main);
        }
    }
return TRUE;
}


RPSTR_FUNC(Bool32) RPSTR_SetImportData(uint32_t dwType, void * pData)
{

  wLowRC = RPSTR_ERR_NO;
#define CASE_DATA(a,b,c)	case a: c = *(b *)pData; break
#define CASE_PDATA(a,b,c)	case a: c = (b)pData; break
	switch(dwType)
	{
	CASE_DATA(RPSTR_Bool32_Fax100,Bool32,gbFax100);

	// 12.06.2002 E.P.
    case    RPSTR_FNIMP_LANGUAGE:
        language=*(uchar*)pData;
        set_lang4page(language);
        break;

#undef CASE_DATA
#undef CASE_PDATA

	default:
    wLowRC = RPSTR_ERR_NOTIMPLEMENT;
		return FALSE;
	}
return TRUE;
}


