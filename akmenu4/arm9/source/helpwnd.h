/*
    helpwnd.h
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

#ifndef _HELPWND_H_
#define _HELPWND_H_

#include "form.h"
#include "formdesc.h"
#include "button.h"
#include "spinbox.h"
#include "message.h"
#include <string>
#include <vector>

// Pages: keys of the menu, shortcuts, keys in the game, in text files, in GBA games
class cHelpWnd : public akui::cForm
{
  public:
    cHelpWnd(void);
    ~cHelpWnd() {};
  public:
    void draw();
    bool process(const akui::cMessage& msg);
    cWindow& loadAppearance(const std::string& aFileName);
  protected:
    struct SRow
    {
      std::string key,text; // without a key the text begins at the left
    };
    void addPage(const std::string& aTitle);
    void add(const std::string& aKey,const std::string& aText);
    void showPage(void);
    void onOK(void);
    void onPage(akui::cSpinBox* aItem);
  protected:
    akui::cSpinBox _pages;
    akui::cButton _buttonOK;
    akui::cFormDesc _renderDesc;
    std::vector<std::vector<SRow> > _rows; // of each page
    std::string _version;
    u32 _textLeft;
};

#endif//_HELPWND_H_
