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

#if defined(_STORAGE_ezp) || defined(_KERNEL_r4dspro) //the others do not need it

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

// Registers of the interrupts close to this place: 0x4000210, 0x4000214
static bool IsInterrupt(const void* aPlace)
{
  const u32* place=(const u32*)(u32(aPlace)&~3);
  for(int ii=0;ii<20;++ii) if(0x4000210==(place[ii]&~4)) return true;
  return false;
}

// For all other games, such as those with thumb code ("Kirby - Mass Attack", "Kirby - Canvas Curse", "New Carnival Games"): every code
// which makes 0x100000 and calls a function with it, or tests with it. In games with known code this finds the same two places and
// nothing else.
void CSleep7::Any(u32* aTop,u32* aBottom,bool aWake,bool aPulled)
{
  for(u32* ii=aTop+2;ii<aBottom-20;++ii)
  {
    const u32 value=*ii;
    if(aPulled&&(0xe3100601==(value&0xfff0ffff)||0xe2000601==(value&0xffe00fff))) //tst rX, #0x100000 / and(s) rX, rY, #0x100000
    {
      Add(iPulled,s32(ii),value&~0xfff);
      continue;
    }
    //mov rX, #0x100000 / ldr rX, =0x100000, also with a condition as in movne|blne ...
    const u32 condition=value&0xf0000000;
    if(0xf0000000==condition) continue;
    if(0x03a00601!=(value&0x0fff0fff)&&(0x059f0000!=(value&0x0fff0003)||ii+2+((value&0xfff)>>2)>=aBottom||0x100000!=ii[2+((value&0xfff)>>2)])) continue;
    const u32 to=(value>>12)&15,zero=condition|0x03a00000|(to<<12);
    for(int jj=1;jj<5;++jj)
    {
      if((condition|0x0b000000)==(ii[jj]&0xff000000)) //bl ...
      {
        if(aWake) Add(iWake,s32(ii),zero);
        break;
      }
      //tst / and(s) with this register
      if((0xe1100000==(ii[jj]&0xfff0fff0)||0xe0000000==(ii[jj]&0xffe00ff0))&&((ii[jj]&15)==to||((ii[jj]>>16)&15)==to))
      {
        if(aPulled&&IsInterrupt(ii)) Add(iPulled,s32(ii),zero);
        break;
      }
    }
  }
  const u16* top=(const u16*)aTop;
  const u16* bottom=(const u16*)aBottom;
  for(const u16* ii=top+8;ii<bottom-40;++ii)
  {
    u32 to;
    if(0x4800==(*ii&0xf800)) //ldr rX, =0x100000
    {
      const u32* value=(const u32*)(u32(ii+2)&~3)+(*ii&0xff);
      if(value>=aBottom||0x100000!=*value) continue;
      to=(*ii>>8)&7;
    }
    else if(0x02c0==(*ii&0xffc0)) //lsls rX, rY, #11|bmi ... / bpl ...: bit 20 is the sign
    {
      if(aPulled&&0xd400==(ii[1]&0xfe00)&&IsInterrupt(ii)) Add(iPulled,-s32(ii),0x2000|((*ii&7)<<8)); //movs rX, #0
      continue;
    }
    else
    {
      //movs rY, #1 << (20 - shift)
      //lsls rX, rY, #shift
      const u32 shift=*ii>>6,from=(*ii>>3)&7;
      if(shift<13||shift>20) continue;
      bool found=false;
      for(int jj=1;jj<7;++jj) if((ii[-jj]&0xff00)==(0x2000|(from<<8)))
      {
        found=(ii[-jj]&0xff)==(1u<<(20-shift));
        break;
      }
      if(!found) continue;
      to=*ii&7;
    }
    for(int jj=1;jj<5;++jj)
    {
      if(0xf000==(ii[jj]&0xf800)&&0xf800==(ii[jj+1]&0xf800)) //bl ...
      {
        if(aWake) Add(iWake,-s32(ii),0x2000|(to<<8)); //movs rX, #0
        break;
      }
      if((0x4200==(ii[jj]&0xffc0)||0x4000==(ii[jj]&0xffc0))&&((ii[jj]&7)==to||((ii[jj]>>3)&7)==to)) //tst / ands
      {
        if(aPulled&&IsInterrupt(ii)) Add(iPulled,-s32(ii),0x2000|(to<<8)); //movs rX, #0
        break;
      }
    }
  }
}
#endif
