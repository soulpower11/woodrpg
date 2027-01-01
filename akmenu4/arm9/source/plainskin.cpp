/*
    plainskin.cpp

    This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.
*/

#include <string.h>
#include "plainskin.h"
#include "bmp15.h"
#include "inifile.h"
#include "systemfilenames.h"
#include "globalsettings.h"

enum
{
  KTopH=18, //line with the folder, line with the name of the user
  KMenuW=90,KMenuItems=8,KMenuItemH=16,KMenuItemY=12,KMenuH=KMenuItemY*2+KMenuItems*KMenuItemH-10,
  KDayW=6,KDayH=8,KDayX=134,KDayY=70,KDayDX=16,KDayDY=14,
  KYearW=12,KYearH=14,KMonthX=18,KMonthY=62,
  KClockW=24,KClockH=36,KClockX=4,KClockY=92
};

// 5x7, one byte for a row
static const char KGlyphs[]="0123456789SMTWF/";
static const u8 KFont[][7]=
{
  {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},
  {31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
  {15,16,16,14,1,1,30},{17,27,21,21,17,17,17},{31,4,4,4,4,4,4},{17,17,17,21,21,21,10},{31,16,16,30,16,16,16},{0,1,2,4,8,16,0}
};

class cPainter
{
  public:
    cPainter(u32 aW,u32 aH): _bmp(createBMP15(aW,aH)) {memset(_bmp.buffer(),0,_bmp.pitch()*aH);}
    cBMP15 picture() const {return _bmp;}
    void fill(int aX,int aY,int aW,int aH,u16 aColor)
    {
      for(int y=aY;y<aY+aH;++y) for(int x=aX;x<aX+aW;++x)
      {
        if(x>=0&&y>=0&&x<(int)_bmp.width()&&y<(int)_bmp.height()) ((u16*)_bmp.buffer())[y*(_bmp.pitch()>>1)+x]=aColor|BIT(15);
      }
    }
    void box(int aX,int aY,int aW,int aH,u16 aBody,u16 aFrame)
    {
      fill(aX,aY,aW,aH,aFrame);
      fill(aX+1,aY+1,aW-2,aH-2,aBody);
    }
    void glyph(int aX,int aY,int aScale,char aChar,u16 aColor)
    {
      const char* pos=strchr(KGlyphs,aChar);
      if(!pos||!*pos) return;
      for(int y=0;y<7;++y) for(int x=0;x<5;++x)
      {
        if(KFont[pos-KGlyphs][y]&(16>>x)) fill(aX+x*aScale,aY+y*aScale,aScale,aScale,aColor);
      }
    }
  private:
    cBMP15 _bmp;
};

static cBMP15 numbers(int aW,int aH,int aScale,u16 aColor)
{
  cPainter p(aW,aH*10);
  for(int ii=0;ii<10;++ii) p.glyph((aW-5*aScale)/2,ii*aH+(aH-7*aScale)/2,aScale,'0'+ii,aColor);
  return p.picture();
}

// upper half: as it is, lower half: pressed
static cBMP15 button(int aW)
{
  cPainter p(aW,36);
  p.box(0,0,aW,18,KPlain.button,KPlain.frame);
  p.box(0,18,aW,18,KPlain.frame,KPlain.brown);
  return p.picture();
}

static cBMP15 spinButton(bool aLeft)
{
  cPainter p(18,18);
  p.box(0,0,18,18,KPlain.button,KPlain.frame);
  for(int ii=0;ii<5;++ii) p.fill(aLeft?6+ii:11-ii,9-ii-1,1,2*ii+2,KPlain.grey);
  return p.picture();
}

static cBMP15 bar(int aW,int aH,u16 aColor)
{
  cPainter p(aW,aH);
  p.fill(0,0,aW,aH,aColor);
  return p.picture();
}

static cBMP15 lowerScreen()
{
  cPainter p(256,192);
  p.fill(0,0,256,192,KPlain.body);
  p.fill(0,0,256,KTopH,KPlain.frame);
  p.fill(0,KPlainBarY,256,192-KPlainBarY,KPlain.frame);
  p.fill(0,KPlainBarY,KPlainStartW,192-KPlainBarY,KPlain.bar);
  return p.picture();
}

static cBMP15 upperScreen()
{
  cPainter p(256,192);
  p.fill(0,0,256,192,KPlain.body);
  p.fill(0,0,256,KTopH,KPlain.frame);
  p.fill(0,192-KTopH,256,KTopH,KPlain.frame);
  p.glyph(KMonthX+2*KYearW+1,KMonthY,2,'/',KPlain.brown);
  // the days are written by the calendar
  const int x=KDayX-3,y=KDayY-4,w=7*KDayDX+1;
  p.box(x-1,y-KDayDY-1,w+2,7*KDayDY+3,KPlain.body,KPlain.frame);
  p.fill(x,y-KDayDY,w,KDayDY,KPlain.bar);
  for(int ii=0;ii<7;++ii) p.glyph(x+ii*KDayDX+6,y-KDayDY+4,1,"SMTWTFS"[ii],KPlain.white);
  return p.picture();
}

static cBMP15 colon()
{
  cPainter p(KClockW,KClockH);
  p.fill(8,11,4,4,KPlain.brown);
  p.fill(8,23,4,4,KPlain.brown);
  return p.picture();
}

static cBMP15 brightness()
{
  cPainter p(16,16);
  p.fill(5,4,6,8,KPlain.grey);
  p.fill(4,5,8,6,KPlain.grey);
  p.fill(7,0,2,3,KPlain.grey);p.fill(7,13,2,3,KPlain.grey);
  p.fill(0,7,3,2,KPlain.grey);p.fill(13,7,3,2,KPlain.grey);
  p.fill(2,2,2,2,KPlain.grey);p.fill(12,2,2,2,KPlain.grey);
  p.fill(2,12,2,2,KPlain.grey);p.fill(12,12,2,2,KPlain.grey);
  return p.picture();
}

static cBMP15 folderUp()
{
  cPainter p(14,14);
  for(int ii=0;ii<6;++ii) p.fill(6-ii,1+ii,2*ii+2,1,KPlain.grey);
  p.fill(5,7,4,6,KPlain.grey);
  return p.picture();
}

static cBMP15 diskIcon16()
{
  cPainter p(16,16);
  p.fill(3,1,7,14,KPlain.grey);
  p.fill(3,4,10,11,KPlain.grey);
  p.fill(10,2,1,2,KPlain.grey);p.fill(11,3,1,1,KPlain.grey);
  for(int ii=0;ii<3;++ii) p.fill(4+ii*2,2,1,3,KPlain.button);
  return p.picture();
}

static cBMP15 box(int aW,int aH)
{
  cPainter p(aW,aH);
  p.box(0,0,aW,aH,KPlain.body,KPlain.frame);
  return p.picture();
}

static cBMP15 plainPicture(const std::string& aFileName)
{
  const std::string folder=SFN_UI_CURRENT_DIRECTORY;
  if(aFileName.compare(0,folder.size(),folder)) return cBMP15();
  const std::string name=aFileName.substr(folder.size());
  if(name=="lower_screen.bmp") return lowerScreen();
  if(name=="upper_screen.bmp") return upperScreen();
  if(name=="title_left.bmp"||name=="title_right.bmp") return bar(4,16,KPlain.frame);
  if(name=="title_bg.bmp") return bar(2,16,KPlain.frame);
  if(name=="btn2.bmp") return button(46);
  if(name=="btn3.bmp") return button(56);
  if(name=="btn4.bmp") return button(76);
  if(name=="spin_btn_left.bmp") return spinButton(true);
  if(name=="spin_btn_right.bmp") return spinButton(false);
  if(name=="brightness.bmp") return brightness();
  if(name=="folder_up.bmp") return folderUp();
  if(name=="menu_bg.bmp") return box(KMenuW,KMenuH);
  if(name=="progress_wnd.bmp") return box(226,60);
  if(name=="progress_bar.bmp") return bar(216,15,KPlain.bar);
  if(name=="card_icon_blue.bmp") return diskIcon16();
  if(name=="calendar/clock_numbers.bmp") return numbers(KClockW,KClockH,4,KPlain.brown);
  if(name=="calendar/clock_colon.bmp") return colon();
  if(name=="calendar/day_numbers.bmp") return numbers(KDayW,KDayH,1,KPlain.grey);
  if(name=="calendar/year_numbers.bmp") return numbers(KYearW,KYearH,2,KPlain.brown);
  return cBMP15();
}

struct SPlainSetting
{
  const char* section;
  const char* item;
  int value;
};

static const SPlainSetting KSettings[]=
{
  {"global settings","formFrameColor",KPlain.frame},
  {"global settings","formBodyColor",KPlain.body},
  {"global settings","formTextColor",KPlain.brown},
  {"global settings","formTitleTextColor",KPlain.grey},
  {"global settings","buttonTextColor",KPlain.grey},
  {"global settings","spinBoxNormalColor",KPlain.button},
  {"global settings","spinBoxFocusColor",KPlain.focus},
  {"global settings","spinBoxFrameColor",KPlain.frame},
  {"global settings","spinBoxTextColor",KPlain.grey},
  {"global settings","spinBoxTextHiLightColor",KPlain.white},
  {"global settings","listViewBarColor1",KPlain.bar},
  {"global settings","listViewBarColor2",KPlain.bar},
  {"global settings","listTextColor",KPlain.grey},
  {"global settings","listTextHighLightColor",KPlain.white},
  {"global settings","popMenuTextColor",KPlain.grey},
  {"global settings","popMenuTextHighLightColor",KPlain.white},
  {"global settings","popMenuBarColor",KPlain.bar},
  {"start button","x",0},
  {"start button","y",KPlainBarY+1},
  {"start button","w",KPlainStartW},
  {"start button","h",192-KPlainBarY},
  {"start button","textColor",KPlain.white},
  {"start menu","x",0},
  {"start menu","y",KPlainBarY-KMenuH},
  {"start menu","itemX",4},
  {"start menu","itemY",KMenuItemY},
  {"start menu","itemHeight",KMenuItemH},
  {"folderup btn","x",2},
  {"folderup btn","y",2},
  {"folderup btn","w",40},
  {"disk icon","x",238},
  {"disk icon","y",174},
  {"main list","textColor",KPlain.grey},
  {"main list","textColorHilight",KPlain.white},
  {"main list","selectionBarColor1",KPlain.bar},
  {"main list","selectionBarColor2",KPlain.bar},
  {"folder text","color",KPlain.grey},
  {"big clock","x",KClockX},
  {"big clock","y",KClockY},
  {"big clock","show",1},
  {"am pm","x",KClockX+88},
  {"am pm","y",KClockY+40},
  {"am pm","show",1},
  {"am pm","color",KPlain.brown},
  {"calendar month","x",KMonthX},
  {"calendar month","y",KMonthY},
  {"calendar month","show",1},
  {"calendar year","x",KMonthX+3*KYearW},
  {"calendar year","y",KMonthY},
  {"calendar year","show",1},
  {"calendar day","x",KDayX},
  {"calendar day","y",KDayY},
  {"calendar day","dw",KDayDX},
  {"calendar day","dh",KDayDY},
  {"calendar day","highlightColor",KPlain.button},
  {"calendar day","show",1},
  {"rom info window","w",220},
};

static bool plainSettings(CIniFile& aIni,const std::string& aFileName)
{
  if(aFileName==SFN_USER_CUSTOM)
  {
    aIni.SetInt("user name","x",8);
    aIni.SetInt("user name","y",4);
    aIni.SetInt("user name","color",KPlain.grey);
    aIni.SetInt("user name","show",1);
    return true;
  }
  if(aFileName!=SFN_UI_SETTINGS) return false;
  for(size_t ii=0;ii<sizeof(KSettings)/sizeof(KSettings[0]);++ii) aIni.SetInt(KSettings[ii].section,KSettings[ii].item,KSettings[ii].value);
  aIni.SetString("start button","text","ini"); //from the language
  return true;
}

void usePlainSkin()
{
  missingIniFile=plainSettings;
  missingPicture=plainPicture;
}

bool isPlainSkin()
{
  return missingPicture==plainPicture;
}
