/*
    textwnd.cpp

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

#include "textwnd.h"
#include "systemfilenames.h"
#include "globalsettings.h"
#include "uisettings.h"
#include "language.h"
#include "inifile.h"
#include "userinput.h"
#include "fontfactory.h"
#include <algorithm>
#include <stdlib.h>
#include <strings.h>

using namespace akui;

enum
{
  EFlagLeft=5,
  ETextLeft=15,
  ETextTop=22,
  ETextWidth=228,
  EBottom=168, // of the text
  EBarLeft=248,
  EBarWidth=4,
  EBarPen=240, // the stylus takes the bar from here
  EFlagColor=RGB15(27,7,4)
};

static u32 SymbolWidth(const char* aSymbol)
{
  u32 width;
  font().Info(aSymbol,&width,NULL);
  return width;
}

bool cTextWnd::IsText(const std::string& aFileName)
{
  return aFileName.length()>4&&0==strcasecmp(aFileName.c_str()+aFileName.length()-4,".txt");
}

cTextWnd::cTextWnd(const std::string& aFileName):
  cForm(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,NULL,""),
  _buttonBookmark(0,0,76,18,this,""),
  _buttonClose(0,0,46,18,this,""),
  _file(aFileName,ETextWidth,SymbolWidth),
  _name(aFileName),_rows(std::max((EBottom-ETextTop)/gs().fontHeight,1)),_top(0),_last(0),
  _drag(ENone),_penY(0),_rest(0),_velocity(0)
{
  // the name is between brackets in the file, and a line with = is an item
  std::replace(_name.begin(),_name.end(),'[','(');
  std::replace(_name.begin(),_name.end(),']',')');
  std::replace(_name.begin(),_name.end(),'=','-');
  initButton(_buttonClose,"\x02 "+LANG("text reader","close"),SFN_BUTTON3,SCREEN_WIDTH-4);
  initButton(_buttonBookmark,"\x03 "+LANG("text reader","bookmark"),SFN_BUTTON4,_buttonClose.position().x-4);
  _buttonBookmark.clicked.connect(this,&cTextWnd::onBookmark);
  _buttonClose.clicked.connect(this,&cTextWnd::onClose);
  _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  std::string title=aFileName.substr(aFileName.find_last_of('/')+1);
  if(font().getStringScreenWidth(title.c_str(),title.length())>SCREEN_WIDTH-16)
  {
    while(title.length()&&font().getStringScreenWidth((title+"...").c_str(),title.length()+3)>SCREEN_WIDTH-16)
    {
      do title.resize(title.length()-1); while(title.length()&&(title[title.length()-1]&0xc0)==0x80);
      if(title.length()&&(title[title.length()-1]&0xc0)==0xc0) title.resize(title.length()-1); // rest of a symbol
    }
    title+="...";
  }
  _renderDesc.setTitleText(title);
  if(!isOpen()) return;
  _last=_file.back(_file.end(),_rows);
  load();
}

void cTextWnd::initButton(cButton& aButton,const std::string& aText,const std::string& aFile,s32 aRight)
{
  aButton.setStyle(cButton::press);
  aButton.setText(aText);
  aButton.setTextColor(uis().buttonTextColor);
  aButton.loadAppearance(aFile);
  aButton.setRelativePosition(cPoint(aRight-aButton.size().x,SCREEN_HEIGHT-aButton.size().y-4));
  addChildWindow(&aButton);
}

cWindow& cTextWnd::loadAppearance(const std::string& aFileName)
{
  return *this;
}

void cTextWnd::load(void)
{
  CIniFile ini(SFN_TEXT_MARKS);
  std::vector<std::string> values;
  ini.GetStringVector(_name,"bookmarks",values,',');
  for(size_t ii=0;ii<values.size();++ii)
  {
    const u32 position=strtoul(values[ii].c_str(),NULL,10);
    if(position>=_file.begin()&&position<_file.end()) _bookmarks.push_back(position); // the text can be another one now
  }
  std::sort(_bookmarks.begin(),_bookmarks.end());
  show(_file.lineAt(strtoul(ini.GetString(_name,"position","").c_str(),NULL,10)));
}

void cTextWnd::save(void)
{
  CIniFile ini(SFN_TEXT_MARKS);
  const bool known=ini.GetString(_name,"position","").length();
  if(!known&&_top==_file.begin()&&_bookmarks.empty()) return;
  std::vector<std::string> values;
  for(size_t ii=0;ii<_bookmarks.size();++ii) values.push_back(formatString("%u",(unsigned)_bookmarks[ii]));
  ini.SetString(_name,"position",formatString("%u",(unsigned)_top));
  ini.SetStringVector(_name,"bookmarks",values,',');
  ini.SaveIniFileModified(SFN_TEXT_MARKS);
}

void cTextWnd::show(u32 aTop)
{
  _top=std::min(aTop,_last);
  _lines.clear();
  _starts.assign(1,_top);
  std::string text;
  for(u32 position=_top;_lines.size()<_rows&&position<_file.end();)
  {
    position=_file.line(position,&text);
    _lines.push_back(text);
    _starts.push_back(position);
  }
}

void cTextWnd::move(s32 aLines)
{
  u32 top=_top;
  if(aLines<0) top=_file.back(top,-aLines);
  else for(;aLines>0&&top<_last;--aLines) top=_file.line(top,NULL);
  if(top!=_top) show(top);
}

void cTextWnd::scroll(s32 aDistance)
{
  const s32 line=gs().fontHeight*16;
  _rest-=aDistance;
  const s32 lines=_rest/line;
  if(!lines) return;
  _rest-=lines*line;
  move(lines);
  if((lines<0&&_top==_file.begin())||(lines>0&&_top>=_last)) _rest=_velocity=0;
}

void cTextWnd::moveToPen(s32 aY)
{
  // the first and the last 4 pixels are the ends
  const s32 height=EBottom-ETextTop-8,y=std::min(std::max<s32>(aY-ETextTop-4,0),height);
  const u32 position=_file.begin()+(u64)(_last-_file.begin())*y/height;
  if(y==height) show(_last);
  else if(position<_starts[0]||_starts.size()<2||position>=_starts[1]) show(_file.lineAt(position));
}

// the menu calls it for each picture. The stylus can leave the text while it moves
void cTextWnd::update()
{
  if(!isOpen()) return;
  const INPUT& input=getInput();
  if(ENone!=_drag&&input.touchHeld)
  {
    const s32 y=input.touchPt.py;
    if(EBar==_drag)
    {
      if(y!=_penY) moveToPen(y);
    }
    else
    {
      const s32 distance=(y-_penY)*(gs().invertedScrolling?16:-16);
      _velocity=(_velocity+distance)/2;
      if(distance) scroll(distance);
    }
    _penY=y;
  }
  else
  {
    if(EText==_drag&&abs(_velocity)<32) _velocity=0;
    _drag=ENone;
    if(_velocity)
    {
      // goes on after a quick drag and slows down
      scroll(_velocity);
      _velocity-=_velocity/12;
      if(abs(_velocity)<12) _velocity=0;
    }
    else _rest=0;
  }
}

size_t cTextWnd::bookmark(void) const
{
  for(size_t ii=0;ii<_bookmarks.size();++ii)
  {
    if(_starts.size()>1&&_bookmarks[ii]>=_starts[0]&&_bookmarks[ii]<_starts[1]) return ii;
  }
  return _bookmarks.size();
}

void cTextWnd::onBookmark(void)
{
  if(_starts.size()<2) return;
  const size_t index=bookmark();
  if(index<_bookmarks.size()) _bookmarks.erase(_bookmarks.begin()+index);
  else _bookmarks.insert(std::upper_bound(_bookmarks.begin(),_bookmarks.end(),_top),_top);
  save();
}

void cTextWnd::jump(bool aNext)
{
  _velocity=0;
  if(_starts.size()<2) return;
  if(aNext)
  {
    const std::vector<u32>::iterator it=std::lower_bound(_bookmarks.begin(),_bookmarks.end(),_starts[1]);
    if(it!=_bookmarks.end()) show(_file.lineAt(*it));
  }
  else
  {
    const std::vector<u32>::iterator it=std::lower_bound(_bookmarks.begin(),_bookmarks.end(),_top);
    if(it!=_bookmarks.begin()) show(_file.lineAt(*(it-1)));
  }
}

void cTextWnd::onClose(void)
{
  save();
  cForm::onOK();
}

u32 cTextWnd::barPosition(u32 aPosition,u32 aHeight) const
{
  return (u64)(std::min(aPosition,_last)-_file.begin())*(EBottom-ETextTop-aHeight)/(_last-_file.begin());
}

void cTextWnd::drawFlag(s32 aX,s32 aY)
{
  gdi().fillRect(EFlagColor,EFlagColor,aX,aY,6,6,_engine);
  gdi().fillRect(EFlagColor,EFlagColor,aX,aY+6,2,2,_engine);
  gdi().fillRect(EFlagColor,EFlagColor,aX+4,aY+6,2,2,_engine);
}

void cTextWnd::draw()
{
  _renderDesc.draw(windowRectangle(),_engine);
  cForm::draw();
  const u32 height=gs().fontHeight;
  gdi().setPenColor(uis().formTextColor,_engine);
  for(size_t ii=0;ii<_lines.size();++ii)
  {
    const s32 y=ETextTop+ii*height;
    gdi().textOutRect(ETextLeft,y,ETextWidth+1,height,_lines[ii].c_str(),_engine);
    const std::vector<u32>::const_iterator it=std::lower_bound(_bookmarks.begin(),_bookmarks.end(),_starts[ii]);
    if(it!=_bookmarks.end()&&*it<_starts[ii+1]) drawFlag(EFlagLeft,y+(height-8)/2);
  }
  if(_last>_file.begin())
  {
    const u32 page=_starts.back()-_top,size=_file.end()-_file.begin(),bar=EBottom-ETextTop;
    const u32 thumb=std::max<u32>((u64)bar*page/size,8);
    gdi().fillRect(uis().spinBoxNormalColor,uis().spinBoxNormalColor,EBarLeft,ETextTop,EBarWidth,bar,_engine);
    gdi().fillRect(uis().formTextColor,uis().formTextColor,EBarLeft,ETextTop+barPosition(_top,thumb),EBarWidth,thumb,_engine);
    for(size_t ii=0;ii<_bookmarks.size();++ii)
    {
      gdi().fillRect(EFlagColor,EFlagColor,EBarLeft-2,ETextTop+barPosition(_bookmarks[ii],2),EBarWidth+4,2,_engine);
    }
  }
  const s32 y=_buttonClose.position().y+(_buttonClose.size().y-(s32)height)/2;
  const u32 percent=_file.end()?(u64)_starts.back()*100/_file.end():100;
  gdi().textOutRect(8,y,40,height,formatString("%u %%",(unsigned)percent).c_str(),_engine);
  const size_t index=bookmark();
  if(index<_bookmarks.size())
  {
    drawFlag(48,y+(height-8)/2);
    gdi().textOutRect(58,y,_buttonBookmark.position().x-58,height,formatString("%u / %u",(unsigned)index+1,(unsigned)_bookmarks.size()).c_str(),_engine);
  }
}

bool cTextWnd::process(const cMessage& msg)
{
  if(msg.id()==cMessage::touchDown)
  {
    const cPoint pen=((const cTouchMessage&)msg).position();
    _velocity=_rest=0;
    if(pen.y>=ETextTop&&pen.y<EBottom)
    {
      _penY=pen.y;
      _drag=EText;
      if(pen.x>=EBarPen&&_last>_file.begin())
      {
        _drag=EBar;
        moveToPen(pen.y);
      }
      return true;
    }
  }
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    ret=true;
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_UP: _velocity=0; move(-1); break;
      case cKeyMessage::UI_KEY_DOWN: _velocity=0; move(1); break;
      // the last line stays, to find the place
      case cKeyMessage::UI_KEY_LEFT: _velocity=0; move(-(s32)std::max<u32>(_rows-1,1)); break;
      case cKeyMessage::UI_KEY_RIGHT: _velocity=0; move(std::max<u32>(_rows-1,1)); break;
      case cKeyMessage::UI_KEY_L: jump(false); break;
      case cKeyMessage::UI_KEY_R: jump(true); break;
      case cKeyMessage::UI_KEY_X: onBookmark(); break;
      case cKeyMessage::UI_KEY_B: onClose(); break;
      default: ret=false; break;
    }
  }
  return ret;
}
