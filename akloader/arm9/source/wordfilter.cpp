/*
    wordfilter.cpp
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

#include "wordfilter.h"
#include <string.h>

#define FAST_CODE __attribute__((section(".itcm"),target("arm"),optimize("O2"),noinline,long_call))

extern "C" FAST_CODE const u32* FindWord(const u32* aWord,const u32* anEnd,const u32* aTable);

#if defined(_STORAGE_ncard)
// the loader is bigger there, its memory ends at 0x23f4000. Itcm after the code is free
extern "C" u32 __itcm_end[];
u32* const CWordFilter::iTable=__itcm_end;
#else
u32 CWordFilter::iTable[1024];
#endif

CWordFilter::CWordFilter(const TWordMask* aWords,u32 aCount)
{
  memset(iTable,0,1024*sizeof(u32));
  for(u32 ii=0;ii<aCount;++ii)
  {
    const u32 value=aWords[ii].iValue&aWords[ii].iMask,mask=aWords[ii].iMask;
    // words with the same highest byte share a bit: nothing is lost, and there are enough bits
    u32 bit=ii;
    for(u32 jj=0;jj<ii;++jj)
    {
      if((aWords[jj].iValue^value)>>24||(aWords[jj].iMask^mask)>>24) continue;
      bit=jj;
      break;
    }
    for(u32 jj=0;jj<256;++jj)
    {
      for(u32 kk=0;kk<4;++kk)
      {
        const u32 shift=24-kk*8;
        if((jj&((mask>>shift)&0xff))==((value>>shift)&0xff)) iTable[kk*256+jj]|=1<<(bit&31);
      }
    }
  }
}

const u32* CWordFilter::Find(const u32* aWord,const u32* anEnd) const
{
  return FindWord(aWord,anEnd,iTable);
}

const u32* FindWord(const u32* aWord,const u32* anEnd,const u32* aTable)
{
  while(aWord<anEnd)
  {
    const u32 word=*aWord++;
    const u32 bits=aTable[word>>24]&aTable[512+((word>>8)&0xff)]; //enough for most words
    if(bits&&(bits&aTable[256+((word>>16)&0xff)]&aTable[768+(word&0xff)])) return aWord-1;
  }
  return anEnd;
}

FAST_CODE void UncompressBackward(const TUncompress* aParams)
{
  u8* to=aParams->iTo;
  const u8* from=aParams->iFrom;
  const u8* const end=aParams->iEnd;
  while(from>end)
  {
    u32 flags=(u32)*--from<<24;
    for(u32 count=8;count;--count,flags<<=1)
    {
      if(!(flags&0x80000000)) *--to=*--from;
      else
      {
        const u32 high=*--from;
        const u32 low=*--from;
        const u32 distance=(((high<<8)|low)&0xfff)+2;
        u32 length=(high>>4)+3;
        do
        {
          const u8 data=to[distance];
          *--to=data;
        } while(--length);
      }
      if(from<=end) break;
    }
  }
}
