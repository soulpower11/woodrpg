/*
    textwnd.h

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

#ifndef _TEXTWND_H_
#define _TEXTWND_H_

#include "form.h"
#include "formdesc.h"
#include "button.h"
#include "textfile.h"
#include <string>
#include <vector>

// Reader for text files, with bookmarks. Keeps the place where it was closed
class cTextWnd : public akui::cForm
{
  public:
    cTextWnd(const std::string& aFileName);
    ~cTextWnd() {};
  public:
    static bool IsText(const std::string& aFileName);
    bool isOpen(void) const {return _file.isOpen();}
    void draw();
    void update();
    bool process(const akui::cMessage& msg);
    cWindow& loadAppearance(const std::string& aFileName);
  protected:
    enum TDrag {ENone,EText,EBar};
    void initButton(akui::cButton& aButton,const std::string& aText,const std::string& aFile,s32 aRight);
    void show(u32 aTop); // makes the lines of the page
    void move(s32 aLines);
    void scroll(s32 aDistance); // 1/16 pixel, positive: text goes down
    void moveToPen(s32 aY);
    void load(void);
    void save(void);
    void jump(bool aNext);
    void onBookmark(void);
    void onClose(void);
    size_t bookmark(void) const; // of the first line, or the number of bookmarks
    u32 barPosition(u32 aPosition,u32 aHeight) const;
    void drawFlag(s32 aX,s32 aY);
  protected:
    akui::cButton _buttonBookmark;
    akui::cButton _buttonClose;
    akui::cFormDesc _renderDesc;
    cTextFile _file;
    std::string _name; // section of the file with the bookmarks
    std::vector<std::string> _lines;
    std::vector<u32> _starts; // of the lines and of the one after them
    std::vector<u32> _bookmarks; // sorted
    u32 _rows,_top,_last; // _last: first line of the last page
    TDrag _drag;
    s32 _penY,_rest,_velocity;
};

#endif//_TEXTWND_H_
