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


#include <string>
#include <cstring>
#include <cstdlib>
#include <cassert>

#include "puma.h"

#include "mpuma.h"
#include "compat_defs.h"
#include "rdoc.h"
#include "rout.h"

thread_local PumaOptions puma_opt;
thread_local PumaPage puma_pg;
thread_local ProgressFns progress_fn;
thread_local static puchar gpInputDIB = NULL;



//////////////////////////////////////////////////////////////////
// 07.07,2000 Allex
// Вынес Бинаризацию наверх из PreProcessImage
//////////////////////////////////////////////////////////Allex
//CIMAGEBITMAPINFOHEADER info;

Bool32 BinariseImage()
{
    Bool32 rc = TRUE;
    //char * lpRecogName = NULL;

    if(InitPRGTIME())
        ProgressStart();
    //
    // Бинаризуем изображение
    //
    puma_pg.pRecogDIB = gpInputDIB;
    puma_pg.pRecogName = PUMA_IMAGE_USER;

    if(!ProgressStep(1,GetResourceString(IDS_PRG_OPEN),10))
        rc = FALSE;

    /////////////////////////////////////////////////////Allex
    //CIMAGEBITMAPINFOHEADER info;
    if(!CIMAGE_GetImageInfo((puchar)PUMA_IMAGE_USER,&puma_pg.info))
    {
        SetReturnCode_puma(CIMAGE_GetReturnCode());
        rc = FALSE;
    }

    if(!ProgressStep(2,GetResourceString(IDS_PRG_OPEN),100))
        rc = FALSE;

    if(rc && puma_pg.info.biBitCount>1)
    {
        PRGTIME prev = StorePRGTIME(10, 100);
        if(!RIMAGE_Binarise((puchar )PUMA_IMAGE_USER,(puchar)PUMA_IMAGE_BINARIZE,4,0))//RIMAGE_BINARISE_KRONROD
        {
            SetReturnCode_puma(RIMAGE_GetReturnCode());
            rc = FALSE;
        }
        else
        {
            if(!CIMAGE_ReadDIB((puchar )PUMA_IMAGE_BINARIZE,(Handle*)&puma_pg.pRecogDIB,TRUE))
            {
                SetReturnCode_puma(CIMAGE_GetReturnCode());
                rc = FALSE;
            }
            else
            {
                PAGEINFO info={0};
                GetPageInfo(puma_pg.hCPAGE,&info);
                info.Images|=IMAGE_BINARIZE;
                SetPageInfo(puma_pg.hCPAGE,info);
            }

            puma_pg.pRecogName = PUMA_IMAGE_BINARIZE;
        }

        //              RCOLOR_SetProgress(rcolorStart,rcolorStep,rcolorFinish);
        //              if(!RCOLOR_Convert(gpInputDIB,&gpRecogDIB))
        //              {
        //                      SetReturnCode_puma(RCOLOR_GetReturnCode());
        //                      rc = FALSE;
        //              }
        //              else
        //                      LDPUMA_CreateWindow(PUMA_IMAGE_BINARIZE,gpRecogDIB);

        RestorePRGTIME(prev);
    }
    else
    {
        if(rc && puma_pg.info.biBitCount > 1)
        { // Дальнейшая работа без бинаризатора невозможна !
            SetReturnCode_puma(IDS_ERR_NOBINARIZATION);
            rc = FALSE;
        }
    }

    if(DonePRGTIME())
        ProgressFinish();

    return rc;
}

//////////////////////////////////////////////////
thread_local static int32_t s_ConsoleLine = 0;
static Bool32 PreOpenInitialize(const char * lpFileName)
{
    Bool32 rc = TRUE;
#ifdef _DEBUG// Piter
    if(nDebugAllocMemory>0)
        _CrtSetBreakAlloc(nDebugAllocMemory);
#endif// Piter
    // Удалим предыдущие окна отладки.

    PUMA_XClose();
    ResetPRGTIME();
    s_ConsoleLine = -1;
    SetUpdate(FLG_UPDATE,FLG_UPDATE_NO);
    SetReturnCode_puma(IDS_ERR_NO);
    return rc;
}
//////////////////////////////////////////////////
static Bool32  PostOpenInitialize(const char * lpFileName)
{
    Bool32 rc = TRUE;
    CIMAGEBITMAPINFOHEADER info;
    if(!CIMAGE_GetImageInfo((puchar)PUMA_IMAGE_USER,&info))
    {
        SetReturnCode_puma(CIMAGE_GetReturnCode());
        rc = FALSE;
    }
    else
    {
        puma_opt.RectTemplate.left = 0;
        puma_opt.RectTemplate.right = info.biWidth;
        puma_opt.RectTemplate.top = 0;
        puma_opt.RectTemplate.bottom = info.biHeight;
    }
    if(lpFileName)
    {
        strcpy(puma_pg.szInputFileName,lpFileName);
        strcpy(puma_opt.szLayoutFileName,lpFileName);
        char * s = strrchr(puma_opt.szLayoutFileName,'.');
        if(s)
            *s = 0;
        strcat(puma_opt.szLayoutFileName,".bin");
    }
    else
        puma_pg.szInputFileName[0]='\0';
    puma_pg.hCPAGE = CreateEmptyPage();
    return rc;
}
/////////////////////////////////////////////////
PUMA_FUNC(Bool) PUMA_XOpen(void * pDIB, const char *filename)
{
    Bool rc = TRUE;
    PreOpenInitialize(filename);
    assert(pDIB);
    if( pDIB == NULL) {
        SetReturnCode_puma(IDS_ERR_IMAGE);
        rc = FALSE;
    }
    else
        gpInputDIB = (puchar)pDIB;
    //
    // Запишем изображение
    //
    if(rc) {
        if(!CIMAGE_WriteDIB((puchar)PUMA_IMAGE_USER,pDIB,1))
        {
            SetReturnCode_puma(CIMAGE_GetReturnCode());
            rc = FALSE;
        }
    }
    if(rc)
        rc = PostOpenInitialize(filename);
    return rc;
}
/////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_XOpenClbk(PUMAIMAGECALLBACK CallBack,const char * lpFileName)
{
    Bool32 rc = TRUE;
    PUMAIMAGECALLBACK * lpCallBack = &CallBack;

    PreOpenInitialize(lpFileName);
    if( lpCallBack == NULL ||
        lpCallBack->CIMAGE_ImageClose==NULL ||
        lpCallBack->CIMAGE_ImageOpen ==NULL ||
        lpCallBack->CIMAGE_ImageRead==NULL )
    {
        SetReturnCode_puma(IDS_ERR_IMAGE);
        rc = FALSE;
    }
    //
    // Запишем изображение
    //
    if(rc)
    {
        if(!CIMAGE_WriteCallbackImage((puchar)PUMA_IMAGE_USER,*(CIMAGEIMAGECALLBACK*)lpCallBack))
        {
            SetReturnCode_puma(CIMAGE_GetReturnCode());
            rc = FALSE;
        }
        else
        {
            if(!CIMAGE_ReadDIB((puchar)PUMA_IMAGE_USER,(Handle *)&gpInputDIB,1))
            {
                SetReturnCode_puma(CIMAGE_GetReturnCode());
                rc = FALSE;
            }
            //gpInputDIB = (puchar)pDIB;
        }
    }
    if(rc)
        rc = PostOpenInitialize(lpFileName);
    return rc;
}//////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_XGetRotateDIB(void ** lpDIB, Point32 * p)
{
    Bool32 rc = TRUE;
    puchar lpImage = (puchar)PUMA_IMAGE_USER;
    //
    // Определим угол поворота страницы
    //
    PAGEINFO    PInfo = {0};



    if(!CPAGE_GetPageData(puma_pg.hCPAGE,PT_PAGEINFO,(void*)&PInfo,sizeof(PInfo)))
    {
        SetReturnCode_puma(CPAGE_GetReturnCode());
        rc = FALSE;
    }
    else
    {
        CIMAGEBITMAPINFOHEADER info;
        if(PInfo.BitPerPixel>1)
            lpImage = (puchar)PUMA_IMAGE_BINARIZE;

        if(CIMAGE_GetImageInfo(lpImage,&info))
        {
            if(PInfo.Incline2048>0)
            {
                p->x = (int32_t)info.biWidth * PInfo.Incline2048 / 2048 * PInfo.Incline2048 / 2048;
                p->y = (int32_t)(info.biWidth ) * PInfo.Incline2048 / 2048;
            }
            else
            {
                p->x = -(int32_t)info.biHeight * PInfo.Incline2048 / 2048+(int32_t)info.biWidth * PInfo.Incline2048 / 2048 * PInfo.Incline2048 / 2048;
                p->y = 0;
            }
        }
        else
        {
            SetReturnCode_puma(CIMAGE_GetReturnCode());
            rc = FALSE;
        }
    }
    //
    // Создадим довернутое изображение
    //
    if(rc)
    {
        PAGEINFO           PInfo = {0};
        GetPageInfo(puma_pg.hCPAGE,&PInfo);

        CIMAGE_DeleteImage((puchar)PUMA_IMAGE_ROTATE	);

        CIMAGE_EnableMask(lpImage,(puchar)"r",FALSE);
        if(!RIMAGE_Rotate(lpImage,
                          (puchar)PUMA_IMAGE_ROTATE,
                          PInfo.Incline2048,2048, 0))
        {
            SetReturnCode_puma(RIMAGE_GetReturnCode());
            rc = FALSE;
        }

        if(rc)
        {
            if(!CIMAGE_ReadDIB((puchar)PUMA_IMAGE_ROTATE,lpDIB,TRUE))
            {
                SetReturnCode_puma(CIMAGE_GetReturnCode());
                rc = FALSE;
            }
        }
        CIMAGE_EnableMask(lpImage,(puchar)"r",TRUE);
        PInfo.Images|=IMAGE_ROTATE;
        SetPageInfo(puma_pg.hCPAGE,PInfo);
    }
    return rc;
}
//////////////////////////////////////////////////
PUMA_FUNC(Bool) PUMA_XClose()
{
    CLINE_Reset();
    ClearAll();
    // очистим
    // clean
    CIMAGE_Reset();
    CPAGE_DeleteAll();
    RIMAGE_Reset();
    puma_pg.hCPAGE=NULL;

    puma_pg.pRecogDIB = gpInputDIB = NULL;
    return true;
}
//////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_XPageAnalysis( )
{
    Bool32 rc = FALSE;

    ResetPRGTIME();
    if(InitPRGTIME())
        ProgressStart();

#ifdef _DEBUG
    _CrtMemState checkPt1;
    _CrtMemCheckpoint( &checkPt1 );
    _CrtMemDumpStatistics( &checkPt1 );
    _CrtDbgReport(_CRT_WARN, NULL, 0, NULL, "WARNING: Page Analysis.\n");
    //	_CrtMemDumpAllObjectsSince(NULL);
#endif

    rc = Layout(puma_pg.pRecogDIB);
    if(DonePRGTIME())
        ProgressFinish();
    return rc;
}
//////////////////////////////////////////////////
PUMA_FUNC(Bool) PUMA_XFinalRecognition( )
{
    Bool rc = TRUE;
    ResetPRGTIME();
    if(InitPRGTIME())
        ProgressStart();
    // Проверим: выделены ли фрагменты.
    if(!CPAGE_GetCountBlock(puma_pg.hCPAGE) || IsUpdate(FLG_UPDATE_CPAGE))
    {
        PRGTIME prev = StorePRGTIME(0,20);
        rc = Layout(puma_pg.pRecogDIB);
        RestorePRGTIME( prev );
        if(rc) {
            PRGTIME prev = StorePRGTIME(20,100);
            rc = Recognize();
            RestorePRGTIME( prev );
        }
    }
    else {
        if(rc) {
            //                      PRGTIME prev = StorePRGTIME(20,100);
            rc = Recognize();
            //                      RestorePRGTIME( prev );
        }
    }
    if(DonePRGTIME())
        ProgressFinish();

    return rc;
}
//////////////////////////////////////////////////
PUMA_FUNC(Bool) PUMA_XSave(const char * lpOutFileName, int32_t lnFormat, int32_t lnCode ) {
    char *fname = strdup(lpOutFileName);
    Bool res;
    winpath_to_internal(fname);
    res = PUMA_Save(puma_pg.hEdPage, fname, lnFormat, lnCode,FALSE );
    free(fname);
    return res;
}
//////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_Save(CED_page hEdPage, const char * lpOutFileName, int32_t lnFormat, int32_t lnCode, Bool32 bAppend )
{
    Bool32 rc = TRUE;
    CED_page prevEdPage = puma_pg.hEdPage;

    if(hEdPage == NULL)
        hEdPage = puma_pg.hEdPage;

    puma_pg.hEdPage = hEdPage;

    if(puma_pg.hEdPage==NULL)
    {
        SetReturnCode_puma(IDS_ERR_PARAM);
        return FALSE;
    }

    if(InitPRGTIME())
        ProgressStart();
            switch(lnFormat)
            {
    #ifdef _DEBUG
                    case PUMA_DEBUG_TOTEXT:
                rc = SaveToText((char*)lpOutFileName,lnCode);
                break;
    #endif
                    case PUMA_TORTF:
                /*
                            SetOptionsToFRMT();
                            rc = RFRMT_SaveRtf((char*)lpOutFileName,lnCode);
                            if(!rc)
                                    SetReturnCode_puma(RFRMT_GetReturnCode());
                                    */
                if(bAppend)
                    rc = CED_MergeFormattedRtf((char*)lpOutFileName, puma_pg.hEdPage);
                else
                    rc = CED_WriteFormattedRtf((char*)lpOutFileName, puma_pg.hEdPage);

                if(!rc)
                    SetReturnCode_puma(CED_GetReturnCode());
                break;
                    case PUMA_TOEDNATIVE:
                rc = CED_WriteFormattedEd((char*)lpOutFileName, puma_pg.hEdPage);
                if(!rc)
                    SetReturnCode_puma(CED_GetReturnCode());
                break;
                    case PUMA_TOTEXT:
                    case PUMA_TOSMARTTEXT:
                    case PUMA_TOTABLETXT:
                    case PUMA_TOTABLEDBF:
                    case PUMA_TOHTML:
                    case PUMA_TOHOCR:
                rc = ConverROUT((char *)lpOutFileName, lnFormat, lnCode, bAppend);
                break;
                    case PUMA_TOPDF:
                    case PUMA_TODOCX:
                    case PUMA_TOLATEX:
                    case PUMA_TOTSV:
                    case PUMA_TOCELLS:
                rc = SaveDocument(lpOutFileName, lnFormat);
                break;
                    default:
                SetReturnCode_puma(IDS_ERR_NOTIMPLEMENT);
                rc = FALSE;
            }
    if(DonePRGTIME())
        ProgressFinish();

    puma_pg.hEdPage = prevEdPage;
    return rc;
}
/////////////////////////////////////////////////////////////////////////
PUMA_FUNC(uint32_t) PUMA_SaveToMemory(CED_page hEdPage, int32_t lnFormat, int32_t lnCode, char * lpMem, uint32_t size )
{
    Bool32 rc = 0;
    CED_page prevEdPage = puma_pg.hEdPage;

    if(hEdPage == NULL)
        hEdPage = puma_pg.hEdPage;

    puma_pg.hEdPage = hEdPage;

    if(puma_pg.hEdPage==NULL)
    {
        SetReturnCode_puma(IDS_ERR_PARAM);
        return rc;
    }

    if(InitPRGTIME())
        ProgressStart();
    switch(lnFormat)
    {
            case PUMA_TOTEXT:
            case PUMA_TOSMARTTEXT:
            case PUMA_TOTABLETXT:
            case PUMA_TOTABLEDBF:
            case PUMA_TOHTML:
        rc = ConverROUTtoMemory(hEdPage, lnFormat, lnCode, (Byte*)lpMem, size);
        break;
            default:
        SetReturnCode_puma(IDS_ERR_NOTIMPLEMENT);
    }
    if(DonePRGTIME())
        ProgressFinish();

    puma_pg.hEdPage = prevEdPage;
    return rc;
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumLanguages(int32_t nPrev )
{
    return _EnumLanguage(nPrev);
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumFormats(int32_t nPrev )
{
    return _EnumFormats(nPrev);
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumCodes(int32_t format, int32_t nPrev )
{
    return _EnumCodes(format,nPrev);
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumFormatMode(int32_t nPrev )
{
    return _EnumFormatMode(nPrev);
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumTable(int32_t nPrev )
{
    return _EnumTable(nPrev);
}
//////////////////////////////////////////////////
PUMA_FUNC(int32_t) PUMA_EnumPicture(int32_t nPrev )
{
    return _EnumPicture(nPrev);
}
////////////////////////////////////////////////////
PUMA_FUNC(void) PUMA_RenameImageName(char * name)
{
    if(name)
        strcpy(puma_pg.szInputFileName,name);
    else
        puma_pg.szInputFileName[0]='\0';
}
////////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_XGetTemplate(Rect32 *pRect)
{
    *pRect=puma_opt.RectTemplate;
    return TRUE;
}
////////////////////////////////////////////////////
PUMA_FUNC(Bool32) PUMA_XSetTemplate(Rect32 rect)
{
    Rect32 old_rect = puma_opt.RectTemplate;
    Bool32 rc = FALSE;
    CIMAGEBITMAPINFOHEADER info = {0};

    if(CIMAGE_GetImageInfo((puchar)PUMA_IMAGE_USER,&info))
    {
        CIMAGE_Rect full = {0,0,(uint32_t)(info.biWidth),(uint32_t)(info.biHeight)};
        PAGEINFO           PInfo = {0};

        GetPageInfo(puma_pg.hCPAGE,&PInfo);
        //		PInfo.status &= ~(PINFO_USERTEMPLATE | PINFO_AUTOTEMPLATE);
        PInfo.status &= ~3;
        if(rect.left<0 && rect.right<0 &&
           rect.bottom<0 && rect.top<0)
        {
            rect.bottom = full.dwHeight;
            rect.left   = full.dwX;
            rect.right  = full.dwWidth;
            rect.top	= full.dwY;
        }

        if(old_rect.bottom == rect.bottom &&
           old_rect.left == rect.left &&
           old_rect.right== rect.right &&
           old_rect.top == rect.top)
        {
            PInfo.X = rect.left;
            PInfo.Y = rect.top;
            SetPageInfo(puma_pg.hCPAGE,PInfo);
            return TRUE;
        }
        if(CIMAGE_AddReadCloseRects((puchar)PUMA_IMAGE_USER,1, &full))
        {
            if(rect.left>=0 && rect.top>=0 &&
               (rect.right-rect.left)<=info.biWidth &&
               (rect.bottom - rect.top)<=info.biHeight)

            {
                CIMAGE_Rect r = {rect.left,rect.top,(uint32_t)(rect.right-rect.left),(uint32_t)(rect.bottom-rect.top)};
                rc = CIMAGE_RemoveReadCloseRects((puchar)PUMA_IMAGE_USER,1, &r);
                PInfo.X = rect.left;
                PInfo.Y = rect.top;
            }
            else
            {
                CIMAGE_Rect r = {0,0,(uint32_t)(info.biWidth-1),(uint32_t)(info.biHeight-1)};
                rc = CIMAGE_RemoveReadCloseRects((puchar)PUMA_IMAGE_USER,1, &r);
                PInfo.X = 0;
                PInfo.Y = 0;
            }
            SetPageInfo(puma_pg.hCPAGE,PInfo);
            SetUpdate(FLG_UPDATE,FLG_UPDATE_NO);
            puma_opt.RectTemplate = rect;
        }
    }
    return rc;
}
///////////////////////////////
//OLEG fot Consistent
PUMA_FUNC(void) PUMA_GetSpecialBuffer(char * szResult,int32_t *nResultLength)
{

    if( nResultLength )
        *nResultLength = puma_pg.global_buf_len;
    if( szResult )
    {
        if( puma_pg.global_buf_len )
            memcpy(szResult,puma_pg.global_buf,puma_pg.global_buf_len);
        else
            szResult[0]='\0';
    }
}

PUMA_FUNC(Bool32) PUMA_SetSpecialProject(uint8_t nSpecialProject)
{

    puma_opt.nSpecialProject = nSpecialProject;
    RSTUFF_RSSetSpecPrj(nSpecialProject);
    RSTR_SetSpecPrj(nSpecialProject);

    return TRUE;
}
//////////////////////////////////////////////////
// Documents with rdoc: the page as rout sees it, with the image as given.
static size_t DibSize(const uchar *dib)
{
    const int32_t *h = (const int32_t *)dib;
    int bits = ((const uint16_t *)dib)[7];
    int32_t used = h[8];
    size_t colours = bits <= 8 ? (used ? used : 1 << bits) : 0;
    size_t stride = ((size_t)h[1] * bits + 31) / 32 * 4;
    return h[0] + 4 * colours + stride * (size_t)std::abs(h[2]);
}

PUMA_FUNC(Bool32) PUMA_XGetDocPage(rdoc::Page *page)
{
    if (!page || !puma_pg.hEdPage) {
        SetReturnCode_puma(IDS_ERR_PARAM);
        return FALSE;
    }
    if (!ROUT_SetImportData(ROUT_HANDLE_PageHandle, puma_pg.hEdPage) ||
        !ROUT_SetImportData(ROUT_BOOL_SecondDictionary,
                            (void *)(intptr_t)(puma_opt.nSecondLanguage == PUMA_LANG_ENGLISH)) ||
        !ROUT_SetImportData(ROUT_PCHAR_BAD_CHAR, &puma_opt.nUnrecogChar) ||
        !ROUT_MakeDocPage(page)) {
        SetReturnCode_puma(ROUT_GetReturnCode());
        return FALSE;
    }
    if (gpInputDIB) {
        page->image.dib.assign(gpInputDIB, gpInputDIB + DibSize(gpInputDIB));
        if (page->imageWidth <= 0 || page->imageHeight <= 0) {
            page->imageWidth = page->image.Width();
            page->imageHeight = page->image.Height();
        }
    }
    return TRUE;
}

PUMA_FUNC(Bool32) PUMA_XGetRecogImage(rdoc::Image *image)
{
    const uint8_t *dib = (const uint8_t *)puma_pg.pRecogDIB;
    if (!image || !dib) {
        SetReturnCode_puma(IDS_ERR_PARAM);
        return FALSE;
    }
    image->dib.assign(dib, dib + DibSize(dib));
    image->jpeg.clear();
    return TRUE;
}

Bool32 SaveDocument(const char *lpOutFileName, int32_t lnFormat)
{
    rdoc::Document doc;
    doc.pages.emplace_back();
    if (!PUMA_XGetDocPage(&doc.pages.back()))
        return FALSE;
    std::string err;
    bool ok = lnFormat == PUMA_TOPDF ? rdoc::WritePdf(doc, lpOutFileName, err)
        : lnFormat == PUMA_TODOCX ? rdoc::WriteDocx(doc, lpOutFileName, err)
        : lnFormat == PUMA_TOTSV ? rdoc::WriteTsv(doc, lpOutFileName, err)
        : lnFormat == PUMA_TOCELLS ? rdoc::WriteCells(doc, lpOutFileName, err)
        : rdoc::WriteLatex(doc, lpOutFileName, err);
    if (!ok)
        SetReturnCode_puma(IDS_ERR_FILEWRITE);
    return ok;
}
