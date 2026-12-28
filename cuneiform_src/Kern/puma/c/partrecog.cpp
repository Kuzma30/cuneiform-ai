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

//#define _USE_REF_  // Nick 23.05.2001

#ifdef _DEBUG
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

#include "puma.h"
#include "mpuma.h"
#include "specprj.h"
#include "ligas.h"		// 12.06.2002 E.P.

//#include "sjtl.h"


#ifdef _USE_REF_    // Nick 23.05.2001
 #include "ref.h"
#endif

#ifdef _DEBUG
#pragma warning(disable:4273)
#endif

static Bool32 rselstrProgressStep(uint32_t perc)
{
	return ProgressStep(2,NULL,perc);
}
static void   rselstrProgressFinish( void )
{
	ProgressStep(2,NULL,100);
}

////////////////////////////////////////
static Bool32 MakeStrings(CCOM_handle hccom,CPAGE_page hcpage)
{
	Bool32 rc = TRUE;
		 RSELSTR_SetImportData(RSELSTR_FNRSELSTR_ProgressStep, (void*) rselstrProgressStep);
		 RSELSTR_SetImportData(RSELSTR_FNRSELSTR_ProgressFinish, (void*) rselstrProgressFinish);

	 	 if(!ProgressStep(1,GetResourceString(IDS_MAKESTRING),5))
			rc = FALSE;

		 if(rc && !RSELSTR_ExtractTextStrings(hccom,hcpage))
		 {
			SetReturnCode_puma(RSELSTR_GetReturnCode());
			rc=FALSE;
		 }
//	RSELSTR_GetObjects(hccom,hcpage);
	return rc;
}
//////////////////////////////////////////
static Bool32 RecognizeSetup(int language)
{
	Bool32 rc = TRUE;
	// рапознавание строк
    PAGEINFO info = {0};
    GetPageInfo(puma_pg.hCPAGE,&info);

//    FrhPageSetup setup={0};
//    FrhFieldSetup fsetup={0};
    RSTR_Options opt={0};

//    opt.setup = &fsetup;
    opt.pageSkew2048 = info.Incline2048;//0
//    setup.nResolutionY = info.DPIY;//300;
    int32_t nResolutionY = info.DPIY;//300;
//    fsetup.nMaxLetWidth = 127;
//    fsetup.nMaxLetHeight = 64;
//    fsetup.wFlags = FFS_PRINTED;

    opt.language = language;
    puma_pg.global_buf_len=0;   // OLEG fot Consistent
//    if(!RSTR_NewPage(&setup,hCPAGE))
    // a Cyrillic language read with English, as Russian is in PUMA_LANG_RUSENG
    uchar secondEnglish = puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH;
    RSTR_SetImportData(RSTR_Word8_SecondEnglish, &secondEnglish);
    if(!RSTR_NewPage(nResolutionY, puma_pg.hCPAGE))
	{
		SetReturnCode_puma(RSTR_GetReturnCode());
		rc= FALSE;
	}

	if(rc && !RSTR_SetOptions (&opt))
	{
		SetReturnCode_puma(RSTR_GetReturnCode());
		rc= FALSE;
	}
	else
	{
		// Настройка параметров
		uchar w8 = (uchar)puma_opt.nLanguage;
		RSTR_SetImportData(RSTR_Word8_Language,&w8);

		uint16_t w16 = (uint16_t)info.DPIY;//300;
		RSTR_SetImportData(RSTR_Word16_Resolution,&w16);

		w8 = (uchar)puma_opt.bFax100;
		RSTR_SetImportData(RSTR_Word8_Fax1x2,&w8);

		w8 = (uchar)puma_opt.bDotMatrix;
		RSTR_SetImportData(RSTR_Word8_Matrix,&w8);

		w8 = 0;
		RSTR_SetImportData(RSTR_Word8_P2_active,&w8);

        w8 = 1;

		w8 = (uchar)puma_opt.bSpeller;
		RSTR_SetImportData(RSTR_Word8_Spell_check,&w8);

		RSTR_SetImportData(RSTR_pchar_user_dict_name,puma_opt.pUserDictName);

		// Передать язык в словарный контроль. 12.06.2002 E.P.
		// причем всегда 08.02.2008 DVP
		{
			uchar w8 = (uchar)language;
			RPSTR_SetImportData(RPSTR_FNIMP_LANGUAGE, &w8);
			RCORRKEGL_SetImportData(RCORRKEGL_FNIMP_LANGUAGE, &w8);
		}

	}
	return rc;
}

static Bool32 RecognizeStringsPass1(void)
{
	Bool32 rc = TRUE;
	// распознавание строк
	if(rc)
	{
		int count = CSTR_GetMaxNumber();
		int i;

		if(!ProgressStep(2,GetResourceString(IDS_PRG_RECOG),0))
			rc = FALSE;

		for(i=1;rc && i<=count;i++)
		{
			CSTR_line lin_out,lin_in;
			if(!ProgressStep(2,NULL,i*100/count))
				rc = FALSE;


			lin_out = CSTR_NewLine(i, CSTR_LINVERS_MAINOUT, -1); // OLEG
			if(lin_out == (CSTR_line)NULL)
			{
				SetReturnCode_puma(CSTR_GetReturnCode());
				rc = FALSE;
				break;
			}

			lin_in  = CSTR_GetLineHandle (i,CSTR_LINVERS_MAIN);
			if(lin_in == (CSTR_line)NULL)
			{
				SetReturnCode_puma(CSTR_GetReturnCode());
				rc = FALSE;
				break;
			}

			if (!RSTR_Recog(lin_in, lin_out) ) // Recognition
			{
				SetReturnCode_puma(RSTR_GetReturnCode());
                rc = FALSE;
				break;
			}
			/*
			else
			{
			if( !LDPUMA_Skip(hDebugCancelStringsPass2)&&
			(!LDPUMA_Skip(hDebugCancelPostSpeller)||
			!gbSpeller) )
			{
			PrintResult(i,lin_out);
			}
			}
			*/

#ifdef _USE_REF_    // Nick 23.05.2001
			{
             int32_t numFind = 0;
			 REF_findEtaz(lin_in, lin_out, &numFind);
               // есть формулы ?
			 if( numFind > 0 )
			 {
				 // новое число строк
				 count = CSTR_GetMaxNumber();

				 CSTR_DeleteLine( lin_out );

				 // изменить номер текущей строки
				 RSTR_ChangeLineNumber(-1);
				 // перераспознать строку
				 i--;
			 }
			}
#endif
		}
	}

#ifdef _USE_REF_    // Nick 23.05.2001
	// попробуем найти куски формул
	REF_unionEtaz();
#endif

	if(rc)
	{
		if(!ProgressStep(2,GetResourceString(IDS_PRG_RECOG2),100))
			rc = FALSE;
		rc = RSTR_EndPage(puma_pg.hCPAGE);
		if(!rc)
			SetReturnCode_puma(RSTR_GetReturnCode());
	}

	return rc;
}
//////////////////////////////////////////
static Bool32 RecognizeStringsPass2()
{
	Bool32 rc = TRUE;
	// рапознавание строк

	uchar w8 = 1;
	RSTR_SetImportData(RSTR_Word8_P2_active,&w8);

	int count = CSTR_GetMaxNumber();
	int i;

	if(!ProgressStep(2,GetResourceString(IDS_PRG_RECOG2),0))
		rc = FALSE;

	for(i=1;rc && i<=count;i++)
	{
		CSTR_line lin_out,lin_in;
		if(!ProgressStep(2,NULL,i*100/count))
			rc = FALSE;


		lin_out = CSTR_GetLineHandle(i, CSTR_LINVERS_MAINOUT);
		if(lin_out == (CSTR_line)NULL)
		{
        continue;
//			SetReturnCode_puma(CSTR_GetReturnCode());
//			rc = FALSE;
//			break;
		}

		lin_in  = CSTR_GetLineHandle (i,CSTR_LINVERS_MAIN);
		if(lin_in == (CSTR_line)NULL)
		{
        continue;
//			SetReturnCode_puma(CSTR_GetReturnCode());
//			rc = FALSE;
//			break;
		}

		if (!RSTR_Recog(lin_in, lin_out) ) // Recognition
		{
			SetReturnCode_puma(RSTR_GetReturnCode());
			break;
		}
		/*
		else
		{
        if( !LDPUMA_Skip(hDebugCancelPostSpeller)||
		!gbSpeller )
		{
		PrintResult(i,lin_out);
		}
        }
		*/

	}
	if(rc)
	{
		rc = RSTR_EndPage(puma_pg.hCPAGE);
		if(!rc)
			SetReturnCode_puma(RSTR_GetReturnCode());
	}

	return rc;
}
///////////////////////////////////////////////
/*
static Bool StoreColorStrings()
{
Bool            rc = TRUE;
int             count = CSTR_GetMaxNumber();
int             i;


	for(i=1;rc && i<=count;i++)
	{
	CSTR_line lin_in;

	  if(!ProgressStep(2,NULL,i*100/count))
	  rc = FALSE;

		lin_in  = CSTR_GetLineHandle (i,CSTR_LINVERS_MAINOUT);
		if(lin_in == (CSTR_line)NULL)
		{
		SetReturnCode_puma(CSTR_GetReturnCode());
		rc = FALSE;
		break;
		}
        CSTR_rast       rst=CSTR_GetFirstRaster(lin_in);
        CSTR_rast_attr  attr;
        Point32         point,size;
        uint32_t          lpColor[10];
        uchar           lpMask[4096];

		  for(rst=CSTR_GetNext(rst);rst;rst=CSTR_GetNext(rst))
		  {
		  CSTR_GetAttr(rst,&attr);
		  point.x = attr.col;
		  point.y = attr.row;
		  size.x  = attr.w;
		  size.y  = attr.h;
		  if( attr.flg & (CSTR_f_let|CSTR_f_bad|CSTR_f_punct) )
		  {
		  CSTR_GetImage(rst,lpMask,CSTR_TYPE_IMAGE_RS1);
		  *lpColor=3;
		  if( !RCOLOR_GetColorMask( point, lpMask, size, lpColor) )
		  {
		  SetReturnCode_puma(RCOLOR_GetReturnCode());
		  rc = FALSE;
		  return rc;
		  }
		  attr.ColorLtr   = *((uchar*)lpColor);
		  attr.ColorBack  = *(((uchar*)lpColor)+1);
		  CSTR_SetAttr(rst,&attr);
		  }
		  }

			}

			  return rc;
}*/
double portion_of_rus_letters(CSTR_line lin_ruseng)
{
    if( !lin_ruseng )
        return 0;
    CSTR_rast_attr  attr;
    CSTR_rast       rast=CSTR_GetFirstRaster(lin_ruseng);
    UniVersions     uv;
    int     nRus=0, nAll=0;
    for(rast = CSTR_GetNext(rast);rast;rast=CSTR_GetNext(rast))
    {
        CSTR_GetAttr(rast,&attr);
        CSTR_GetCollectionUni(rast,&uv);
        if( attr.flg&(CSTR_f_let) )
        {
            if( attr.language==PUMA_LANG_RUSSIAN && uv.lnAltCnt && uv.Alt[0].Prob>100 &&
                !strchr("0123456789/%",uv.Alt[0].Code[0]) )
                nRus++;
            nAll++;
        }
    }
    if( !nAll )
        return 0;

    return (double)nRus/(double)nAll;
}
///////////////////////////////////////////////
Bool32 Recognize()
{
	Bool32 rc = TRUE;
	CSTR_DeleteAll();

	if(puma_pg.hCPAGE)
		CPAGE_UpdateBlocks(puma_pg.hCPAGE,/*TYPE_DESK*/TYPE_CPAGE_TABLE);
	//
	// Сохраним опсиание Layout в файл.
	//
	//
	// Прочитаем опсиание Layout из файла.
	//


	if(rc && IsUpdate(FLG_UPDATE_CCOM) )
	{
		{
			PRGTIME prev = StorePRGTIME(0, 5);
			PAGEINFO info = {0};
			if(GetPageInfo(puma_pg.hCPAGE,&info))
			{
				rc = ExtractComponents( FALSE , NULL, (puchar)info.szImageName);
			}
			else
			{
				SetReturnCode_puma(CPAGE_GetReturnCode());
				rc = FALSE;
			}
			RestorePRGTIME(prev);
		}
	}
	//
	// Получим описатель страницы
	//
	puma_pg.hCPAGE = CPAGE_GetHandlePage(CPAGE_GetCurrentPage());
	//
	// Выделим строки
	//

	if(rc)
	{
		{
			PRGTIME prev = StorePRGTIME(5, 10);
			rc = MakeStrings(puma_pg.hCCOM,puma_pg.hCPAGE);
			RestorePRGTIME( prev );
            //
            //  удалим общий контейнер
            //
            //CCOM_DeleteContainer(REXCGetContainer());hCCOM=NULL;

			//
			// распознаем строки
			//

			if(rc)
			{
				CSTR_SortFragm( 0 );
				rc = RecognizeSetup(puma_opt.nLanguage);

				if(rc)
				{
					PRGTIME prev = StorePRGTIME(10, 60);

                    if(1)
                    {
                        CSTR_SortFragm( 0 );
                        CSTR_line   ln;
                        CSTR_attr   attr;
                        int32_t       nf=CSTR_GetMaxFragment(0),i;
                        CPAGE_block      hBlock = CPAGE_GetBlockFirst(puma_pg.hCPAGE,TYPE_TEXT);
                        if( hBlock)
                        {
                            int32_t       *flagfrag;
                            flagfrag=(int32_t*)myAlloc(nf*sizeof(int32_t));

                            if( flagfrag )
                            {
                                memset(flagfrag,0,nf*sizeof(int32_t));
                                for (i=0; hBlock && i<nf ; i++)
                                {
                                    //nunfrag[i]=CPAGE_GetBlockInterNum(hCPAGE,hBlock);
                                    flagfrag[i]=CPAGE_GetBlockFlags(puma_pg.hCPAGE,hBlock);
                                    hBlock = CPAGE_GetBlockNext (puma_pg.hCPAGE,hBlock,TYPE_TEXT);
                                }
                                for(i=1;i<=nf;i++)
                                {
                                    ln=CSTR_FirstLineFragm( i, 0);
                                    if( ln )
                                    {
                                        CSTR_GetLineAttr(ln,&attr);
                                        if( flagfrag[attr.fragment-1]&CPAGE_BLOCK_USER )
                                        {
                                            attr.Flags |= CSTR_STR_HandFragment;
                                            CSTR_SetLineAttr(ln,&attr);
                                        }
                                        do
                                        {
                                            ln = CSTR_NextLineFragm(ln);
                                            if( ln )
                                            {
                                                CSTR_GetLineAttr(ln,&attr);
                                                if( flagfrag[attr.fragment-1]&CPAGE_BLOCK_USER )
                                                {
                                                    attr.Flags |= CSTR_STR_HandFragment;
                                                    CSTR_SetLineAttr(ln,&attr);
                                                }
                                            }
                                        }while( ln );
                                    }
                                }
                                myFree(flagfrag);
                            }
                        }

                    }
					rc = RecognizeStringsPass1();
					RestorePRGTIME( prev );
					if(rc)
					{
                        ///////////////////////////////
                        // OLEG : 01-05-18 : for GiP //
                        ///////////////////////////////
                        if(SPEC_PRJ_GIP==puma_opt.nSpecialProject&&puma_opt.nLanguage==PUMA_LANG_RUSENG)
                        {
                            int         i,j,n;
                            double      s;
                            CSTR_line   lin_ruseng;

                            n = CSTR_GetMaxNumber();
                            for(s=0.0, i=1;i<=n;i++)
                            {
                                lin_ruseng = CSTR_GetLineHandle(i, 1);
                                s += portion_of_rus_letters(lin_ruseng);
                            }
                            if( n )
                                s /= (double)n;
                            if( n && s<0.4 )
                            {

                                for(i=0;i<=n;i++)
                                {
                                    for(j=1;j<10;j++)
                                    {
                                        lin_ruseng = CSTR_GetLineHandle(i, j);
                                        if( lin_ruseng  )
                                            CSTR_DeleteLine(lin_ruseng);
                                    }
                                }
                                puma_opt.nLanguage = PUMA_LANG_ENGLISH;
                                rc = RecognizeSetup(puma_opt.nLanguage );
                                PRGTIME prev = StorePRGTIME(10, 60);
                                rc = RecognizeStringsPass1();
                                RestorePRGTIME( prev );
                            }
                        }
						{
							PRGTIME prev = StorePRGTIME(60, 85);

							rc = RecognizeStringsPass2();

							RestorePRGTIME( prev );
						}
                        //
						// Дораспознаем по словарю
						//
                        CSTR_SortFragm( 1 );
                        RPSTR_CollectCapDrops(1);
                        if(rc)
                            rc = ProgressStep(2,GetResourceString(IDS_CORRECTSPELL),85);
						if(rc && puma_opt.bSpeller)
						{
							if( !RPSTR_CorrectSpell(1))
							{
								SetReturnCode_puma(RPSTR_GetReturnCode());
								rc= FALSE;
							}
						}
						//
						// Скорректируем результат распознавани
						//
                        CSTR_SortFragm( 1 );
                        if(rc)
                            rc = ProgressStep(2,GetResourceString(IDS_CORRECTRESULT),90);
						if(rc)
						{
//							if( !RPSTR_SetImportData(RPSTR_Bool32_Fax100,&gbFax100) ||
//                              !RPSTR_CorrectKegl(1))
							if( !RCORRKEGL_SetImportData(RCORRKEGL_Bool32_Fax100,&puma_opt.bFax100) ||
                                !RCORRKEGL_CorrectKegl(1))
							{
								SetReturnCode_puma(RPSTR_GetReturnCode());
								rc= FALSE;
							}
						}
                        CSTR_SortFragm( 1 );
                        RPSTR_CorrectIncline(1);
//                        RPSTR_CollectCapDrops(1);
//#ifdef _DEBUG
//#endif
						//
						// Печать результатов в консоль
						//

                        int count = CSTR_GetMaxNumber();
                        /*
                        //
                        // Печать строк во временный файл
                        //
                        Handle tmpfile=LDPUMA_FOpen(NULL,"at");
                        char    str[1024];
                        if( tmpfile )
                            {
                            for(int i=1;i<=count;i++)
                                    {
                                    CSTR_LineToTxt(CSTR_GetLineHandle(i, 1),str);
                                    LDPUMA_FPuts(tmpfile,str);
                                    }
                            LDPUMA_FClose(tmpfile);
                            }
                            */
						//
                        // OLEG fot Consistent
						if( SPEC_PRJ_CONS==puma_opt.nSpecialProject )
						{
							char    *   buf = &puma_pg.global_buf[0], buf_str[1024];
							char	*	pb = buf;
							puma_pg.global_buf_len=0;
							CSTR_line   buf_line;
							count = CSTR_GetMaxNumber();

							for(int i=1;i<=count;i++)
							{
								buf_line = CSTR_GetLineHandle(i, 1);
								CSTR_LineToTxt_Coord(buf_line,buf_str,1023);
								strcpy(pb, buf_str);
								int len = strlen(pb);
								pb += len + 1;
								puma_pg.global_buf_len+=len+1;
							}
							*pb = 0;
							puma_pg.global_buf_len++;

							// OLEG fot Consistent
						}
						// Отформатируем результат
						//

						//Нормализуем вертикальные строки

						RPSTR_NormalizeVertStr();

						if(!ProgressStep(2,GetResourceString(IDS_FORMAT),95))
							rc = FALSE;
						if(rc)
						{
							SetOptionsToFRMT();
							if(puma_pg.hEdPage)
							{
								CED_DeletePage(puma_pg.hEdPage);
								puma_pg.hEdPage = NULL;
							}
							if(!RFRMT_Formatter(puma_pg.szInputFileName,&puma_pg.hEdPage))
							{
								SetReturnCode_puma(RFRMT_GetReturnCode());
								rc = FALSE;
							}
							else {
								// read in two alphabets: each word in one
								if(puma_opt.nLanguage == PUMA_LANG_RUSENG ||
										puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH)
									UnifyScripts(puma_pg.hEdPage);
								ForgetOtherWords();
								if(puma_opt.bSpeller && puma_opt.bMendWords)
									MendWords(puma_pg.hEdPage);
							}
						}
					}
                                }
                        }
                }
					}/*
					 if(rc)
					 {
					 if(LDPUMA_Skip(hDebugCancelStringsColor) &&
					 LDPUMA_Skip(hDebugCancelBinarize))
					 {
					 PRGTIME prev = StorePRGTIME(90, 100);
					 rc = StoreColorStrings();
					 RestorePRGTIME( prev );
					 }
					 else
					 LDPUMA_Console("Пропущен этап определения цвета букв и фона.\n");
					 }
					 */
					 if(!ProgressStep(2,NULL,100))
						 rc = FALSE;
					 return rc;
}
