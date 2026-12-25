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

#include "rneg.h"
#include "recnegmain.h"
#include "compat_defs.h"
/*----------------------------------------------------------------------------*/

//Настройки

extern int inf_neg_h;
extern int inf_neg_w;
extern double neg_cut_black;
extern double neg_cut_white;
extern double neg_cut_str;
extern int min_let_h;
extern int min_let_w;
extern int inf_betw_str_h;
extern int sup_square;
/*----------------------------------------------------------------------------*/
//Параметры

extern int	DPIX;
extern int	DPIY;
extern int Height;
extern int Width;
extern uchar ImageName[CPAGE_MAXNAME];

/*----------------------------------------------------------------------------*/


RNEG_FUNC(Bool32) RNEG_TestForNegative(CCOM_handle hCCOM,CPAGE_page hCPage,uchar* pImageName,Rect16 Rc)
{
 MainWindowD=NULL;
 MainWindowD=NULL;
 if(!MainWindowD)
    MainWindowD=NULL;

 inf_neg_h=30;
 inf_neg_w=100;
 neg_cut_black=.95;
 neg_cut_white=.3;
 neg_cut_str=.8;
 min_let_h=2;
 min_let_w=2;
 inf_betw_str_h=10;
 sup_square=500000;

 uint32_t code_sersized=(512<<16);
 uint32_t code_normd=(512<<17);
 uint32_t code_colord=(512<<17)+(512<<16);
 uint32_t code_cutd=(512<<18);
 uint32_t code_cutstrd=(512<<18)+(512<<16);
 uint32_t code_sized=(512<<18)+(512<<17);


 NegList* root=NULL;
 NegList* now;
 NegList* temp;
 int nRC=1;
 int i;
 Bool flag_rotate;

 PAGEINFO info = {0};
 GetPageInfo(hCPage,&info);
 DPIX=info.DPIX;
 DPIY=info.DPIY;
 inf_neg_h=inf_neg_h*((int)(DPIY)+1)/300;
 inf_neg_w=inf_neg_w*((int)(DPIX)+1)/300;
 inf_betw_str_h=inf_betw_str_h*((int)(DPIY)+1)/300;
 sup_square=(int)(((double)sup_square*(double)(DPIY+1)*(double)(DPIX+1))/90000);
 min_let_w=min_let_w*((int)(DPIX)+1)/300;
 min_let_h=min_let_h*((int)(DPIY)+1)/300;


 if((info.Angle==90)||(info.Angle==270))
 {
	 Height=info.Width;
	 Width=info.Height;
 }
 else
 {
     Height=info.Height;
     Width=info.Width;
 }


 int skew=info.Incline2048;

 for(i=0;i<CPAGE_MAXNAME&&pImageName[i]!='\0';i++)
	 ImageName[i]=pImageName[i];
 if(i<CPAGE_MAXNAME)
	 ImageName[i]='\0';

 if(!InitMyImage())
	 return FALSE;

 root= new NegList(Rc);
 if(!root)
 {
	 ResetMyImage();
	 return FALSE;
 }

 if(!IsNegSize(root->neg.pRc[0].bottom-root->neg.pRc[0].top-1,root->neg.pRc[0].right-root->neg.pRc[0].left-1))
 {
	 delete root;
	 ResetMyImage();
	 return FALSE;
 }


/* Осуществляется удаление(если повезёт) грязи, т.е. приведение
          негатива к каноническому виду*/

 /* Поворот (если необходим) негативов*/

   flag_rotate=NegRotate(hCPage,root,nRC,skew);

    now=root;
    for(i=1;i<nRC;i++)
       now=now->next;
    i=nRC-1;
    while(i>=0)
    {
 	temp=now->prev;
     NormNeg(hCPage,now,&root,nRC);
     i--;
 	now=temp;
    }


 /*Обратное преобразование*/
    if(flag_rotate)
    {
 	  now=root;
 	  while(now)
 	  {
 		   if((now->neg).rot.pmasp)
              RSELSTR_UnRotateRect(skew,&((now->neg).pRc[0]),1,(now->neg).rot.Rc,(now->neg).rot.begx,(now->neg).rot.movey,(now->neg).rot.flmovey,(now->neg).rot.hi);
 	       DeleteRotateMas(&((now->neg).rot.pmasp),&((now->neg).rot.begx),&((now->neg).rot.movey),&((now->neg).rot.flmovey),&((now->neg).rot.hi));
       now=now->next;
 	  }
    }


   /* Прорисовка нормализованных кандидатов в негативы*/

   if(nRC>0)
   {
 	  now=root;
   }



/* Резка сложных негативов*/

 /* Поворот (если необходим) негативов*/
  flag_rotate=NegRotate(hCPage,root,nRC,skew);


   CutNeg(hCPage,&root,nRC,skew);


    /* Поворот (если необходим) негативов*/
   flag_rotate=NegRotate(hCPage,root,nRC,skew);


    now=root;
    for(i=1;i<nRC;i++)
       now=now->next;
    i=nRC-1;
    while(i>=0)
    {
 	temp=now->prev;
     NormNeg(hCPage,now,&root,nRC);
     i--;
 	now=temp;
    }

    /*Обратное преобразование*/
    if(flag_rotate)
    {
 	   now=root;
        while(now)
 	   {
 		   if((now->neg).rot.pmasp)
              RSELSTR_UnRotateRect(skew,&((now->neg).pRc[0]),1,(now->neg).rot.Rc,(now->neg).rot.begx,(now->neg).rot.movey,(now->neg).rot.flmovey,(now->neg).rot.hi);
 	       DeleteRotateMas(&((now->neg).rot.pmasp),&((now->neg).rot.begx),&((now->neg).rot.movey),&((now->neg).rot.flmovey),&((now->neg).rot.hi));
 	   now=now->next;
 	   }
    }


   /* Прорисовка разрезанных негативов*/

   if(nRC>0)
   {
 	  now=root;
   }


  now=root;

 for(i=1;i<nRC;i++)
	 now=now->next;
 int h;
 int w;

 /*Отсев по размеру*/
   while(now)
   {
 	   h=(now->neg).pRc[0].bottom-(now->neg).pRc[(now->neg).nRc-1].top+1;
 	   w=(now->neg).pRc[0].right-(now->neg).pRc[0].left+1;
 	  if( ((h<2*w)&&(w<2*h)) || ((h*w)>sup_square) )
 	  {
 		  temp=now;
 		  if(!temp->prev)
 			  root=temp->next;
 		  nRC--;
 		  now=now->prev;
 		  delete temp;
 	  }
 	  else
 		  now=now->prev;
   }

   /* Прорисовка отсеянных по размеру*/

   if(nRC>0)
   {
 	  now=root;
   }

/* Поворот (если необходим) негативов*/
 flag_rotate=NegRotate(hCPage,root,nRC,skew);


/* Осуществляется отсев кандидатов в негативы по насыщенности
            чёрного цвета*/

   SearchNegByBlack(hCPage,&root,nRC);

   /*Прорисовка кандидатов в негативы после отсева по цветовой гамме*/

   if(nRC>0)
   {
 	  now=root;
   }

 /* Резка многострочных негативов*/


   CutNegStr(hCPage,&root,nRC,skew);


   /* Прорисовка разрезанных негативов*/

   if(nRC>0)
   {
 	  now=root;
   }



/*Отсев пересекающихся*/

 DelIn(hCPage,&root,nRC);


/* Осуществляется распознование из массива кандидатов*/

 NegRecog(hCPage,&root,nRC,skew);

 Bool32 ret=FALSE;
 now=root;
 if(now)
 {
   if((now->neg).p>inf_prob)
     ret=TRUE;
 }

 while(root)
 {
   now=root;
   root=root->next;
   delete now;
 }

 ResetMyImage();

 return ret;
}

