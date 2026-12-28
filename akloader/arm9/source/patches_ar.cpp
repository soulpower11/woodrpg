/*
    patches_ar.cpp
    Copyright (C) 2008 somebody
    Copyright (C) 2009 yellow wood goblin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "patches.h"
#include "dbgtool.h"
#include "reset.h"
#include "pico.h"
#include <fcntl.h>
#include <unistd.h>

#if defined(_STORAGE_ace3dsp)
// Entry of a game can be bigger than the memory used by the official loader (256K), it had no cheats at all then.
// Only selected cheats are taken from the file here.
class CCheatFile
{
  public:
    CCheatFile(int aFile,u32 aOffset,u32 aSize): iFile(aFile),iOffset(aOffset),iSize(aSize),iBase(0),iLoaded(0) {};
    u8 Byte(u32 aPos)
    {
      if(aPos>=iSize) return 0;
      if(aPos<iBase||aPos>=iBase+iLoaded)
      {
        iBase=aPos&~511;
        iLoaded=iSize-iBase;
        if(iLoaded>KWindow) iLoaded=KWindow;
        lseek(iFile,iOffset+iBase,SEEK_SET);
        read(iFile,(void*)KBuffer,iLoaded);
      }
      return ((u8*)KBuffer)[aPos-iBase];
    }
    u32 Word(u32 aPos)
    {
      return Byte(aPos)|(Byte(aPos+1)<<8)|(Byte(aPos+2)<<16)|(Byte(aPos+3)<<24);
    }
    u32 SkipString(u32 aPos)
    {
      while(Byte(aPos)) ++aPos;
      return aPos+1;
    }
    u32 Select(u32* aTarget,u32* aEnd) //returns number of selected cheats
    {
      u32 selected=0,pos=(SkipString(0)+3)&~3;
      const u32 count=Word(pos)&0x0fffffff;
      pos+=36;
      for(u32 cc=0;cc<count&&pos<iSize;)
      {
        u32 items=1;
        u32 header=Word(pos);
        if((header>>28)&1)
        {
          items=header&0x00ffffff;
          pos=(SkipString(SkipString(pos+4))+3)&~3;
          ++cc;
        }
        for(;items&&pos<iSize;--items,++cc)
        {
          header=Word(pos);
          const u32 words=(header&0x00ffffff)+1;
          if((header&0xff000000)&&words<=u32(aEnd-aTarget))
          {
            *aTarget++=0x01000000|(words-1);
            for(u32 ii=1;ii<words;++ii) *aTarget++=Word(pos+ii*4);
            ++selected;
          }
          pos+=words*4;
        }
      }
      return selected;
    }
  private:
    enum
    {
      KBuffer=0x23b0000,
      KWindow=0x10000
    };
    int iFile;
    u32 iOffset,iSize,iBase,iLoaded;
};
#endif

u32 CPatcher::LoadARCodeTable(u32 aPatchEntry7,u32 aPatchEntry7End)
{
  u32 codeTableStart=(aPatchEntry7End+7)&~7;
  u32* codeTable=(u32*)codeTableStart;
  u32* ccode=(u32*)0x06040000;
#if defined(_STORAGE_ace3dsp)
  u32 cheatCount=0;
#if defined(_PICO)
  int fc=picoCheatFile()?open(picoCheatFile(),O_RDONLY):-1;
  if(!picoCheatFile()) cheatCount=picoCheats(ccode,ccode+0x10000);
#else
  int fc=open("fat0:/__rpg/cheats/usrcheat.dat",O_RDONLY);
#endif
  if(fc>=0)
  {
    CCheatFile file(fc,iCheatOffset,iCheatSize);
    cheatCount=file.Select(ccode,ccode+0x10000);
    close(fc);
  }
  //patches for restart of a game are placed after the table
  u32 limit=0xffffffff;
  if(aPatchEntry7==0x2000400) limit=0x2001000-0x200;
  else if(aPatchEntry7<0x23ff000) limit=0x23ff000-ReserveRepatch7();
#if defined(_STORAGE_ace3dsp)
  if((iParam&PATCH_RTS)&&aPatchEntry7<0x23ff000&&aPatchEntry7!=0x2000400) limit-=(iPatchDMA4Entry<0x2000000)?KMemRtsArm7Size:KMemRtsSize; //code for save states
  if(aPatchEntry7>=0x23ff000)
  {
    // system data is after it. The list of changes goes to KMemList if there is place for it
    limit=(iParam&PATCH_RTS)?KMemRtsArm7:KMemRtsArm7+KMemRtsArm7Size;
    if(ReserveRepatch7()>KMemListEnd-KMemList) limit-=ReserveRepatch7();
  }
#endif
  if(limit<codeTableStart+8) limit=codeTableStart+8; //end of the table is always written
#else
  if(iCheatSize<=0x40000)
  {
    int fc=open("fat0:/__rpg/cheats/usrcheat.dat",O_RDONLY);
    if(fc>=0)
    {
      lseek(fc,iCheatOffset,SEEK_SET);
      u32 size=iCheatSize;
      u8* target=(u8*)0x06040000;u8* source=(u8*)0x23b0000;
      while(size)
      {
        u32 tail=size;
        if(tail>0x10000) tail=0x10000;
        read(fc,source,tail);
        copyMemoryITCM(source,target,tail);
        target+=tail;
        size-=tail;
      }
      close(fc);
    }
  }
  ccode=(u32*)(((u32)ccode+strlen((char*)ccode)+4)&~3);
  u32 cheatCount=*ccode;
  cheatCount&=0x0fffffff;
  ccode+=9;

#endif

  u32 cc=0;
  while(cc<cheatCount)
  {
    u32 folderCount=1;
    char* folderName=NULL;
    char* folderNote=NULL;
    if((*ccode>>28)&1)
    {
      folderCount=*ccode&0x00ffffff;
      folderName=(char*)((u32)ccode+4);
      folderNote=(char*)((u32)folderName+strlen(folderName)+1);
      cc++;
      ccode=(u32*)(((u32)folderName+strlen(folderName)+1+strlen(folderNote)+1+3)&~3);
    }

    for(size_t ii=0;ii<folderCount;++ii)
    {
      char* cheatName=(char*)((u32)ccode+4);
      char* cheatNote=(char*)((u32)cheatName+strlen(cheatName)+1);
      u32* cheatData=(u32*)(((u32)cheatNote+strlen(cheatNote)+1+3)&~3);
      u32 cheatDataLen=(*cheatData++)>>1;

#if defined(_STORAGE_ace3dsp)
      if((u32)(codeTable+cheatDataLen*2+2)>limit) cheatDataLen=0; //no place for it, better than to write over the game
#endif
      if(cheatDataLen&&(*ccode&0xff000000))
      {
        u32 code,value;
        u32 skip=0;
        u32 D4Type=0;
        bool custom_asm=false;

        for(size_t jj=0;jj<cheatDataLen;++jj)
        {
          code=cheatData[jj*2];
          value=cheatData[jj*2+1];
          if(code==0x023FE424)
          {
            skip=1;
            if(value==0xE0833004) //Default
            {
              dbg_printf("D4 ADD code type\n");
              D4Type=0;
            }
            else if(value==0xE1833004)
            {
              dbg_printf("D4 ORR code type\n");
              D4Type=1;
            }
            else if(value==0xE0033004)
            {
              dbg_printf("D4 AND code type\n");
              D4Type=2;
            }
            else if(value==0xE0233004)
            {
              dbg_printf("D4 XOR code type\n");
              D4Type=3;
            }
            else if(value==0xE1A03413)
            {
              dbg_printf("D4 LSL code type\n");
              D4Type=4;
            }
            else if(value==0xE1A03433)
            {
              dbg_printf("D4 LSR code type\n");
              D4Type=5;
            }
            else if(value==0xE1A03733)
            {
              dbg_printf("D4 ROR code type\n");
              D4Type=6;
            }
            else if(value==0xE1A03533)
            {
              dbg_printf("D4 ASR code type\n");
              D4Type=7;
            }
            else if(value==0xE0030493)
            {
              dbg_printf("D4 MUL code type\n");
              D4Type=8;
            }
            else
            {
              dbg_printf("D4 code type=%08X \n",value);
            }
          }
          else if(code==0xD4000000)
          {
            code|=D4Type;
          }
          else if(code==0xE0000000)
          {
            if(custom_asm)
            {
              code=0xC2000000; //Modify E code
              dbg_printf("Custom Asm detected and modified to work.\n");
            }
          }
          else if(code==0x023FE074&&value==0x012FFF11)
          {
            skip=1; //Don't copy this code.
            custom_asm=true;
          }
          else if(code==0x023FE074&&value==0xE3520003)
          {
            skip=1; //Don't copy this code.
            custom_asm=false;
          }
          if(!skip)
          {
            *codeTable++=code;
            *codeTable++=value;
          }
          if(skip)
          {
            skip--;
          }
        }
      }
      cc++;
      ccode=(u32*)((u32)ccode+(((*ccode&0x00ffffff)+1)*4));
    }
  }

  *codeTable++=0xCF000000;
  *codeTable++=0x00000000;

  // fix some addresses
  for(u32* ii=(u32*)aPatchEntry7;ii<(u32*)(aPatchEntry7End);++ii)
  {
    if(0xEFC0DE23==*ii) //ar code table start
    {
      *ii=codeTableStart;
    }
  }
  zeroMemoryITCM((void*)0x23b0000,0x10000);
  DC_FlushAll();
  DC_InvalidateAll();
#if defined(_STORAGE_ace3dsp)
  if(iParam&PATCH_RTS)
  {
    //the menu in the game can select more cheats, so all of the memory stays free for them
    iRtsCheats=codeTableStart;
    iRtsCheatsEnd=limit;
    return limit;
  }
#endif
  return (u32)codeTable;
}
