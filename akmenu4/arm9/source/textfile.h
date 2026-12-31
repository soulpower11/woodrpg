/*
    textfile.h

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

#ifndef _TEXTFILE_H_
#define _TEXTFILE_H_

#include <nds/ndstypes.h>
#include <stdio.h>
#include <string>
#include <vector>

// A text of any size as lines of a given width. Only the part that is shown is read.
// Positions are bytes in the file. UTF-8, UTF-16 with a mark at the start, and Windows-1252
class cTextFile
{
  public:
    typedef u32 (*TWidth)(const char* aSymbol); // of one symbol in UTF-8, 0: not in the font
    cTextFile(const std::string& aFileName,u32 aWidth,TWidth aSymbolWidth);
    ~cTextFile();
    bool isOpen(void) const {return _file!=NULL;}
    u32 begin(void) const {return _begin;}
    u32 end(void) const {return _end;}
    u32 line(u32 aPosition,std::string* aText); // the start of the next line
    u32 back(u32 aPosition,u32 aLines); // some lines up
    u32 lineAt(u32 aPosition); // the start of the line there
  private:
    enum
    {
      EBuffer=32768,
      EParagraph=4096, // bytes to look back for the start of a paragraph
      ELine=512
    };
    cTextFile(const cTextFile&);
    cTextFile& operator=(const cTextFile&);
    u8 at(u32 aPosition);
    u32 unit(u32 aPosition); // 1 or 2 bytes
    u32 symbol(u32 aPosition,u32& aNext);
    u32 paragraph(u32 aPosition);
    u32 show(u32 aCode,std::string& aSymbol); // its width
    bool newLine(u32 aPosition,u32& aNext);
  private:
    FILE* _file;
    std::vector<u8> _buffer;
    u32 _start,_size; // of the buffer
    u32 _begin,_end,_width;
    TWidth _symbolWidth;
    u8 _step; // bytes of a unit
    bool _big; // UTF-16 with the high byte first
};

#endif//_TEXTFILE_H_
