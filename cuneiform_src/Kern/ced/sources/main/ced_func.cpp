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

#include <string.h>
#include "stdafx.h"

#include "ced_struct.h"
#include "cedint.h"
#include "resource.h"
//#include "cfio.h"
//#include "edfile.h"
//#include "edext.h"
//#include "ced_struct.h"

//First of all, we define all .dib as metafiles since word does not know about .dib
thread_local static int		font,kegl,lang;
thread_local static int foregroundColor,backgroundColor,fontNum;

void NewFormattedFDD(const fragm_disk_descr* pt);
//void NewFormattedFD(const fragm_disk* pt);




//Put non-recognized codes to the corresponding field of extData








#ifdef _DEBUG
void PrintPara(FILE *stream,Handle para);
void CED_ShowTree(char * name, CED_page hEdPage)
{
//	CEDPage * page=(CEDPage *)hEdPage;
	Bool32 inFrm=FALSE, inTbl=FALSE;
	Handle frm;
	Handle tblRow;
	unsigned int tblRowNum=0,tblCellNum=0;
	FILE *stream = fopen( name, "w" );
	fprintf(stream,"Page,dpi=%i,imName=%s,\ntw.x=%i,tw.y=%i,sz.x=%i,sz.y=%i,turn=%i,char=%c\n",
		CED_GetPageDpi(hEdPage).cx,CED_GetPageImageName(hEdPage),CED_GetPageSize(hEdPage).cx,
		CED_GetPageSize(hEdPage).cy,CED_GetPageImageSize(hEdPage).cx,
		CED_GetPageImageSize(hEdPage).cy,CED_GetPageTurn(hEdPage),CED_GetPageUnrecogChar(hEdPage));
	fprintf(stream,"\nTable of pictures:\nTotal pictures:%d",CED_GetNumOfPics(hEdPage));
	for (unsigned int p=0;p<CED_GetNumOfPics(hEdPage);p++)
	{
		int pictNumber, pictAlign , type,length;
		EDSIZE pictSize, pictGoal;
		CED_GetPicture(hEdPage,p, &pictNumber, &pictSize, &pictGoal, &pictAlign , &type, 0, &length);
		fprintf(stream,"\npictNumber=%d, type=%d, length=%d, pictSize.x=%d, pictSize.y=%d,\npictGoal.x=%d, pictGoal.y=%d, pictAlign=%d\n",
			pictNumber, type, length, pictSize.cx,pictSize.cy, pictGoal.cx,pictGoal.cy, pictAlign);
	}

	for (unsigned int i=0;i<CED_GetCountSection(hEdPage);i++)
	{
		Handle sect=CED_GetSection(hEdPage,i);
		fprintf(stream,"\nSection %i,borders:l=%i,r=%i,t=%i,b=%i\n",i,
			CED_GetSectionBorder(sect).left,CED_GetSectionBorder(sect).right,
			CED_GetSectionBorder(sect).top,CED_GetSectionBorder(sect).bottom);
		fprintf(stream,"\ncolumns:");
		for (unsigned int c=0;c<CED_GetNumSnakeCols(sect);c++)
			fprintf(stream,"\ncolumn %i,wd=%i,sp=%i",c,
					CED_GetSnakeColumnWidth(sect,c),CED_GetSnakeColumnSpacing(sect,c));

		for (unsigned int j=0;j<CED_GetCountColumn(sect);j++)
		{
			Handle col=CED_GetColumn(sect,j);
			if (!col)
			{
				printf("Internal error in CED_GetColumn");
				continue;
			}
			fprintf(stream,"\nNewCol");
			Handle para=CED_GetFirstObject(col);
			while (para)
			{
				if (!CED_IsParagraph(para))
				{
					if (CED_IsTable(para))
					{
						fprintf(stream,"\nHere goes a table!!!!!!!!!!!!!!!!!!!!!!\n");
						for (tblRowNum=0;tblRowNum<CED_GetCountRow(para);tblRowNum++)
						{
							tblRow=CED_GetTableRow(para,tblRowNum);
							int left,heig,lb,rb,tb,bb,gp,pos;
							CED_GetTableRowParams(tblRow,&left,&heig,&lb,0,&rb,0,&tb,0,&bb,0,&gp,&pos,0);
							fprintf(stream,"\nRow: left=%d,heig=%d,lb=%d,rb=%d,tb=%d,bb=%d,gp=%d,pos=%d",left,heig,lb,rb,tb,bb,gp,pos);
							for (tblCellNum=0;tblCellNum<CED_GetCountCell(tblRow);tblCellNum++)
							{
								Handle hPara=CED_GetCell(tblRow,tblCellNum);
								int cx,mg,va;
								CED_GetCellParams(hPara,&cx,&mg,&va,0,0,0,0,0,0,0,0,0,0,0);
								int flag=CED_GetCellFlag(hPara);
								char ss[100];
								ss[0]=0;
								if (flag&ED_TDIR_UP)
									strcpy(ss,",ED_TDIR_UP");
								if (flag&ED_TDIR_DOWN)
									strcpy(ss,",ED_TDIR_DOWN");
								fprintf(stream,"\nCellX:%d,mrg:%d,vAlign:%d%s",cx,mg,va,ss);
								Handle para1=CED_GetFirstObject(hPara);
								while (para1)
								{
									PrintPara(stream,para1);
									para1=CED_GetNextObject(para1);
								}
								fprintf(stream,"\nHere is end of cell--------------------");
							}
							fprintf(stream,"\nHere is end of row========================");
						}
						fprintf(stream,"\nHere is end of table!!!!!!!!!!!!!!!!!!!!\n");
						para=CED_GetNextObject(para);
					}
					else
						if (CED_IsFrame(para))
						{
							inFrm=TRUE;
							frm=para;
							EDBOX bx=CED_GetFrameRect(para);
							fprintf(stream,"\nHere is a frame,x=%d,y=%d,w=%d,h=%d,pos=%x,dx=%d,dy=%d!!!!!!!!!\n",bx.x,bx.y,bx.w,bx.h,CED_GetFramePosition(para),CED_GetFrameDxfrtextx(para),CED_GetFrameDxfrtexty(para));
							para=CED_GetFirstObject(frm);
						}
				}
				else
				{
					PrintPara(stream,para);
					para=CED_GetNextObject(para);
				}
				if (!para&&inFrm)
				{
					para=CED_GetNextObject(frm);
					inFrm=FALSE;
					fprintf(stream,"Here is end of frame!!!!!!!!!!!!!!!!!!!!\n");
				}
			}
		}
	}
	fclose( stream );
}

void PrintPara(FILE *stream,Handle para)
{
				fprintf(stream,"\nparagraph,alig=%i,FInd=%d,LInd=%i,RInd=%d",
					CED_GetAlignment(para),CED_GetIndent(para).top,CED_GetIndent(para).left,CED_GetIndent(para).right);
				fprintf(stream,",usNum=%i,sb=%i,sa=%i\n",CED_GetUserNumber(para),CED_GetInterval(para).cx,CED_GetInterval(para).cy);
				for (unsigned l=0;l<CED_GetCountLine(para);l++)
				{
					Handle line=CED_GetLine(para,l);
					for (unsigned c=0;c<CED_GetCountChar(line);c++)
					{
						Handle chr=CED_GetChar(line,c);
						if (!CED_IsPicture(chr))
							fprintf(stream,"%c",CED_GetAlternatives(chr)[0].alternative);
						else
							fprintf(stream,"\\pict%d\\",CED_GetCharFontNum(chr)-ED_PICT_BASE);
					}
					fprintf(stream,"\n");
				}

}
#endif

Bool32 WriteRemark(HANDLE hFile,int type, int object);
Bool32 WriteExtCode(HANDLE hFile,int Ecode, void* object, int lenOfObj, int etraLen=0);
Bool32 WriteFontTable(HANDLE hFile, CEDPage *page);
Bool32 WriteTiffDescr(HANDLE hFile, CEDPage* page);
Bool32 WritePictTable(HANDLE hFile, CEDPage* page);
Bool32 WritePara(HANDLE hFile,CEDParagraph* hPara);

//Write header of the file, tables of fonts and pictures, parameters of the page
static Bool32 WriteHeader(HANDLE hFile, CEDPage *page)
{
	//Write header
	fragm_disk_descr fdd;
	pageDescr pd; memset(&pd,0,sizeof(pd));  /* no stack garbage in the file */
	sheet_disk_descr sdd; memset(&sdd,0,sizeof(sdd));  /* no stack garbage in the file */
	sdd.code=SS_SHEET_DESCR;
	sdd.quant_fragm=1;
	sdd.sheet_numb=page->pageNumber;
	sdd.descr_lth=sizeof(sdd)+sizeof(fragm_disk_descr);
	sdd.resolution=(uint16_t)page->dpi.cx;
	sdd.incline=page->turn;
	sdd.version=2000;
	if (!CFIO_WriteToFile(hFile,(pchar)&sdd,sizeof(sdd))) return FALSE;
	memset((void*)&fdd,0,sizeof(fdd));
	fdd.code=SS_FRAGMENT;
	if (!CFIO_WriteToFile(hFile,(pchar)&fdd,sizeof(fdd))) return FALSE;
	//Write text description of version
	if (!WriteExtCode(hFile,EDEXT_VERSION,(void*)"CuneiForm2000 file format",strlen("CuneiForm2000 file format")+1)) return FALSE;
	//Write table of fonts
	if (!WriteFontTable(hFile,page)) return FALSE;
	//Write the boundaries of the page
	pd.paperw=page->pageSizeInTwips.cx;
	pd.paperh=page->pageSizeInTwips.cy;
	pd.margt=page->pageBordersInTwips.top;
	pd.margl=page->pageBordersInTwips.left;
	pd.margb=page->pageBordersInTwips.bottom;
	pd.margr=page->pageBordersInTwips.right;
	pd.resizeToFit=uchar(page->resizeToFit);
	pd.recogLang=page->recogLang;
	if (!WriteExtCode(hFile,EDEXT_BORDERS, &pd,sizeof(pd))) return FALSE;
	//Write parameters of .tif
	if (!WriteTiffDescr(hFile,page)) return FALSE;
	//Write all available pictures
	if (!WritePictTable(hFile, page)) return FALSE;
	return TRUE;
}

//Write paragraph, or beginning or end of a table, row, cell, frame or column
static Bool32 WriteObject(HANDLE hFile, CEDParagraph *hPara, Bool32 *firstCol)
{
	rowParam	rp; memset(&rp,0,sizeof(rp));  /* no stack garbage in the file */
	edRowDescr *rd;
	cellParam	cp; memset(&cp,0,sizeof(cp));  /* no stack garbage in the file */
	edCellDescr *cd;
	edFrameDescr *fd;
	frameParam	fp; memset(&fp,0,sizeof(fp));  /* no stack garbage in the file */
	switch (hPara->type)
	{
	default:
		if (!WritePara(hFile,hPara)) return FALSE;
		break;
	case TAB_BEGIN:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_NEW_TAB_BEG)) return FALSE;
		break;
	case TAB_ROW_BEGIN:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_NEW_ROW_BEG)) return FALSE;
		rd=hPara->Descr<edRowDescr>();
		rp.topBrdrType=rd->topBrdrType;
		rp.topBrdrWidth=rd->topBrdrWidth;
		rp.bottomBrdrType=rd->bottomBrdrType;
		rp.bottomBrdrWidth=rd->bottomBrdrWidth;
		rp.leftBrdrType=rd->leftBrdrType;
		rp.leftBrdrWidth=rd->leftBrdrWidth;
		rp.rightBrdrType=rd->rightBrdrType;
		rp.rightBrdrWidth=rd->rightBrdrWidth;
		rp.gaph=rd->gaph;
		rp.header=uchar(rd->header);
 				rp.left=rd->header;
		rp.position=rd->position;
		rp.rowHeight=rd->rowHeight;
		rp.left=rd->left;

		if (!WriteExtCode(hFile,EDEXT_TABLE_ROW,&rp,sizeof(rp))) return FALSE;
		break;

	case TAB_CELL_BEGIN:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_NEW_CELL_BEG)) return FALSE;
		cd=hPara->Descr<edCellDescr>();
		cp.topBrdrType=cd->topBrdrType;
		cp.topBrdrWidth=cd->topBrdrWidth;
		cp.bottomBrdrType=cd->bottomBrdrType;
		cp.bottomBrdrWidth=cd->bottomBrdrWidth;
		cp.leftBrdrType=cd->leftBrdrType;
		cp.leftBrdrWidth=cd->leftBrdrWidth;
		cp.rightBrdrType=cd->rightBrdrType;
		cp.rightBrdrWidth=cd->rightBrdrWidth;
		cp.cellX=cd->cellX;
		cp.color=cd->color;
		cp.shading=cd->shading;
		cp.merging=cd->merging;
		cp.vertTextAlign=cd->vertTextAlign;
		cp.flag=cd->flag;
		memcpy(&(cp.layout),&(cd->layout),sizeof(edBox));
		if (!WriteExtCode(hFile,EDEXT_TABLE_CELL,&cp,sizeof(cp))) return FALSE;
		break;

	case TAB_END:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_NEW_TAB_END)) return FALSE;
		break;

	case FRAME_BEGIN:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_FRAME_BEG)) return FALSE;
		fd=hPara->Descr<edFrameDescr>();
		fp.posx=fd->rec.x;
		fp.posy=fd->rec.y;
		fp.absw=fd->rec.w;
		fp.absh=fd->rec.h;
		fp.borderSpace=fd->borderSpace;
		fp.dxfrtextx=fd->dxfrtextx;
		fp.dxfrtexty=fd->dxfrtexty;
		fp.position=fd->position;
		fp.flag=fd->flag;
		if (!WriteExtCode(hFile,EDEXT_FRAME,&fp,sizeof(fp),0)) return FALSE;
		break;

	case FRAME_END:
		if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_FRAME_END)) return FALSE;
		break;

	case COLUMN_BEGIN:
		if(!*firstCol)
			if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_NEW_COL)) return FALSE;
		*firstCol=FALSE;
		break;
	case LAST_IN_COLUMN:
		break;
	}
	return TRUE;
}

//Write description of the section and its paragraphs
static Bool32 WriteSection(HANDLE hFile, CEDSection *sect, int sec)
{
	int i;
	sectParams1	sp; memset(&sp,0,sizeof(sp));  /* no stack garbage in the file */
	sp.bottomMargin=sect->borders.bottom;
	sp.topMargin=sect->borders.top;
	sp.leftMargin=sect->borders.left;
	sp.rightMargin=sect->borders.right;
	sp.columns=sect->numberOfColumns;
	sp.colInterval=sect->colInterval;
	sp.numSnakeCols=sect->numSnakeCols;
	if (!WriteExtCode(hFile,EDEXT_SECTION,&sp,sizeof(sp),sizeof(sectParams2)+sect->numSnakeCols*8)) return FALSE;
	for (i=0;i<sect->numSnakeCols;i++)
		if (!CFIO_WriteToFile(hFile,(pchar)&(sect->colInfo[i].width),4)) return FALSE;
	for (i=0;i<sect->numSnakeCols;i++)
		if (!CFIO_WriteToFile(hFile,(pchar)&(sect->colInfo[i].space),4)) return FALSE;
	sectParams2	sp2; memset(&sp2,0,sizeof(sp2));  /* no stack garbage in the file */
	sp2.footerY=sect->footerY;
	sp2.headerY=sect->headerY;
	sp2.width=sect->width;
	sp2.height=sect->height;
	sp2.orientation=sect->orientation;
	sp2.sectionBreak=sect->sectionBreak;
	sp2.lineBetCol=sect->lineBetCol;
	if (!CFIO_WriteToFile(hFile,(pchar)&sp2,sizeof(sp2))) return FALSE;
	if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_MCOL_BEG)) return FALSE;
	if (!WriteRemark(hFile,SSR_FRAG_PNUM,MIN(sect->numberOfColumns,1))) return FALSE;
	//Write headers of paragraphs in rows
	Bool32 firstCol=TRUE;//In order for it not to write NEW_COL in the beginning of first column
	CEDParagraph* hPara=sect->paragraphs;
	while (hPara&&hPara->parentNumber==sec)
	{
		if (!WriteObject(hFile,hPara,&firstCol)) return FALSE;
		hPara=hPara->next;
	}
	if (!WriteRemark(hFile,SSR_FRAG_TYPE,TP_MCOL_END)) return FALSE;
	return TRUE;
}

//Write font, colors and language, which the text begins with
static Bool32 WriteFirstFont(HANDLE hFile, CEDChar *tmpChr)
{
	if (!tmpChr)
	{
		font=kegl=0;
		return TRUE;
	}
	font_kegl fk; memset(&fk,0,sizeof(fk));  /* no stack garbage in the file */
	fk.code=SS_FONT_KEGL;
	font=fk.new_font=tmpChr->fontAttribs;
	kegl=fk.new_kegl=tmpChr->fontHeight;
	if (!CFIO_WriteToFile(hFile,(pchar)&fk,sizeof(fk))) return FALSE;
	charParams	chp; memset(&chp,0,sizeof(chp));  /* no stack garbage in the file */
	chp.fontNumber=fontNum=tmpChr->fontNum;
	chp.foregroundColor=foregroundColor=tmpChr->foregroundColor;
	chp.backgroundColor=backgroundColor=tmpChr->backgroundColor;
	if (!WriteExtCode(hFile,EDEXT_CHAR,&chp,sizeof(chp))) return FALSE;
	EdTagLanguage fl; memset(&fl,0,sizeof(fl));  /* no stack garbage in the file */
	fl.code=SS_LANGUAGE;
	fl.language=lang=tmpChr->fontLang;
	if (!CFIO_WriteToFile(hFile,(pchar)&fl,sizeof(fl))) return FALSE;
	return TRUE;
}

//Write symbol and what has changed since the previous one
static Bool32 WriteChar(HANDLE hFile, CEDChar *chr)
{
	bit_map_ref bmr; memset(&bmr,0,sizeof(bmr));  /* no stack garbage in the file */
	bmr.code=SS_BITMAP_REF;
	bmr.col=(uint16_t)chr->layout.left;
	bmr.row=(uint16_t)chr->layout.top;
	bmr.height=(uint16_t)(chr->layout.bottom-chr->layout.top);
	bmr.width=uint16_t(chr->layout.right-chr->layout.left);
	if (!CFIO_WriteToFile(hFile,(pchar)(&bmr),sizeof(bmr))) return FALSE;
	if(chr->fontHeight!=kegl||chr->fontAttribs!=font)
	{
		font_kegl fk; memset(&fk,0,sizeof(fk));  /* no stack garbage in the file */
		fk.code=SS_FONT_KEGL;
		font=fk.new_font=chr->fontAttribs;
		kegl=fk.new_kegl=chr->fontHeight;
		if (!CFIO_WriteToFile(hFile,(pchar)&fk,sizeof(fk))) return FALSE;
	}
	if(chr->fontNum!=fontNum||chr->foregroundColor!=foregroundColor||chr->backgroundColor!=backgroundColor)
	{
		charParams	chp; memset(&chp,0,sizeof(chp));  /* no stack garbage in the file */
		chp.fontNumber=fontNum=chr->fontNum;
		chp.foregroundColor=foregroundColor=chr->foregroundColor;
		chp.backgroundColor=backgroundColor=chr->backgroundColor;
		if (!WriteExtCode(hFile,EDEXT_CHAR,&chp,sizeof(chp))) return FALSE;
	}
	if(chr->fontLang!=lang)
	{
		EdTagLanguage fl; memset(&fl,0,sizeof(fl));  /* no stack garbage in the file */
		fl.code=SS_LANGUAGE;
		fl.language=lang=chr->fontLang;
		if (!CFIO_WriteToFile(hFile,(pchar)&fl,sizeof(fl))) return FALSE;
	}
	if (!chr->alternatives.empty())
	{
		if (!CFIO_WriteToFile(hFile,(pchar)chr->alternatives.data(),chr->alternatives.size()*sizeof(letterEx))) return FALSE;
	}
	else
	{
		letterEx l; memset(&l,0,sizeof(l));  /* no stack garbage in the file */
		l.alternative=' ';
		l.probability=254;
		if (!CFIO_WriteToFile(hFile,(pchar)&l,sizeof(letterEx))) return FALSE;
	}
	return TRUE;
}

//Write line
static Bool32 WriteLine(HANDLE hFile, CEDLine *line)
{
	if (!WriteRemark(hFile,SSR_LINE_FN,line->parentNumber)) return FALSE;
	if(line->SetCurChar(0))
	{
		CEDChar *chr=line->GetCurChar();
		do
		{
			line->SetCurChar(chr);
			if (!WriteChar(hFile,chr)) return FALSE;
			chr=line->NextChar(FALSE);
		}while(chr);
	}
	if (line->hardBreak||line->defChrFontHeight>0)
	{
		line_beg lb; memset(&lb,0,sizeof(lb));  /* no stack garbage in the file */
		lb.code=SS_LINE_BEG;
		lb.base_line=!line->hardBreak;
		lb.height=line->defChrFontHeight;
		if (!CFIO_WriteToFile(hFile,(pchar)&lb,sizeof(line_beg))) return FALSE;
	}
	return TRUE;
}

static Bool32 WritePage(HANDLE hFile, CEDPage *page)
{
	if (!WriteHeader(hFile,page)) return FALSE;
	//Write descriptions of sections and paragraphs.
	for (int sec=0;sec<page->GetNumberOfSections();sec++)
		if (!WriteSection(hFile,page->GetSection(sec),sec)) return FALSE;
	if (!WriteRemark(hFile,SSR_FRAG_END,0)) return FALSE;
	//Write the file itself
	if (!WriteFirstFont(hFile,page->GetChar(0))) return FALSE;
	for (CEDLine *line=page->GetLine(0);line;line=line->next)
		if (!WriteLine(hFile,line)) return FALSE;
	return TRUE;
}

Bool32	CED_FormattedWrite(char * fileName, CEDPage *page)
{
	HANDLE hFile=CFIO_OpenFreeFile(0, (pchar)fileName,OSF_CREATE|OSF_BINARY|OSF_WRITE);
	if (!hFile)
	{
		SetReturnCode_ced(CFIO_GetReturnCode());
		return FALSE;
	}

	Bool32 ret=WritePage(hFile,page);
	SetReturnCode_ced(ret?IDS_ERR_NO:CFIO_GetReturnCode());
	CFIO_CloseFreeFile(hFile,CSF_SAVEDISK);
	return ret;
}

Bool32 WriteFontTable(HANDLE hFile, CEDPage* page)
{
	char* ch=0;
	//define the sum of lengths of all names of fonts
	int len=0;
	int q;
	if (!page->FontCount())
		return TRUE;
	for (q=0;q<page->FontCount();q++)
	{
		page->GetFont(q,0,0,0,&ch);
		if (ch)
			len+=strlen(ch)+1;
	}
	if (!WriteExtCode(hFile,EDEXT_FONTS,0,0,len+sizeof(fontDiscr)*page->FontCount())) return FALSE;

	fontDiscr fond; memset(&fond,0,sizeof(fond));  /* no stack garbage in the file */
	for (q=0;q<page->FontCount();q++)
	{
		page->GetFont(q,&(fond.fontNumber),&(fond.fontPitchAndFamily),
			&(fond.fontCharset),&ch);
		fond.size=strlen(ch)+1+sizeof(fontDiscr);
		//write info about font
		if (!CFIO_WriteToFile(hFile,(pchar)&fond,sizeof(fontDiscr))) return FALSE;
		//write font's name
		if (!CFIO_WriteToFile(hFile,(pchar)ch,strlen(ch)+1)) return FALSE;
	}
	return TRUE;
}

Bool32 WriteTiffDescr(HANDLE hFile, CEDPage* page)
{
	originalImageDesc fond; memset(&fond,0,sizeof(fond));  /* no stack garbage in the file */
	fond.height=page->sizeOfImage.cy;
	fond.width=page->sizeOfImage.cx;
	fond.pageNum=page->pageNumber;
	fond.inclune=page->turn;
	fond.resolutionX=(uint16_t)page->dpi.cx;
	fond.resolutionY=(uint16_t)page->dpi.cy;
	fond.unrecogSymbol=page->unrecogChar;
	if (!WriteExtCode(hFile,EDEXT_TIFF_DESC,&fond,sizeof(fond),page->imageName.size()+1)) return FALSE;
	if (!CFIO_WriteToFile(hFile,(pchar)page->imageName.c_str(),page->imageName.size()+1)) return FALSE;
	return TRUE;
}

Bool32 WritePictTable(HANDLE hFile, CEDPage* page)
{
	//define sum of lengths of all pictures
	int len=0;
	int q;
	if (!page->PictCount())
		return TRUE;
	for (q=0;q<page->PictCount();q++)
	{
		len+=page->picsTable[q].len();
	}
	if (!WriteExtCode(hFile,EDEXT_PICS,0,0,len+sizeof(pictDescr)*page->PictCount())) return FALSE;

	pictDescr picd; memset(&picd,0,sizeof(picd));  /* no stack garbage in the file */
	for (q=0;q<page->PictCount();q++)
	{
		picd.pictAlign=page->picsTable[q].pictAlign;
		picd.pictGoal.cx=page->picsTable[q].pictGoal.cx;
		picd.pictGoal.cy=page->picsTable[q].pictGoal.cy;
		picd.pictNumber=page->picsTable[q].pictNumber;
		picd.pictSize.cx=page->picsTable[q].pictSize.cx;
		picd.pictSize.cy=page->picsTable[q].pictSize.cy;
		picd.len=page->picsTable[q].len();
		picd.type=page->picsTable[q].type;
		picd.size=page->picsTable[q].len()+sizeof(picd);
		//write picture info.
		if (!CFIO_WriteToFile(hFile,(pchar)&picd,sizeof(picd))) return FALSE;
		//write picture
		if (!CFIO_WriteToFile(hFile,(pchar)page->picsTable[q].data.data(),page->picsTable[q].len())) return FALSE;
	}
	return TRUE;
}

Bool32 WritePara(HANDLE hFile,CEDParagraph* hPara)
{
	paraParams	pard; memset(&pard,0,sizeof(pard));  /* no stack garbage in the file */
	if (!WriteRemark(hFile,SSR_FRAG_TYPE,hPara->alignment)) return FALSE;
	pard.color=hPara->color;
	pard.spaceBefore=hPara->interval.cx;
	pard.spaceAfter=hPara->interval.cy;
	pard.alignment=hPara->alignment;
	pard.firstIndent=hPara->indent.top;
	pard.leftIndent=hPara->indent.left;
	pard.rightIndent=hPara->indent.right;
	pard.keep=hPara->keep;
	pard.shading=hPara->shading;
	pard.spaceBetweenLines=hPara->spaceBetweenLines;
	pard.spcBtwLnsMult=hPara->spcBtwLnsMult;
	pard.userNum=hPara->userNumber;
	pard.topBrdrType=hPara->topBrdrType;
	pard.topBrdrWidth=hPara->topBrdrWidth;
	pard.bottomBrdrType=hPara->bottomBrdrType;
	pard.bottomBrdrWidth=hPara->bottomBrdrWidth;
	pard.leftBrdrType=hPara->leftBrdrType;
	pard.leftBrdrWidth=hPara->leftBrdrWidth;
	pard.rightBrdrType=hPara->rightBrdrType;
	pard.rightBrdrWidth=hPara->rightBrdrWidth;
	pard.brdrBtw=hPara->brdrBtw;
	if (!WriteExtCode(hFile,EDEXT_PARAGRAPH,&pard,sizeof(pard))) return FALSE;
	return TRUE;
}

//write lenOfObj+extraLen to the field corresponding to length
Bool32 WriteExtCode(HANDLE hFile,int Ecode, void* object, int lenOfObj, int extraLen)
{
	if (!(Ecode&0x8000))
	{
		edExtention ext; memset(&ext,0,sizeof(ext));  /* no stack garbage in the file */
		ext.code=SS_EXTENTION;
		ext.Ecode=Ecode;
		ext.length=lenOfObj+extraLen+sizeof(ext);
		if (!CFIO_WriteToFile(hFile,(pchar)&ext,sizeof(ext))) return FALSE;
	}
	else
	{
		edExtentionNew ext; memset(&ext,0,sizeof(ext));  /* no stack garbage in the file */
		ext.code=SS_EXTENTION;
		ext.Ecode=Ecode;
		ext.length=lenOfObj+extraLen+sizeof(ext);
		if (!CFIO_WriteToFile(hFile,(pchar)&ext,sizeof(ext))) return FALSE;
	}
		if (lenOfObj)
			if (!CFIO_WriteToFile(hFile,(pchar)object,lenOfObj)) return FALSE;
	return TRUE;
}

Bool32 WriteRemark(HANDLE hFile,int type, int object)
{
	text_ref tr; memset(&tr,0,sizeof(tr));  /* no stack garbage in the file */
	tr.code=SS_REMARK;
	tr.type=type;
	tr.object=object;
	if (!CFIO_WriteToFile(hFile,(pchar)&tr,sizeof(tr))) return FALSE;
	return TRUE;
}



