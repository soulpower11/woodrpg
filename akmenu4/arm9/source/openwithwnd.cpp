/*
    openwithwnd - programs for a file: expansion card, reader for text files, homebrew of associations.ini

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "openwithwnd.h"
#include "associations.h"
#include "romlauncher.h"
#include "gbaloader.h"
#include "exptools.h"
#include "textwnd.h"
#include "mainlist.h"
#include "msgbox.h"
#include "systemfilenames.h"
#include "globalsettings.h"
#include "uisettings.h"
#include "language.h"
#include "fontfactory.h"
#include "gba_banner_bin.h"
#include "txt_banner_bin.h"
#include "iocmn.h"
#include <sys/stat.h>
#include <algorithm>

using namespace akui;

// ids in openwith.lst, all others are paths
#define ID_EXPANSION "3in1"
#define ID_EXPANSION_NOR "3in1 nor"
#define ID_EXPANSION_RAM "3in1 ram"
#define ID_READER "reader"

cOpenWith::cOpenWith(const std::string& aFileName,bool aIsGba): _fileName(aFileName)
{
  const bool card=aIsGba&&expansion().IsValid();
  if(card)
  {
    add(ID_EXPANSION,LANG("exp window","button"),"play",true,gba_banner_bin);
    add(ID_EXPANSION_NOR,LANG("open with","nor"),"write",false,gba_banner_bin);
  }
  if(cTextWnd::IsText(aFileName)) add(ID_READER,LANG("open with","reader"),"open",true,txt_banner_bin);
  const std::vector<std::string> launchers=associations().Launchers(aFileName);
  for(size_t ii=0;ii<launchers.size();++ii)
  {
    std::string name=launchers[ii].substr(launchers[ii].find_last_of('/')+1);
    if(cAssociations::Extension(name)==".nds") name.resize(name.size()-4);
    add(launchers[ii],name,"open",true,NULL);
  }
  struct stat st;
  if(card&&0==stat(aFileName.c_str(),&st)&&CGbaLoader::CheckPSRAM(st.st_size)) add(ID_EXPANSION_RAM,LANG("open with","ram"),"load",false,gba_banner_bin);
}

void cOpenWith::add(const std::string& aId,const std::string& aName,const char* aButton,bool aStarts,const u8* aBanner)
{
  SItem item;
  item.id=aId;
  item.name=aName;
  item.button=LANG("open with",aButton);
  item.starts=aStarts;
  if(aBanner) item.icon.setBanner(aBanner);
  else
  {
    item.icon.MayBeDSRom(aId);
    item.icon.setExtIcon(aId.substr(aId.find_last_of('/')+1)); // own one in __rpg/icons, as in the list
  }
  _items.push_back(item);
}

int cOpenWith::find(const std::string& aId) const
{
  for(size_t ii=0;ii<_items.size();++ii)
  {
    if(_items[ii].starts&&_items[ii].id==aId) return ii;
  }
  return -1;
}

void cOpenWith::open(void)
{
  int item=find(associations().Choice(_fileName)),count=0;
  if(item<0) item=find(associations().Choice(cAssociations::Extension(_fileName)));
  if(item<0)
  {
    for(size_t ii=0;ii<_items.size();++ii)
    {
      if(!_items[ii].starts) continue;
      ++count;
      item=ii;
    }
    if(!count) return;
  }
  if(count>1) choose(); else run(item);
}

void cOpenWith::choose(void)
{
  if(_items.empty()) return;
  size_t item;
  {
    cOpenWithWnd wnd(_fileName,_items);
    if(ID_OK!=wnd.doModal()) return;
    item=wnd.selected();
  }
  run(item);
}

void cOpenWith::run(size_t aItem)
{
  const std::string& id=_items[aItem].id;
  if(ID_EXPANSION==id) CGbaLoader(_fileName).Load(false,false);
  else if(ID_EXPANSION_NOR==id) CGbaLoader(_fileName).Load(true,true);
  else if(ID_EXPANSION_RAM==id) CGbaLoader(_fileName).Load(false,true);
  else if(ID_READER==id)
  {
    cTextWnd textWnd(_fileName);
    if(textWnd.isOpen()) textWnd.doModal();
    else messageBox(NULL,LANG("copy file error","title"),LANG("copy file error","text"),MB_OK);
  }
  else if(!openWith(id,_fileName)) messageBox(NULL,LANG("copy file error","title"),LANG("copy file error","text")+"\n"+id,MB_OK);
}

enum
{
  EWidth=252,
  ENameTop=22,
  ERowTop=38,
  ERowHeight=20,
  EHeight=162,
  EMargin=8,
  ETextLeft=EMargin+22,
  EButtonWidth=76,
  EBarWidth=4,
  ESheetWidth=9,
  ESheetHeight=11,
  EBarHeight=5*ERowHeight-2,
  EBarPen=12 // the stylus takes the bar from here
};

cOpenWithWnd::cOpenWithWnd(const std::string& aFileName,std::vector<cOpenWith::SItem>& aItems):
  cForm((SCREEN_WIDTH-EWidth)/2,(SCREEN_HEIGHT-EHeight)/2,EWidth,EHeight,NULL,LANG("open with","title")),
  _buttonBack(0,0,46,18,this,""),
  _buttonAlways(0,0,76,18,this,""),
  _items(aItems),_fileName(aFileName),_extension(cAssociations::Extension(aFileName)),_selected(0),_first(0),_drag(false)
{
  for(u32 ii=0;ii<ERows;++ii)
  {
    _rowButtons[ii].setRow(ii);
    _rowButtons[ii].setRelativePosition(cPoint(rowWidth()-EButtonWidth,ERowTop+ii*ERowHeight));
    _rowButtons[ii].rowClicked.connect(this,&cOpenWithWnd::onRow);
    addChildWindow(&_rowButtons[ii]);
  }
  initButton(_buttonBack,"\x02 "+LANG("saves","back"),SFN_BUTTON3);
  initButton(_buttonAlways,"",SFN_BUTTON4);
  _buttonBack.clicked.connect(this,&cOpenWithWnd::onBack);
  _buttonAlways.clicked.connect(this,&cOpenWithWnd::onAlways);
  const s32 left=EWidth-_buttonBack.size().x-4;
  _buttonBack.setRelativePosition(cPoint(left,EHeight-_buttonBack.size().y-4));
  _buttonAlways.setRelativePosition(cPoint(left-_buttonAlways.size().x-4,EHeight-_buttonAlways.size().y-4));
  loadAppearance("");
  arrangeChildren();
  // it begins at the one that is used now
  size_t item=0;
  for(size_t ii=0;ii<_items.size();++ii)
  {
    if(EAll==state(ii)&&EAsk==state(item)) item=ii;
    if(EFile==state(ii)) item=ii;
  }
  select(item);
}

void cOpenWithWnd::initButton(cButton& aButton,const std::string& aText,const std::string& aFile)
{
  aButton.setStyle(cButton::press);
  aButton.setText(aText);
  aButton.setTextColor(uis().buttonTextColor);
  aButton.loadAppearance(aFile);
  addChildWindow(&aButton);
}

cWindow& cOpenWithWnd::loadAppearance(const std::string& aFileName)
{
  _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  _renderDesc.setTitleText(_text);
  return *this;
}

cOpenWithWnd::TState cOpenWithWnd::state(size_t aItem) const
{
  if(associations().Choice(_fileName)==_items[aItem].id) return EFile;
  return associations().Choice(_extension)==_items[aItem].id?EAll:EAsk;
}

// is there a mark at other program
bool cOpenWithWnd::isOtherMarked(void) const
{
  for(size_t ii=0;ii<_items.size();++ii)
  {
    if(ii!=_selected&&_items[ii].starts&&EAsk!=state(ii)) return true;
  }
  return false;
}

// the mark of all files stays where it is, if other program has it
cOpenWithWnd::TState cOpenWithWnd::nextState(void) const
{
  const TState now=state(_selected);
  if(EAsk==now) return EFile;
  return EFile==now&&!isOtherMarked()?EAll:EAsk;
}

std::string cOpenWithWnd::stateText(TState aState) const
{
  if(EAll==aState) return formatString(LANG("open with","all").c_str(),_extension.c_str());
  return LANG("open with",EFile==aState?"this file":"ask");
}

s32 cOpenWithWnd::rowWidth(void) const
{
  return EWidth-4-(isBar()?EBarWidth+4:0);
}

// the selected row stays on the screen
void cOpenWithWnd::moveToPen(s32 aY)
{
  const s32 rest=_items.size()-ERows,thumb=EBarHeight*ERows/_items.size(),way=EBarHeight-thumb;
  const s32 y=std::min(std::max<s32>(aY-_position.y-ERowTop-thumb/2,0),way);
  _first=(y*rest+way/2)/way;
  select(std::min(std::max(_selected,_first),_first+ERows-1));
}

// the stylus can leave the bar while it moves
void cOpenWithWnd::update()
{
  const INPUT& input=getInput();
  if(_drag&&input.touchHeld) moveToPen(input.touchPt.py); else _drag=false;
}

void cOpenWithWnd::select(size_t aItem)
{
  _selected=aItem;
  if(_first>_selected) _first=_selected;
  if(_first+ERows<=_selected) _first=_selected-ERows+1;
  for(size_t ii=0;ii<ERows;++ii)
  {
    const size_t item=_first+ii;
    if(item>=_items.size())
    {
      _rowButtons[ii].hide();
      continue;
    }
    _rowButtons[ii].setText(_items[item].button);
    _rowButtons[ii].setSelected(item==_selected);
    _rowButtons[ii].show();
  }
  // the button says what comes next: ask, this file, all files. "Ask" is not right if other mark stays
  const TState next=nextState();
  _buttonAlways.setText("\x03 "+(EAsk==next&&isOtherMarked()?LANG("open with","remove"):stateText(next)));
  if(_items[_selected].starts) _buttonAlways.show(); else _buttonAlways.hide();
}

void cOpenWithWnd::onRow(u32 aRow)
{
  select(_first+aRow);
  onOK();
}

void cOpenWithWnd::onAlways(void)
{
  if(!_items[_selected].starts) return;
  const std::string& id=_items[_selected].id;
  const TState next=nextState();
  switch(state(_selected))
  {
    case EAsk:
      associations().SetChoice(_fileName,id);
      break;
    case EFile:
      associations().SetChoice(_fileName,"");
      if(EAll==next) associations().SetChoice(_extension,id);
      break;
    case EAll:
      associations().SetChoice(_extension,"");
      break;
  }
  select(_selected);
}

// one sheet: for this file. Three: for all of its kind
void cOpenWithWnd::drawSheet(s32 aX,s32 aY)
{
  static const u16 rows[ESheetHeight]={0x3f,0x61,0xa1,0x1e1,0x101,0x17d,0x101,0x17d,0x101,0x101,0x1ff};
  static const u16 inside[ESheetHeight]={0,0x1e,0x5e,0x1e,0xfe,0x82,0xfe,0x82,0xfe,0xfe,0};
  const u16 color=uis().formTextColor|BIT(15);
  const bool dark=(color&31)+((color>>5)&31)*2+((color>>10)&31)<62;
  const u16 paper=(dark?RGB15(31,31,31):RGB15(4,4,4))|BIT(15);
  for(s32 y=0;y<ESheetHeight;++y)
  {
    for(s32 x=0;x<ESheetWidth;++x)
    {
      const u16 bit=1<<x;
      if(!((rows[y]|inside[y])&bit)) continue;
      gdi().setPenColor(rows[y]&bit?color:paper,_engine);
      gdi().drawPixel(aX+x,aY+y,_engine);
    }
  }
}

void cOpenWithWnd::draw()
{
  _renderDesc.draw(windowRectangle(),_engine);
  cForm::draw();
  gdi().setPenColor(uis().formTextColor,_engine);
  const u32 height=gs().fontHeight;
  if(isBar())
  {
    const s32 x=_position.x+EWidth-4-EBarWidth,y=_position.y+ERowTop,thumb=EBarHeight*ERows/_items.size();
    gdi().fillRect(uis().spinBoxNormalColor,uis().spinBoxNormalColor,x,y,EBarWidth,EBarHeight,_engine);
    gdi().fillRect(uis().formTextColor,uis().formTextColor,x,y+(EBarHeight-thumb)*_first/(_items.size()-ERows),EBarWidth,thumb,_engine);
  }
  gdi().setPenColor(uis().formTextColor,_engine);
  gdi().textOutRect(_position.x+EMargin,_position.y+ENameTop,EWidth-2*EMargin,height,_fileName.substr(_fileName.find_last_of('/')+1).c_str(),_engine);
  for(size_t ii=0;ii<ERows&&_first+ii<_items.size();++ii)
  {
    cOpenWith::SItem& item=_items[_first+ii];
    const s32 y=_position.y+ERowTop+ii*ERowHeight;
    drawSmallIcon(item.icon,_position.x+EMargin,y+1,0,SCREEN_HEIGHT,_engine);
    s32 end=rowWidth()-EButtonWidth-6;
    const TState now=state(_first+ii);
    if(EAsk!=now)
    {
      const s32 count=EAll==now?3:1;
      end-=ESheetWidth+(count-1)*3;
      for(s32 jj=0;jj<count;++jj) drawSheet(_position.x+end+jj*3,y+(18-ESheetHeight)/2+(count>1?(jj-1)*2:0));
      end-=4;
      gdi().setPenColor(uis().formTextColor,_engine);
    }
    gdi().textOutRect(_position.x+ETextLeft,y+(18-height)/2,end-ETextLeft,height,item.name.c_str(),_engine);
  }
}

bool cOpenWithWnd::process(const cMessage& msg)
{
  if(msg.id()==cMessage::touchDown)
  {
    // the name of a row only selects it, the button starts
    const cPoint pen=((const cTouchMessage&)msg).position();
    const s32 y=pen.y-_position.y-ERowTop,row=y/ERowHeight;
    if(isBar()&&y>=0&&y<EBarHeight&&pen.x>=_position.x+EWidth-EBarPen)
    {
      _drag=true;
      moveToPen(pen.y);
      return true;
    }
    if(y>=0&&row<ERows&&_first+row<_items.size()&&pen.x>=_position.x&&pen.x<_position.x+rowWidth()-EButtonWidth)
    {
      select(_first+row);
      return true;
    }
  }
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    ret=true;
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_UP: select((_selected+_items.size()-1)%_items.size()); break;
      case cKeyMessage::UI_KEY_DOWN: select((_selected+1)%_items.size()); break;
      case cKeyMessage::UI_KEY_A: onOK(); break;
      case cKeyMessage::UI_KEY_X: onAlways(); break;
      case cKeyMessage::UI_KEY_B: onCancel(); break;
      default: ret=false; break;
    }
  }
  return ret;
}
