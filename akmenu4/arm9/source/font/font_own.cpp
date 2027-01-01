/*
    font_own.cpp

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

// the font inside of the menu, for a memory card without the folder of fonts
#include <nds.h>
#include <string.h>
#include "font_pcf.h"
#include "font_bin.h"

// made by blocksds/font.py: numbers, letters sorted by code, bits of the letters
bool cFontPcf::LoadOwn(void)
{
  Clear();
  const u32 size=*(const u32*)font_bin>>8; // packed by lz.py
  u32* buffer=new(std::nothrow)u32[size/4+1];
  if(!buffer) return false;
  decompress(font_bin,buffer,LZ77);
  const u16* numbers=(const u16*)buffer;
  const u32 glyphs=numbers[0]*sizeof(SGlyph),data=size-8-glyphs;
  iGlyphs=new(std::nothrow)SGlyph[numbers[0]];
  iData=new(std::nothrow)u8[data];
  const bool res=iGlyphs&&iData;
  if(res)
  {
    iCount=numbers[0];
    iAscent=numbers[1];
    iDescent=numbers[2];
    iHeight=iAscent+iDescent;
    iPad=1;
    iDataSize=data;
    memcpy(iGlyphs,buffer+2,glyphs);
    memcpy(iData,(const u8*)(buffer+2)+glyphs,data);
  }
  else Clear();
  delete[]buffer;
  return res;
}
