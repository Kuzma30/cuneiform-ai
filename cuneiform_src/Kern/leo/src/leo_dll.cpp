/*
Copyright (c) 1993-2008, Cognitive Technologies
All rights reserved.

����������� ��������� ��������������� � ������������� ��� � ���� ��������� ����,
��� � � �������� �����, � ����������� ��� ���, ��� ���������� ��������� �������:

      * ��� ��������� ��������������� ��������� ���� ������ ���������� ���������
        ���� ����������� �� ��������� �����, ���� ������ ������� � �����������
        ����� �� ��������.
      * ��� ��������� ��������������� ��������� ���� � ������������ �/��� �
        ������ ����������, ������������ ��� ���������������, ������ �����������
        ��������� ���� ���������� �� ��������� �����, ���� ������ ������� �
        ����������� ����� �� ��������.
      * �� �������� Cognitive Technologies, �� ����� �� ����������� �� �����
        ���� ������������ � �������� �������� ��������� �/��� �����������
        ���������, ���������� �� ���� ��, ��� ���������������� �����������
        ����������.

��� ��������� ������������� ����������� ��������� ���� �/��� ������� ������ "���
��� ����" ��� ������-���� ���� ��������, ���������� ���� ��� ���������������,
������� �������� ������������ �������� � ����������� ��� ���������� ����, �� ��
������������� ���. �� �������� ��������� ���� � �� ���� ������ ����, �������
����� �������� �/��� �������� �������������� ���������, �� � ���� ������ ��
��Ѩ� ���������������, ������� ����� �����, ���������, ����������� ���
������������� ������, ��������� � �������������� ��� ���������� ����������
������������� ������������� ��������� (������� ������ ������, ��� ������,
������� ���������, ��� ������ �/��� ������ �������, ���������� ��-�� ��������
������� ��� �/��� ������ ��������� �������� ��������� � ������� �����������,
�� �� ������������� ����� ��������), �� �� ������������� ���, ���� ���� �����
�������� ��� ������ ���� ���� �������� � ����������� ����� ������� � ������.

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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
/*#include <io.h>*/

#include "leo_tune.h"
#include "cpu.h"
#define PC_TYPE 0
constexpr auto MAX_FIELDS = 1000;
#include "leo.h"
#include "alphaset.h"
#include "leo_func.h"

#include "r35.h"
#include "evn.h"
#include "dif.h"
#include "ctb.h"
#include "fon.h"
#include "msk.h"

#include "std.h"

#include "minmax.h"
#include "cfcompat.h"
#include "learnt.h"

thread_local uchar field_number=0;
thread_local Bool32 leo_enable_fon_recog=FALSE;
thread_local int  LEO_error_code=ER_LEO_NO_ERROR;
thread_local static FILE *  fp_glob;
thread_local static Bool32 leo_enable_stored=FALSE;
// for registartion of alphabet set
thread_local static int32_t leo_alpha_count=1;
thread_local static char  *leo_alpha_reg[256];
thread_local uchar leo_current_alpha_ndx=0;
thread_local static int32_t fields_tab[MAX_FIELDS]={0};
static void* leo_alloc(uint32_t len){return malloc(len);}
static void  leo_free(void *ptr,uint32_t len){ free(ptr);}
static inline void* my_alloc(uint32_t a0) { return leo_alloc(a0); }
static inline void my_free(void *a0, uint32_t a1) { leo_free(a0, a1); }
thread_local static Bool32 leo_is_load = FALSE;
thread_local static uchar save_alpha_valid=0, save_isPrint=0;


thread_local static Bool32   leo_init_evn_hnd=FALSE,
                leo_init_net_hnd=FALSE,
                leo_init_r35_hnd=FALSE,
                leo_init_msk_hnd=FALSE,
                leo_init_glu_hnd=FALSE;

thread_local static Bool32   leo_init_evn_prn=FALSE,
                leo_init_r35_prn=FALSE,
                leo_init_msk_prn=FALSE,
                leo_init_msk_prn_mtr=FALSE;

thread_local static Bool32   leo_init_net_ndx=FALSE,
                leo_init_r35_ndx=FALSE;

thread_local int32_t  leo_typ_of_font = LEO_FONT_NONE, leo_MSK_ndx[3]={0};
thread_local static int nNdxWid , nNdxHei;
thread_local static Bool32  no_init_ndx=TRUE, no_init_hnd=TRUE,  no_init_prn=TRUE;
thread_local uchar nIsPrint=0;
thread_local static char alphabet_dig[256],alphabet_all[256];

// data from module leo.c
thread_local static int set_cpu=0;
thread_local extern uchar leo_alpha_type, prn_roma_regim;
thread_local extern unsigned char alphabet[256];



















void leoSetAlphabet(char     alphabet[], int leo_alpha_type)
{
R35SetAlphabet(alphabet);
DIFSetAlphabet(alphabet);
MSKSetAlphabet(alphabet);
EVNSetAlphabet(alphabet);
FONSetAlphabet(alphabet);
return;
}
/////////////////////////////////////////////////////////////////

LEO_FUNC(void) LEOSetPlatform(int32_t cpu)
{
R35SetPlatform(cpu);
MSKSetPlatform(cpu);
set_cpu=cpu?cpu:1;
return;
}

LEO_FUNC(int32_t) LEOGetCPU(void)
{
#ifdef PC_TYPE
	return GetCPUName();
#else
	return 0;
#endif
}


Bool32 leo_init_prn(void)
{
if( !no_init_prn )
    return TRUE;

if( !leo_init_evn_prn  )
  {
  if( EVNInitPRN() )
    leo_init_evn_prn=TRUE;
  else
    {
    LEO_error_code=ER_LEO_NOINIT_EVN;
    return FALSE;
    }
  }

if( !leo_init_r35_prn )
    {
    if( R35InitPRN() )
        leo_init_r35_prn=TRUE;
    else
        {
        LEO_error_code=ER_LEO_NOINIT_R35;
        return FALSE;
        }
    }

if( !leo_init_msk_prn )
    {
    leo_MSK_ndx[1]=MSKInit("rec4r&e.dat" );
    if( leo_MSK_ndx[1] )
        leo_init_msk_prn=TRUE;
    else
        {
        LEO_error_code=ER_LEO_NOINIT_IND;
        return FALSE;
        }
  }

if( !leo_init_msk_prn_mtr )
    {
    leo_MSK_ndx[2]=MSKInit("rec4mtr.dat" );
    if( leo_MSK_ndx[2] )
        leo_init_msk_prn_mtr=TRUE;
    else
        {
        LEO_error_code=ER_LEO_NOINIT_IND;
        return FALSE;
        }
  }

no_init_prn=FALSE;
return TRUE;
}




LEO_FUNC(Bool32)  LEOInit(void)
{
int32_t   i;
leo_is_load = TRUE;
leo_enable_fon_recog=FALSE;
LEO_error_code=ER_LEO_NO_ERROR;

memset(alphabet_dig,0,256);
memset(&alphabet_dig[48],1,10);
memset(alphabet_all,1,256);
for(i=0;i<256;i++)
    {
    leo_alpha_reg[i]=0;
    }

if( !set_cpu )
	LEOSetPlatform( LEOGetCPU() );

leo_clear_stat();



if( access("C:\\method.txt",0)!=-1) // DEBUG
    fp_glob=fopen("D:\\method.txt","wb");
return TRUE;
}



LEO_FUNC(void)  LEOFreeAlphabets(void)
{
int32_t i;
for(i=0;i<256;i++)
    {
    if( leo_alpha_reg[i] )
        {
        my_free(leo_alpha_reg[i],0);
        leo_alpha_reg[i]=0;
        }
    }
leo_alpha_count=1;
return ;
}

LEO_FUNC(void)  LEODone(void)
{
if( leo_is_load )
    {
    nIsPrint=0;

    R35Done();
    MSKDone();
    EVNDone();
    CTB_done();
    //LEODonePass2(); // DEBUG mode

    leo_close_cont();
    LEO_ClearStat();
    leo_is_load = FALSE;
    no_init_prn=TRUE;
    no_init_hnd=TRUE;
    no_init_ndx=TRUE;

    ////////////////
    leo_init_evn_hnd=leo_init_net_hnd=leo_init_r35_hnd=
    leo_init_msk_hnd=leo_init_glu_hnd=FALSE;
    leo_init_evn_prn= //leo_init_net_prn=
    leo_init_r35_prn= leo_init_msk_prn=
    leo_init_msk_prn_mtr=FALSE ;
    leo_init_net_ndx= leo_init_r35_ndx =FALSE;
    ///////////////////


    }
LEOFreeAlphabets();
if( fp_glob )
    fclose(fp_glob);
return ;
}






uchar leo_register_alphabet(char alphabet[])
{
int32_t i;

for(i=1;i<=leo_alpha_count;i++)
    {
    if( !leo_alpha_reg[i] )
        break;
    if( !memcmp(leo_alpha_reg[i],alphabet,256) )
        return (uchar)i; // alphabet ready
    }
if( i>255 )
    return (uchar)0;
// new alphabet
leo_alpha_reg[i]=(char*)(my_alloc(256));
if( !leo_alpha_reg[i] )
    return (uchar)0;
memcpy(leo_alpha_reg[i],alphabet,256);
leo_alpha_count = i;
return (uchar)i;
}

LEO_FUNC(Bool32)  LEOSetAlphabet(  char     ansi_letters[] ) // char table[0-255]
{
int i, n,all,eng,rus;

if( !ansi_letters )
    return FALSE;
memset(alphabet,0,256);
for(n=i=0;i<256;i++)
	if( ansi_letters[i] )
        alphabet[ stdAnsiToAscii((uchar)i) ]=1;
if(  alphabet['\"'] )
	{
	 alphabet[0xd7]= alphabet[0xd8]=1;
	}
for(eng=all=rus=leo_alpha_type=i=0;i<256;i++)
	{
    if( alphabet[i] && leo_accepted[i] )
        {
		leo_alpha_type |= typ_of_alpha[i];
        all++;
        if( i<128 && (i>57||i<48))
            eng++;
        if( i>=128 )
            rus++;
        }
	}
leo_current_alpha_ndx=leo_register_alphabet((char*)(alphabet));
prn_roma_regim = (
        // cp1251 codes of the Cyrillic letters; the UTF-8 literals that
        // stood here were multichar constants indexing 0x90..0xA1
        !ansi_letters[0xC0] &&	// А
        ansi_letters['I'] &&
        ansi_letters[0xC1] &&	// Б
        ansi_letters[0xD1] &&	// С
        ansi_letters[0xC4] &&	// Д
        ansi_letters[0xC5] &&	// Е
        ansi_letters['1']);

if( leo_alpha_type&ALPH_R_E )
    leo_alpha_type=ALPH_R_E;
if( leo_alpha_type&ALPH_RALL )
    leo_alpha_type=ALPH_RALL;

if( leo_alpha_type!=ALPH_RUS  &&
    leo_alpha_type!=ALPH_DIG  &&
    leo_alpha_type!=ALPH_ROM  &&
    leo_alpha_type!=ALPH_RALL &&
    leo_alpha_type!=ALPH_R_E )
	leo_alpha_type=ALPH_ALL;
if( !nIsPrint && (leo_alpha_type==ALPH_RALL || leo_alpha_type==ALPH_R_E) )
    leo_alpha_type=ALPH_ALL;

if( eng && !rus && all && leo_alpha_type!=ALPH_ROM && leo_alpha_type!=ALPH_DIG )
    leo_alpha_type=ALPH_ENG;

if( nIsPrint )
    alphabet[0]=1;

leoSetAlphabet( (char*)(alphabet), leo_alpha_type);
LEOSetFont( prn_roma_regim ? LEO_FONT_TW : LEO_FONT_NONE); // Moscow Pension Tested
return TRUE;
}

LEO_FUNC(Bool32)  LEOSetupField(LeoFieldSetup* fs)
{
nIsPrint = 0;
LEOSetAlphabet((char*)(fs->AlphaTable));
DIFSetFont(0);
R35SetMTR(0);
nNdxWid  =  fs->BoxSize.x;
nNdxHei  =  fs->BoxSize.y;
field_number++;
if( field_number<MAX_FIELDS )
   {
   fields_tab[field_number]=fs->nFieldNo;
   }
nIsPrint = (uchar)((fs->nStyle&LS_PRINT)!=0);
if( nIsPrint )
    alphabet[0]=1;
return TRUE;
}

template<class F> static void leo_learnt(F &&value)
{
value(alphabet);
value(leo_alpha_type);
value(prn_roma_regim);
value(nIsPrint);
value(nNdxWid);
value(nNdxHei);
value(leo_typ_of_font);
}

LEO_FUNC(void) LEOSaveLearnt(std::vector<uchar> &bytes)
{
LearntSaver save(bytes);
leo_learnt(save);
}

LEO_FUNC(Bool32) LEOLoadLearnt(const uchar *&at, const uchar *end)
{
LearntLoader load(at,end);
leo_learnt(load);
if( !load.ok() )
    return FALSE;
leo_current_alpha_ndx=leo_register_alphabet((char*)(alphabet));
leoSetAlphabet((char*)(alphabet), leo_alpha_type);
LEOSetFont(leo_typ_of_font);
return TRUE;
}

LEO_FUNC(void) LEOSetFont( int32_t typ_of_font)
{
leo_typ_of_font = typ_of_font;
DIFSetFont( typ_of_font);
if( leo_typ_of_font & LEO_FONT_MTR )
    R35SetMTR(1);
return;
}

LEO_FUNC(Bool32)  LEOSetupPage(LeoPageSetup* ps)
{
//static int loc_num=0;
// can be used filed ps->AlphaStylesTable for select recog.tables
leo_clear_stat();
LEO_ClearStat();
leo_sizes_init_stat();
leo_typ_of_font = LEO_FONT_NONE;
save_alpha_valid=save_isPrint=0;
if( !ps->nIdPage )
	ps->nIdPage=LEO_CONT_STD_PAGE_ID/*loc_num++*/;
if( ps->nIdPage==-1 )
	ps->nIdPage=0;
if( ps->nIdPage )
    leo_enable_stored=leo_cont_new_page(ps->nIdPage);
else
    leo_enable_stored=FALSE;
field_number=0;
memset(&fields_tab[0],0,MAX_FIELDS);
return leo_enable_stored;
}











LEO_FUNC(Bool32)  LEORecogPrintChar( RecObject*  object )
{
RecVersions ver;
int small_wid=7, i,n, id_rast, id_alph, pen_prop=0, pen_size=0;
uchar let_narrow[]="()|1";

if( no_init_prn )
    {
    if( !leo_init_prn() )
        return FALSE;
    no_init_prn=FALSE;
    }

DIFClearRightZone(object->recData.recRaster.Raster ,
        (int16_t)object->recData.recRaster.lnPixWidth,
        (int16_t)(REC_GW_WORD8(object->recData.recRaster.lnPixWidth)),
        (int16_t)object->recData.recRaster.lnPixHeight);

if( leo_alpha_type==ALPH_ENG || leo_alpha_type==ALPH_R_E )
   small_wid=3;
if( leo_typ_of_font&LEO_FONT_MTR )
   small_wid=7;
LEO_error_code=ER_LEO_NO_ERROR;

pen_prop = leo_proport_penalty(0,0, object->recData.recRaster.lnPixWidth,
    object->recData.recRaster.lnPixHeight);

if( pen_prop>50 )
    {
    LEO_error_code=ER_LEO_SMALL_OBJECT;
	return FALSE;
    }
if( !object )
	{
	LEO_error_code=ER_LEO_NULL_OBJECT;
	return FALSE;
	}

if( object->recResults.Alt[0].Info )
    {
    char tmp[256];
    sprintf(tmp,"Restored raster. CTBase Number = %d",object->recResults.Alt[0].Info-1);
    }

if(leo_small_object(object,small_wid,small_wid))
	{
	LEO_error_code=ER_LEO_SMALL_OBJECT;
	return FALSE;
	}
pen_size=leo_sizes_penalty( object->recData.recRaster.lnPixWidth,
                            object->recData.recRaster.lnPixHeight);
if(  pen_size>73 && !(object->recData.recRaster.lnPixWidth*3<
                    object->recData.recRaster.lnPixHeight&&
                    object->recData.lwCompCnt==1&&
                    object->recData.recRaster.lnPixHeight>10) )
    {
    LEO_error_code=ER_LEO_SMALL_OBJECT;
	return FALSE;
    }
if(leo_big_object(object,150,150) )
	{
	LEO_error_code=ER_LEO_LARGE_OBJECT;
	return FALSE;
	}

object->recResults.lnAltMax=REC_MAX_VERS;
if( object->recData.lwCompCnt==0 )
    object->recData.lwCompCnt= EVNGetNumComp(&object->recData.recRaster);
{
int prop, i;
leoRecogPrintChar(object );
if(object->recResults.lnAltCnt )
      object->recData.recRaster.Raster[REC_MAX_RASTER_SIZE-1] =
               stdAnsiToAscii(object->recResults.Alt[0].Code);
prop = leo_wide_object(object);
ver = object->recResults;

if( ver.lnAltCnt )
{
pen_prop = leo_proport_penalty(ver.Alt[0].Code, ver.Alt[0].Prob, object->recData.recRaster.lnPixWidth,
    object->recData.recRaster.lnPixHeight);
}
if( prop<33 || pen_prop>10 )
    {
    Bool32 nar=(object->recData.recRaster.lnPixWidth*2<
    object->recData.recRaster.lnPixHeight);
    if( prop<33 )
        {
        for(i=0;i<ver.lnAltCnt;i++)
            {
            if( nar && strchr(let_narrow,ver.Alt[i].Code) )
                continue;
            ver.Alt[i].Prob>>=1;
            if( ver.Alt[i].Prob<1 )
             ver.Alt[i].Prob=1;
            }
        leo_sort_vers_prob(&ver);
        }
    else
        {
        for(i=0;i<ver.lnAltCnt;i++)
            {
            if( nar && strchr(let_narrow,ver.Alt[i].Code) )
                continue;
            if( ver.Alt[i].Prob>pen_prop )
                ver.Alt[i].Prob-=pen_prop;
            else
                ver.Alt[i].Prob=1;
            }
        leo_sort_vers_prob(&ver);
        if( ver.Alt[0].Prob==1 )
            ver.lnAltCnt=0;
        }

    object->recResults = ver;
    }

}


n = object->recResults.lnAltCnt;
for(i=0;i<n;i++)
    if( object->recResults.Alt[i].Prob==1 )
            object->recResults.Alt[i].Prob=2;
id_rast=0;
id_alph=LEO_VALID_NONE    ;
switch( leo_alpha_type )
    {
    case    ALPH_DIG    :
        id_alph=LEO_VALID_DIGIT   ;
        break;
    case    ALPH_RUS    :
        id_alph=LEO_VALID_RUSSIAN ;
        break;
    case    ALPH_ROM    :
        id_alph=LEO_VALID_LATIN   ;
        break;
    case    ALPH_ALL    :
        id_alph=LEO_VALID_ALL     ;
        break;
    default             :
        id_alph=LEO_VALID_NONE    ;
        break;
    }
if(leo_enable_stored )
    id_rast=leo_cont_store(&object->recData.recRaster,
                 (uchar)(n?object->recResults.Alt[0].Code:'~'),
                 (uchar)object->recData.lwCompCnt,
                 &object->recData.rect, (uchar)(leo_typ_of_font|0x01),
                 (uchar)(n?object->recResults.Alt[0].Prob:0),
                 (uchar)id_alph, &object->recResults,LEO_CONTROL_NONE);
object->recResults.Alt[0].Info = id_rast;
for(i=0;i<n;i++)
    object->recResults.Alt[i].Info = id_rast;

return TRUE;
}







// ����� � ������������
//////////////////
// ���������� ����� ������
///////////
// ���� ����� ���� ������ ������������ ?
// (��� �����, ��� ����� - ��������, ����� ���� � �� ����)
//////////////
// ������� ������ - � ���� � ������������� �����
// ������ ������ ������������ �/��� ������

/////////////




// return quality if validation, 0 if error





LEO_FUNC(Bool32) LEORecogCharPRN_expert(RecObject*  object)
{

LEO_error_code=ER_LEO_NO_ERROR;
if( !object )
	{
	LEO_error_code=ER_LEO_NULL_OBJECT;
	return FALSE;
	}
if( no_init_prn )
    {
    if( !leo_init_prn() )
        return FALSE;
    no_init_prn=FALSE;
    }
if(object->recData.recRaster.lnPixWidth<5 ||
   object->recData.recRaster.lnPixHeight<5 )
	{
	LEO_error_code=ER_LEO_SMALL_OBJECT;
	return FALSE;
	}
if(object->recData.recRaster.lnPixWidth>150 ||
   object->recData.recRaster.lnPixHeight>150 )
	{
	LEO_error_code=ER_LEO_LARGE_OBJECT;

	return FALSE;
	}


leo_decode_to_acsii(&object->recResults);
leoRecogCharPRN_expert(&object->recData.recRaster, &object->recResults);


return TRUE;
}




LEO_FUNC(Bool32)  LEORecogCharDebug( RecObject*  object )
{
leo_cuneiform(object);

leo_decode_to_ansi( &object->recResults );
return TRUE;
}











