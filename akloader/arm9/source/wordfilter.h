/*
    wordfilter.h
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

#ifndef __WORDFILTER_H__
#define __WORDFILTER_H__

#include <nds.h>

// The patcher compares each word of a game with many values. A game has up to 1 million words, and most of them are none of these
// values: this finds the few which could be one. It looks at each byte alone, so the caller still has to compare
struct TWordMask
{
  u32 iValue;
  u32 iMask;
};

class CWordFilter
{
  public:
    CWordFilter(const TWordMask* aWords,u32 aCount);
    const u32* Find(const u32* aWord,const u32* anEnd) const; //anEnd if there is no more
  private:
    //for each byte, the highest first. One filter at a time
#if defined(_STORAGE_ncard)
    static u32* const iTable;
#else
    static u32 iTable[1024];
#endif
};

// Same as the code of the sdk: from the end to the start, in place. In itcm, as arm code
struct TUncompress
{
  u8* iTo;
  const u8* iFrom;
  const u8* iEnd;
};
extern "C" void UncompressBackward(const TUncompress* aParams);

#endif
