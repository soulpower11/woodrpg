/*
    sleep7.h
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

#ifndef __SLEEP7_H__
#define __SLEEP7_H__

#include <nds.h>

// Places on arm7 of a game which use the signal of the card (bit 20 of the interrupts):
// - wake: it is switched on before the console goes to sleep, so the card can wake it
// - pulled: it is tested after that, a game stops when the card was pulled out
class CSleep7
{
  public:
    enum { EMax=8 };
    struct SPlace
    {
      s32 iAddress; //for PatchMem: < 0 is thumb
      u32 iValue;
    };
    CSleep7(u32* aTop,u32* aBottom,bool aKnown=true);
    int iWake,iPulled; //how many of them
    int iCount;
    SPlace iPlaces[EMax];
  private:
    void Add(int& aKind,s32 aAddress,u32 aValue);
    void Known(u32* aTop,u32* aBottom);
    void Any(u32* aTop,u32* aBottom,bool aWake,bool aPulled);
};

#endif
