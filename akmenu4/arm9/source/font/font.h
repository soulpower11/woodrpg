/*
    font.h
    Copyright (C) 2007 Acekard, www.acekard.com
    Copyright (C) 2007-2009 somebody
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

#ifndef _FONT_H_
#define _FONT_H_

#include <string>
#include "singleton.h"
#include "gdi.h"

class cFont
{
  public:
    // only rows iClipTop..iClipBottom-1 are drawn
    static s16 iClipTop;
    static s16 iClipBottom;
    static void SetClip(s16 aTop=0,s16 aBottom=SCREEN_HEIGHT) {iClipTop=aTop;iClipBottom=aBottom;};
    cFont();
    virtual ~cFont();
  public:
    u32 getStringScreenWidth( const char * str, size_t len );
    std::string breakLine( const std::string & text, u32 maxLineWidth );
  public:
    virtual void Info(const char* aString,u32* aWidth,u32* aSymbolCount)=0;
    virtual void Draw(u16* mem,s16 x,s16 y,const u8* aText,u16 color)=0;
    // letter as rows of 16 pixels for the menu in the game, false: not changed. aBase is the row below a letter such as H
    virtual bool Rows(u32 aCode,s32 aBase,u32 aHeight,u16* aWidth,u16* aRows) {return false;}
    virtual bool HasGlyph(u32 aCode) {return true;}
    virtual bool Load(const char* aFileName)=0;
    virtual u32 FontRAM(void);
};


#endif//_FONT_H_
