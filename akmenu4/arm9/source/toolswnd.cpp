/*
    toolswnd.cpp - "Tools" window: 3in1 settings and CRC32 calculation

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "toolswnd.h"
#include "expwnd.h"
#include "msgbox.h"
#include "windowmanager.h"
#include "uisettings.h"
#include "language.h"
#include "progresswnd.h"
#include "systemfilenames.h"
#include "../../share/timetool.h"
#include "../../share/stringtool.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>

using namespace akui;

enum
{
  EWidth=116,
  EHeight=90,
  EButtonWidth=80
};

cToolsWnd::cToolsWnd(const std::string& aFullPath,const std::string& aShowName):
  cForm((SCREEN_WIDTH-EWidth)/2,(SCREEN_HEIGHT-EHeight)/2,EWidth,EHeight,NULL,LANG("start menu","Tools")),
  _buttonExpansion(0,0,EButtonWidth,18,this,""),
  _buttonCRC32(0,0,EButtonWidth,18,this,""),
  _buttonClose(0,0,EButtonWidth,18,this,""),
  _fullPath(aFullPath),_showName(aShowName)
{
  initButton(_buttonExpansion,"\x01 "+LANG("exp window","button"),20);
  _buttonExpansion.clicked.connect(this,&cToolsWnd::onExpansion);
  initButton(_buttonCRC32,"\x03 "+LANGDEF("crc32","crc32","CRC32"),42);
  _buttonCRC32.clicked.connect(this,&cToolsWnd::onCRC32);
  initButton(_buttonClose,"\x02 "+LANG("setting window","close"),68);
  _buttonClose.clicked.connect(this,&cToolsWnd::onCancel);
  loadAppearance("");
  arrangeChildren();
}

void cToolsWnd::initButton(cButton& aButton,const std::string& aText,s32 aY)
{
  aButton.setStyle(cButton::press);
  aButton.setText(aText);
  aButton.setTextColor(uis().buttonTextColor);
  aButton.loadAppearance(SFN_BUTTON4);
  aButton.setRelativePosition(cPoint((EWidth-(s32)aButton.size().x)/2,aY));
  addChildWindow(&aButton);
}

void cToolsWnd::draw()
{
  _renderDesc.draw(windowRectangle(),_engine);
  cForm::draw();
}

cWindow& cToolsWnd::loadAppearance(const std::string& aFileName)
{
  _renderDesc.loadData(SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_FORM_TITLE_M);
  _renderDesc.setTitleText(_text);
  return *this;
}

bool cToolsWnd::process(const cMessage& msg)
{
  bool ret=cForm::process(msg);
  if(!ret&&msg.id()==cMessage::keyDown)
  {
    switch(((const cKeyMessage&)msg).keyCode())
    {
      case cKeyMessage::UI_KEY_A:
        onExpansion();
        ret=true;
        break;
      case cKeyMessage::UI_KEY_X:
        onCRC32();
        ret=true;
        break;
      case cKeyMessage::UI_KEY_B:
        onCancel();
        ret=true;
        break;
      default:
        break;
    }
  }
  return ret;
}

void cToolsWnd::onExpansion()
{
  u32 w=250;
  u32 h=130;
  cExpWnd expWnd((SCREEN_WIDTH-w)/2,(SCREEN_HEIGHT-h)/2,w,h,NULL,LANG("exp window","title"));
  expWnd.doModal();
  cForm::onOK();
}

static u32 updateCRC32(u32 crc,const u8* data,size_t size)
{
  static u32 table[256];
  if(!table[1])
  {
    for(u32 ii=0;ii<256;++ii)
    {
      u32 value=ii;
      for(u32 jj=0;jj<8;++jj) value=(value&1)?((value>>1)^0xedb88320):(value>>1);
      table[ii]=value;
    }
  }
  while(size--) crc=table[(crc^*data++)&0xff]^(crc>>8);
  return crc;
}

void cToolsWnd::onCRC32()
{
  struct stat st;
  if(""==_fullPath||'/'==_fullPath[_fullPath.size()-1]||0!=stat(_fullPath.c_str(),&st)) return;
  int file=open(_fullPath.c_str(),O_RDONLY);
  if(file<0) return;
  const size_t bufferSize=128*1024;
  u8* buffer=(u8*)malloc(bufferSize);
  if(buffer)
  {
    u32 crc=0xffffffff,done=0; bool ok=true;
    progressWnd().setTipText(LANGDEF("crc32","calculation","Calculating CRC32"));
    progressWnd().show();
    progressWnd().setPercent(0);
    while(done<(u32)st.st_size)
    {
      u32 size=std::min((u32)bufferSize,(u32)st.st_size-done);
      if((ssize_t)size!=read(file,buffer,size)) { ok=false; break; }
      crc=updateCRC32(crc,buffer,size);
      done+=size;
      progressWnd().setPercent((u32)((u64)done*100/st.st_size));
    }
    progressWnd().hide();
    free(buffer);
    if(ok) messageBox(this,LANGDEF("crc32","crc32","CRC32"),_showName+formatString("\n\n%08X",(unsigned int)~crc),MB_OK);
  }
  close(file);
}

void cToolsWnd::onCancel()
{
  cForm::onCancel();
}

void cToolsWnd::onShow()
{
  centerScreen();
}
