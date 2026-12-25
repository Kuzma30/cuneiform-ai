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

#include <map>
#include <string>
#include <fstream>
#include <algorithm>

#include "internal.h"
#pragma hdrstop

/*#include <windows.h>*/
#include "wmb.h"
#include "std.h"

#include "compat_defs.h"



#include "resource.h"

#pragma warning(disable:4786)
using namespace std;


const char szDlgRptSecBr[]="[Dialog Rpt]";
const char szDlgRptSec[]="Dialog Rpt";






#define MB_STYLE( flags ) (flags & 0x0000000f)
#define MB_ICON( flags ) (flags & 0x000000f0)

#define RPD_ENWND_OK            0x00000001
#define RPD_ENWND_CANCEL  0x00000002
#define RPD_ENWND_ABORT    0x00000004
#define RPD_ENWND_RETRY     0x00000008
#define RPD_ENWND_IGNORE  0x00000010
#define RPD_ENWND_YES          0x00000020
#define RPD_ENWND_NO            0x00000040

#define RPD_EDT_WD_ICON         222
#define RPD_EDT_WD_NOICON    264
#define RPD_BUTTON_TOP           42
#define RPD_BUTTON_HGT           14
#define RPD_BUTTON1_WD           76
#define RPD_BUTTON1_LFT          194
#define RPD_BUTTON2_WD           55
#define RPD_BUTTON21_LFT        157
#define RPD_BUTTON22_LFT        216
#define RPD_BUTTON3_WD           46
#define RPD_BUTTON31_LFT        125
#define RPD_BUTTON32_LFT        175
#define RPD_BUTTON33_LFT        225

#define RPD_ENWND_CANCEL  0x00000002
#define RPD_ENWND_ABORT    0x00000004
#define RPD_ENWND_RETRY     0x00000008
#define RPD_ENWND_IGNORE  0x00000010
#define RPD_ENWND_YES          0x00000020
#define RPD_ENWND_NO            0x00000040

#define RPD_DLG_DU_WIDTH       278
#define RPD_DLG_DU_HEIGHT     63




typedef struct tagDlgProcParms
{
    int32_t nFlags;
    const char* pszTitle;
    const char* pszMessageText;
	Bool32 bNoRepeat;
} TDlgProcParms;

#if 0
static int32_t bNoRepeat=-1;
static HICON hIcon=NULL;
static Bool WINAPI DialogProc( HWND hwndDlg,uint uMsg,WPARAM wParam,LPARAM lParam)
{
    float fXScale=1,fYScale=1;
    GetDlgUnitsScale(fXScale,fYScale,hwndDlg);
    HWND hWnds[10]={0};
    TDlgProcParms* pParm;
	HWND hChk=NULL;
	HDC hDC=NULL;
	switch (uMsg)
	{
    case WM_INITDIALOG:
        pParm=(TDlgProcParms*)lParam;
        //set texts
        ::SetWindowText(hwndDlg,pParm->pszTitle);
        ::SetWindowText(::GetDlgItem(hwndDlg,IDC_RDLG_MSGTEXT),pParm->pszMessageText);
        //enable/disable specific buttons
        switch (MB_STYLE(pParm->nFlags))
        {
        case MB_OK:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_OK);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_OK);
            SetRptDlgButtonsPlacement(hwndDlg,1,hWnds);
            break;
        case MB_OKCANCEL:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_OK | RPD_ENWND_CANCEL);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_OK);
            hWnds[1]=::GetDlgItem(hwndDlg,ID_CANCEL);
            SetRptDlgButtonsPlacement(hwndDlg,2,hWnds);
            break;
        case MB_ABORTRETRYIGNORE:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_ABORT | RPD_ENWND_RETRY | RPD_ENWND_IGNORE);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_ABORT);
            hWnds[1]=::GetDlgItem(hwndDlg,ID_RETRY);
            hWnds[2]=::GetDlgItem(hwndDlg,ID_IGNORE);
            SetRptDlgButtonsPlacement(hwndDlg,3,hWnds);
            break;
        case MB_YESNOCANCEL:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_YES | RPD_ENWND_NO | RPD_ENWND_CANCEL);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_YES);
            hWnds[1]=::GetDlgItem(hwndDlg,ID_NO);
            hWnds[2]=::GetDlgItem(hwndDlg,ID_CANCEL);
            SetRptDlgButtonsPlacement(hwndDlg,3,hWnds);
            break;
        case MB_YESNO:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_YES | RPD_ENWND_NO);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_YES);
            hWnds[1]=::GetDlgItem(hwndDlg,ID_NO);
            SetRptDlgButtonsPlacement(hwndDlg,2,hWnds);
            break;
        case MB_RETRYCANCEL:
            EnableRptDlgWindows(hwndDlg,RPD_ENWND_RETRY | RPD_ENWND_CANCEL);
            hWnds[0]=::GetDlgItem(hwndDlg,ID_RETRY);
            hWnds[1]=::GetDlgItem(hwndDlg,ID_CANCEL);
            SetRptDlgButtonsPlacement(hwndDlg,2,hWnds);
            break;
        }
		switch (MB_ICON(pParm->nFlags))
        {
			case 0: //no icon
				hIcon=NULL; break;
			case MB_ICONHAND:
				hIcon=LoadIcon(NULL,IDI_ERROR); break;
			case MB_ICONQUESTION:
				hIcon=LoadIcon(NULL,IDI_QUESTION); break;
			case MB_ICONEXCLAMATION:
				hIcon=LoadIcon(NULL,IDI_EXCLAMATION); break;
			case MB_ICONASTERISK:
				hIcon=LoadIcon(NULL,IDI_ASTERISK); break;
		}
		if(hIcon)
			::MoveWindow(GetDlgItem(hwndDlg,IDC_RDLG_MSGTEXT),23*fXScale,12*fYScale,244*fXScale,22*fYScale,TRUE);
		else
			::MoveWindow(GetDlgItem(hwndDlg,IDC_RDLG_MSGTEXT),7*fXScale,12*fYScale,260*fXScale,22*fYScale,TRUE);
        break;
    case WM_COMMAND:
		switch (LOWORD(wParam))
		{
        case ID_OK:
			EndDialog(hwndDlg, IDOK); break;
		case ID_CANCEL:	case IDCANCEL:
			EndDialog(hwndDlg, IDCANCEL); break;
        case ID_ABORT:
			EndDialog(hwndDlg, IDABORT); break;
        case ID_RETRY:
			EndDialog(hwndDlg, IDRETRY); break;
        case ID_IGNORE:
			EndDialog(hwndDlg, IDIGNORE); break;
        case ID_YES:
			EndDialog(hwndDlg, IDYES); break;
        case ID_NO:
			EndDialog(hwndDlg, IDNO); break;
		}
		hChk=::GetDlgItem(hwndDlg,IDC_RDLG_CHK_REPEAT);
		if(hChk)
			bNoRepeat=(Bool)::SendMessage(hChk, BM_GETCHECK, 0, 0);
		break;
    case WM_PAINT:
		{
			if(hIcon)
			{
				hDC=::GetDC(hwndDlg);
				if(hDC)
				{
					::DrawIcon(hDC,7*fXScale,16*fYScale,hIcon);
					::ReleaseDC(hwndDlg,hDC);
				}
			}
		}
	}

	return FALSE;
}
#endif


