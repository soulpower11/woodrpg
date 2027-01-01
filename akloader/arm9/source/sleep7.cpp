/*
    sleep7.cpp
    Copyright (C) 2026 soulpower11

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

#include "sleep7.h"

CSleep7::CSleep7(u32* aTop,u32* aBottom,bool aKnown): iWake(0),iPulled(0),iCount(0)
{
  if(aKnown) Known(aTop,aBottom);
  if(!iWake||!iPulled) Any(aTop,aBottom,!iWake,!iPulled);
}

void CSleep7::Add(int& aKind,s32 aAddress,u32 aValue)
{
  if(iCount==EMax) return;
  iPlaces[iCount].iAddress=aAddress;
  iPlaces[iCount].iValue=aValue;
  ++iCount;
  ++aKind;
}

void CSleep7::Known(u32* aTop,u32* aBottom)
{
  for(u32* ii=aTop+2;ii<aBottom-2;++ii)
  {
    // if(state&PM_TRIGGER_CARD) OS_EnableIrqMask(OS_IE_CARD_IREQ);
    //beq     ...
    //mov     r0, #0x100000
    //bl      ...
    if(0xe3a00601==*ii&&0x0a000001==*(ii-1)&&8==(*(ii-2)&0xfff)&&0xeb000000==(*(ii+1)&0xff000000))
    {
      Add(iWake,s32(ii),0xe3a00000); //mov r0, #0
    }
    // if(reg_OS_IF&OS_IE_CARD_IREQ) {pulledOut=TRUE;return FALSE;}
    else if((0xe2111601==*ii||0xe3110601==*ii)&&(0x13a00000==*(ii+1)||0x13a00000==*(ii+2)))
    {
      Add(iPulled,s32(ii),*ii&~0xfff); //ands r1, r1, #0 / tst r1, #0
    }
  }
}

// For all other games, such as those with thumb code ("Kirby - Mass Attack", "New Carnival Games"): every code which makes 0x100000
// and calls a function with it, or tests with it. In games with known code this finds the same two places and nothing else.
void CSleep7::Any(u32* aTop,u32* aBottom,bool aWake,bool aPulled)
{
  for(u32* ii=aTop+2;ii<aBottom-4;++ii)
  {
    if(aWake&&0xe3a00601==(*ii&0xffff0fff)) //mov rX, #0x100000
    {
      for(int jj=1;jj<4;++jj) if(0xeb000000==(ii[jj]&0xff000000)) //bl ...
      {
        Add(iWake,s32(ii),*ii&~0xfff);
        break;
      }
    }
    else if(aPulled&&(0xe3100601==(*ii&0xfff0ffff)||0xe2100601==(*ii&0xfff00fff))) //tst rX, #0x100000 / ands rX, rY, #0x100000
    {
      Add(iPulled,s32(ii),*ii&~0xfff);
    }
  }
  const u16* top=(const u16*)aTop;
  const u16* bottom=(const u16*)aBottom;
  for(const u16* ii=top+8;ii<bottom-40;++ii)
  {
    if(*ii>=0x0800||*ii<0x0340) continue; //lsls rX, rY, #13 - #31
    const u32 shift=*ii>>6,from=(*ii>>3)&7,to=*ii&7;
    //movs rY, #1 << (20 - shift)
    if(shift>20) continue;
    bool found=false;
    for(int jj=1;jj<7&&!found;++jj)
    {
      if(ii[-jj]==(0x2000|(from<<8)|(1u<<(20-shift)))) found=true;
      else if((ii[-jj]&0xff00)==(0x2000|(from<<8))) break; //other value
    }
    if(!found) continue;
    for(int jj=1;jj<5;++jj)
    {
      if(0xf000==(ii[jj]&0xf800)&&0xf800==(ii[jj+1]&0xf800)) //bl ...
      {
        if(aWake) Add(iWake,-s32(ii),0x2000|(to<<8)); //movs rX, #0
        break;
      }
      if(0x4200==(ii[jj]&0xffc0)&&((ii[jj]&7)==to||((ii[jj]>>3)&7)==to)) //tst
      {
        if(!aPulled) break;
        //0x4000210 or 0x4000214, registers of the interrupts
        for(const u32* kk=(const u32*)(u32(ii)&~3);kk<(const u32*)(u32(ii)&~3)+18;++kk) if(0x4000210==(*kk&~4))
        {
          Add(iPulled,-s32(ii),0x2000|(to<<8));
          break;
        }
        break;
      }
    }
  }
}
