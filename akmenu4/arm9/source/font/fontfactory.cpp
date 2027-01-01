/*
    fontfactory.cpp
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

#include "fontfactory.h"
#include "font_pcf.h"
#include "systemfilenames.h"
#include "stringtool.h"
#include "language.h"
#include "uisettings.h"

cFontFactory::cFontFactory() : _font( NULL ), _ofSkin( false )
{
}

cFontFactory::~cFontFactory()
{
    if( NULL != _font )
        delete _font;
}


void cFontFactory::makeFont(void)
{
  const std::string main=lang().GetString("font","main",SFN_DEFAULT_FONT);
  cFontPcf* font=new cFontPcf();
#ifdef __WOOD_STATES_MENU_H__ // Wood Loader, it only needs the font for save states
  font->Load((SFN_FONTS_DIRECTORY+main).c_str());
#else // without a font there would be no text at all
  if(!font->Load((SFN_FONTS_DIRECTORY+main).c_str()))
  {
    missing=SFN_FONTS_DIRECTORY+main;
    if(main==SFN_DEFAULT_FONT||!font->Load(SFN_FONTS_DIRECTORY SFN_DEFAULT_FONT)) font->LoadOwn();
  }
#endif
  _font=font;
  // font of the skin, from its folder or the one of the fonts. Letters it does not have come from the font of the language
  const std::string& own=uiSettings().font;
  if(own.empty()) return;
  cFontPcf* skin=new cFontPcf();
  if(skin->Load((SFN_UI_CURRENT_DIRECTORY+own).c_str())||(own!=main&&skin->Load((SFN_FONTS_DIRECTORY+own).c_str())))
  {
    skin->SetNext(font);
    _font=skin;
    _ofSkin=true;
  }
  else delete skin;
}
