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

#include "internal.h"
#pragma hdrstop

#ifdef _MSC_VER
#include<io.h>
#else
#include <unistd.h>
#endif
#include <sys/stat.h>

#include "std.h"
/*#include <io.h>*/
#include <fcntl.h>
#include "xpath.h"
#include "xfindfil.h"
#ifdef WIN32
   #include "win_mini.h"
#endif

#include "compat_defs.h"

typedef unsigned char uchar;











//////////////////////////////////////////////////////////
// Handling with directories
#ifdef WIN32
#include <direct.h>
#endif






/* Return full path to the directory where the executable currently
 * running is located.
 */

#ifdef WIN32
static char _HomeDirectory[256]={0};
#endif

STD_FUNC( const char* ) stdGetHomeDirectory(void)
{
#ifdef WIN32
   if (_HomeDirectory[0]==0)  // first call
   {
      if (!::GetModuleFileName( NULL, _HomeDirectory, sizeof(_HomeDirectory)))
      {
         CONSOLE("STD: GetModuleFileName failed");
      };
      char* p=strrchr(_HomeDirectory, '\\');
      if (p)
         *p=0;
   };
   return _HomeDirectory;
#else
   //   RETFALSE;   // to be implemented
   return "."; // FIXME, read from /proc/self/exe or something like that.
#endif
}








/*#include "WinReg.h"
#include "Windows.h"*/
#include "xpath.h"

#if WIN32

Bool32 stdNetPathFromLocal(char* pszNetPath,int32_t nNetPathSize,const char* pszLocalPath)
{
    if(strlen(pszLocalPath)>=2 && !strncmp(pszLocalPath,"\\\\",2))
	{
		strcpy(pszNetPath,pszLocalPath);
		return TRUE;
	}
    pszNetPath[0]=0;
    char szDrv[128]={0};
    XPath xpLocPath(pszLocalPath);
    xpLocPath.Split(szDrv, NULL, NULL);
    if(strlen(szDrv)!=2 || szDrv[1]!=':')
    {
       // VVA
       XPath xpLocalDir;
       xpLocalDir=stdGetHomeDirectory();
       xpLocalDir.CheckSlash();
       xpLocalDir+=pszLocalPath;
       xpLocPath=xpLocalDir;
       return stdNetPathFromLocal(pszNetPath,nNetPathSize,xpLocPath.buf);
    }
    uint32_t nDrvType=GetDriveType(szDrv);
    szDrv[0]=(char)stdUpperAscii((char)szDrv[0]);
    XPath xpPathWoDrv(pszLocalPath);
    xpPathWoDrv.EraseDrive();
 uchar szValData[256]={0}; uint32_t nDataLen=sizeof(szValData);
    if(nDrvType==DRIVE_FIXED)
    {
        char szComputer[128]={0}; ulong nSize=sizeof(szComputer);
        ::GetComputerName(szComputer,&nSize);
        sprintf((char*)szValData,"//%s/%c",szComputer,szDrv[0]);
    }
    else
    {
        char szKeyPath[256]={0};
        sprintf(szKeyPath,"%s\\%c","Network\\Persistent",szDrv[0]);
        HKEY hkThisDrive;
        if(0!=ERROR_SUCCESS)
            return FALSE;
        if(0!=ERROR_SUCCESS)
            return FALSE;
    }
    sprintf(pszNetPath,"%s%s",szValData,xpPathWoDrv.buf);
    return TRUE;
}

#endif /* WIN32 */
