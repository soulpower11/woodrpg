/*
    helpwnd.cpp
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

#include "helpwnd.h"
#include "iocmn.h"
#include "uisettings.h"
#include "language.h"
#include "version.h"
#include "statefile.h"
#include "savemngr.h"
#include "fontfactory.h"
#include <elm.h>

using namespace akui;

// keys in the font
#define KEY_GLYPH_A "\x01"
#define KEY_GLYPH_B "\x02"
#define KEY_GLYPH_X "\x03"
#define KEY_GLYPH_Y "\x04"
#define KEY_GLYPH_L "\x05"
#define KEY_GLYPH_R "\x06"
#define KEY_GLYPH_PAD "\x07"

enum
{
  EWidth=248,
  EHeight=166,
  EMargin=8,
  ERowTop=22,
  EGap=12
};

static std::string Help(const char* aItem)
{
  return LANG("help window",aItem);
}

static std::string OnOff(const std::string& aName)
{
  return aName+" "+LANG("switches","Enable")+" / "+LANG("switches","Disable");
}

cHelpWnd::cHelpWnd(void):
  cForm((SCREEN_WIDTH-EWidth)/2,(SCREEN_HEIGHT-EHeight)/2,EWidth,EHeight,NULL,""),
  _pages(0,0,EWidth,18,this,"spin"),
  _buttonOK(0,0,46,18,this,""),
  _textLeft(EMargin)
{
  _pages.loadAppearance("");
  addChildWindow(&_pages);
  _pages.disableFocus();
  _buttonOK.setStyle(cButton::press);
  _buttonOK.setText(KEY_GLYPH_A" "+LANG("setting window","ok"));
  _buttonOK.setTextColor(uis().buttonTextColor);
  _buttonOK.loadAppearance(SFN_BUTTON3);
  _buttonOK.setRelativePosition(cPoint(EWidth-_buttonOK.size().x-8,EHeight-_buttonOK.size().y-4));
  _buttonOK.clicked.connect(this,&cHelpWnd::onOK);
  addChildWindow(&_buttonOK);
  loadAppearance("");
  arrangeChildren();

  addPage(Help("menu"));
  add(KEY_GLYPH_PAD,Help("select"));
  add(KEY_GLYPH_A,Help("start"));
  add(KEY_GLYPH_B,Help("cancel"));
#if defined(_STORAGE_rpg)
  add(KEY_GLYPH_X,"SD/FLASH");
#else
  add(KEY_GLYPH_X,LANG("mainlist","favorites"));
#endif
  add(KEY_GLYPH_Y,Help("info"));
  add(KEY_GLYPH_L,Help("up"));
  add(KEY_GLYPH_R,Help("brightness"));
  add("START",Help("start menu"));
  add("SELECT",Help("view"));

  const std::string withL=KEY_GLYPH_L" + ";
  addPage(Help("shortcuts"));
  add(withL+Help("up down"),OnOff(LANG("cheats","title")));
  add(withL+Help("left right"),OnOff(Help("reset")));
#if defined(_STORAGE_ace3dsp)
  add(withL+"START",OnOff(STATES_TEXT));
#endif
  add(withL+KEY_GLYPH_A,Help("favorite"));
  add(withL+KEY_GLYPH_X,Help("cheat list"));
  add(withL+KEY_GLYPH_Y,Help("settings"));
  add(withL+"SELECT",Help("all files"));
  add(formatString(Help("then").c_str(),KEY_GLYPH_Y,KEY_GLYPH_L),LANG("saves","title"));
  add("","");
  add("",Help("power on"));

#if defined(_STORAGE_ace3dsp)
  // keys as they are set
  const std::string down=Help("down"),touch=Help("touch"),off=LANG("switches","Disable"),lr=KEY_GLYPH_L"+"KEY_GLYPH_R"+";
  const std::string menuKeys[]={lr+"SELECT",lr+"START",lr+down};
  const std::string resetKeys[cGlobalSettings::EHotkeyCount]=
  {
    lr+KEY_GLYPH_A"+"KEY_GLYPH_B"+"+down,
    lr+KEY_GLYPH_B"+"KEY_GLYPH_Y"+"+down,
    lr+KEY_GLYPH_A"+"KEY_GLYPH_B"+"KEY_GLYPH_X"+"KEY_GLYPH_Y,
    KEY_GLYPH_B"+"KEY_GLYPH_Y"+"+touch,
    "START+"KEY_GLYPH_R"+"+touch
  };
  addPage(Help("in game"));
  const bool states=STATES_GLOBAL||saveManager().isStates(); // without it there is no menu in the game
  if(states)
  {
    u8 igm[EIgmCount];
    InGameSettings(igm);
    add(menuKeys[igm[EIgmMenu]],Help("igm"));
#if !defined(_STORAGE_ncard)
    add(igm[EIgmSave]?off:"SELECT+"KEY_GLYPH_X,Help("quick save"));
    add(igm[EIgmLoad]?off:"SELECT+"KEY_GLYPH_Y,Help("quick load"));
#endif
  }
  add(resetKeys[gs().resetHotkey<cGlobalSettings::EHotkeyCount?gs().resetHotkey:0],Help("reset"));
  if(states)
  {
    add("","");
    add("",Help("in igm"));
#if !defined(_STORAGE_ncard)
    add(KEY_GLYPH_A" / "KEY_GLYPH_X" / "KEY_GLYPH_Y,Help("igm slots"));
#endif
    add("START",Help("igm start"));
    add(KEY_GLYPH_B,Help("igm back"));
  }
#endif

  addPage(Help("text files"));
  add(Help("up down"),Help("one line"));
  add(Help("left right"),Help("one page"));
  add(KEY_GLYPH_X,Help("set bookmark"));
  add(KEY_GLYPH_L" / "KEY_GLYPH_R,Help("other bookmark"));
  add(KEY_GLYPH_B,LANG("text reader","close"));

  if(gs().gbaSleepHack)
  {
    addPage(Help("gba games"));
    add(KEY_GLYPH_L" + "KEY_GLYPH_R" + START",Help("sleep"));
    add("SELECT + START",Help("wake up"));
  }

  _version=formatString("wood akmenu %s.%s HW: %02x\n",AKMENU_VRESION_MAIN,AKMENU_VRESION_SUB,ioVersion());
  const char* driver=cardAddedDriver(true);
  if(driver) _version+=formatString("driver: %.24s",driver); // short, the button is next to it
  else _version+=formatString("font: %dk size: %x",font().FontRAM()/1024,ioSize());

  _pages.changed.connect(this,&cHelpWnd::onPage);
  _pages.selectItem(0);
  showPage();
}

void cHelpWnd::addPage(const std::string& aTitle)
{
  _pages.insertItem(aTitle,_rows.size());
  _rows.push_back(std::vector<SRow>());
}

void cHelpWnd::add(const std::string& aKey,const std::string& aText)
{
  SRow row;
  row.key=aKey;
  row.text=aText;
  _rows.back().push_back(row);
}

void cHelpWnd::showPage(void)
{
  const std::vector<SRow>& rows=_rows[_pages.selectedItemId()];
  u32 width=0;
  for(size_t ii=0;ii<rows.size();++ii)
  {
    const u32 key=font().getStringScreenWidth(rows[ii].key.c_str(),rows[ii].key.length());
    if(width<key) width=key;
  }
  _textLeft=EMargin+width+EGap;
}

void cHelpWnd::onPage(cSpinBox* aItem)
{
  showPage();
}

void cHelpWnd::onOK(void)
{
  cForm::onOK();
}

void cHelpWnd::draw()
{
  _renderDesc.draw(windowRectangle(),_engine);
  cForm::draw();
  gdi().setPenColor(uis().formTextColor,_engine);
  const u32 page=_pages.selectedItemId(),height=gs().fontHeight;
  const std::vector<SRow>& rows=_rows[page];
  s32 y=_position.y+ERowTop;
  for(size_t ii=0;ii<rows.size();++ii,y+=height)
  {
    const u32 left=rows[ii].key.empty()?(u32)EMargin:_textLeft;
    gdi().textOutRect(_position.x+EMargin,y,EWidth-EMargin,height,rows[ii].key.c_str(),_engine);
    gdi().textOutRect(_position.x+left,y,EWidth-left,height,rows[ii].text.c_str(),_engine);
  }
  const s32 versionY=_position.y+EHeight-4-2*height;
  if(0==page&&versionY>=y) gdi().textOutRect(_position.x+EMargin,versionY,_buttonOK.position().x-_position.x-EMargin,2*height,_version.c_str(),_engine);
}

bool cHelpWnd::process(const cMessage& msg)
{
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    ret=true;
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_LEFT:
      case cKeyMessage::UI_KEY_L: _pages.selectPrev(); break;
      case cKeyMessage::UI_KEY_RIGHT:
      case cKeyMessage::UI_KEY_R: _pages.selectNext(); break;
      case cKeyMessage::UI_KEY_A:
      case cKeyMessage::UI_KEY_B: onOK(); break;
      default: ret=false; break;
    }
  }
  return ret;
}

cWindow& cHelpWnd::loadAppearance(const std::string& aFileName)
{
  CIniFile ini(SFN_UI_SETTINGS);
  if(ini.GetInt("setting window","simpleTabs",0)) _renderDesc.loadData("","","");
  else _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  _renderDesc.setTitleText("");
  return *this;
}
