/*
    states.cpp - woodStates.bin: makes the file for save states and the in-game menu, as the menu of Wood does.
    The work is in akmenu4/arm9/source/statefile.cpp and cheatundo.cpp, here is only what they need. See ../README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "states.h"
#include "statefile.h"
#include "inifile.h"
#include "uisettings.h"
#include "../../akloader/patches/rts/rts.h"
#include "../../akloader/patches/rts/font.h"
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/iosupport.h>

const char* gCheatFile;

// it never ends, so nothing has to be cleaned up
extern "C" {void* __dso_handle=NULL;int __aeabi_atexit(void*,void (*)(void*),void*) {return 0;}}

cGlobalSettings& gs() {static cGlobalSettings settings;return settings;}
cProgressWnd& progressWnd() {static cProgressWnd window;return window;}

// ---- screen: the loader shows one of two pictures with "Loading", so everything is drawn in both
static void Fill(s32 aX,s32 aY,s32 aW,s32 aH,u32 aColor)
{
  for(s32 yy=aY;yy<aY+aH;++yy) for(s32 xx=aX;xx<aX+aW;++xx)
    ((vu16*)0x06000000)[yy*256+xx]=((vu16*)0x06020000)[yy*256+xx]=aColor|0x8000;
}

static void Text(s32 aY,const char* aText,u32 aColor,s32 aCenter=128)
{
  s32 x=0;
  for(const char* p=aText;*p;++p) x+=font[*p-32+5].width;
  x=aCenter-x/2;
  for(const char* p=aText;*p;++p)
  {
    const u16* row=font[*p-32+5].row;
    for(s32 yy=0;yy<FONT_HEIGHT;++yy)
      for(s32 xx=0;xx<16;++xx) if(row[yy]&(0x8000>>xx)) Fill(x+xx,aY+yy,1,1,aColor);
    x+=font[*p-32+5].width;
  }
}

enum {KBarX=28,KBarY=140,KBarW=200,KBarH=8,KTextY=116};

void cProgressWnd::show()
{
  iVisible=true;
  Text(KTextY,"Making the file for save states.",RGB15(31,31,31));
  Fill(KBarX-2,KBarY-2,KBarW+4,KBarH+4,RGB15(31,31,31));
  Fill(KBarX-1,KBarY-1,KBarW+2,KBarH+2,0);
}

void cProgressWnd::setPercent(u32 aPercent)
{
  if(iVisible) Fill(KBarX,KBarY,(aPercent>100?100:aPercent)*KBarW/100,KBarH,RGB15(31,31,0));
}

static void Clear() {Fill(0,KTextY,256,KBarY+KBarH+2-KTextY,0);}

// ---- parts of files.cpp, globalsettings.cpp and cheatwnd.cpp of the menu
bool getDiskSpaceInfo(const std::string&,u64& aTotal,u64& aUsed,u64& aFree)
{
  uint32_t size,all,clusters;
  if(!ELM_ClusterSizeFromDisk(0,&size)||!ELM_ClustersFromDisk(0,&all)||!ELM_FreeClustersFromDisk(0,&clusters)) return false;
  aTotal=(u64)all*size;aFree=(u64)clusters*size;aUsed=aTotal-aFree;
  return true;
}

static bool IsSkin(const std::string& aName)
{
  struct stat st;
  return !aName.empty()&&'.'!=aName[0]&&0==stat((SFN_UI_DIRECTORY+aName+"/uisettings.ini").c_str(),&st);
}

static void FindSkin()
{
  CIniFile ini(SFN_GLOBAL_SETTINGS);
  gs().uiName=ini.GetString("system","uiName","zelda");
  if(!IsSkin(gs().uiName)) gs().uiName="ACE"; // without files the colors are still there
}

static u32 crc32(const u8* p,size_t len)
{
  u32 crc=-1;
  while(len--)
  {
    crc^=*p++;
    for(int ii=0;ii<8;++ii) crc=(crc>>1)^((crc&1)?0xedb88320:0);
  }
  return crc;
}

struct SDatIndex {u32 code,crc;u64 offset;};

static void FindCheats(SStates* aStates,const u8* aHeader)
{
  int f=open(aStates->cheatFile,O_RDONLY);
  if(f<0) return;
  char header[12];
  const u32 size=lseek(f,0,SEEK_END);
  lseek(f,0,SEEK_SET);
  if(read(f,header,12)==12&&!memcmp(header,"R4 CheatCode",12))
  {
    u32 code;
    memcpy(&code,aHeader+12,4);
    const u32 crc=crc32(aHeader,512);
    static SDatIndex index[513];
    const u32 step=512*sizeof(SDatIndex);
    for(u32 position=0x100;;position+=step) // one more than a step is read: the next game shows the end of this one
    {
      memset(index,0,sizeof(index));
      if(lseek(f,position,SEEK_SET)!=(off_t)position||read(f,index,sizeof(index))<=0) break;
      u32 ii=0;
      while(ii<512&&index[ii].offset&&(index[ii].code!=code||index[ii].crc!=crc)) ++ii;
      if(ii==512) continue;
      if(index[ii].offset)
      {
        const u32 end=index[ii+1].offset?(u32)index[ii+1].offset:size;
        if(end>index[ii].offset&&end<=size) {aStates->cheatOffset=index[ii].offset;aStates->cheatSize=end-aStates->cheatOffset;}
      }
      break;
    }
  }
  close(f);
}

static bool HasSelected(const SStates* aStates)
{
  if(!aStates->cheatSize||aStates->cheatSize>0x100000) return false;
  int f=open(aStates->cheatFile,O_RDONLY);
  if(f<0) return false;
  u8* data=(u8*)malloc(aStates->cheatSize+4);
  bool res=false;
  if(data&&lseek(f,aStates->cheatOffset,SEEK_SET)>=0&&read(f,data,aStates->cheatSize)==(ssize_t)aStates->cheatSize)
  {
    #define WORD(p) (*(const u32*)(data+(p)))
    const u32 size=aStates->cheatSize&~3;
    u32 pos=0;
    while(pos<size&&data[pos]) ++pos;
    pos=(pos+4)&~3;
    const u32 all=pos+36<=size?WORD(pos)&0x0fffffff:0;
    pos+=36;
    for(u32 ii=0;ii<all&&pos+4<=size&&!res;++ii)
    {
      const u32 head=WORD(pos);
      if((head>>28)&1) // folder
      {
        pos+=4;
        for(u32 jj=0;jj<2;++jj) {while(pos<size&&data[pos]) ++pos;++pos;}
        pos=(pos+3)&~3;
      }
      else {res=head>>24;pos+=((head&0x00ffffff)+1)*4;}
    }
    #undef WORD
  }
  free(data);
  close(f);
  return res;
}

// ---- settings: SELECT was held when the game was started
static u32 Keys() {return ~REG_KEYINPUT&0x3ff;}

static void ShowChoice(bool aOn)
{
  for(u32 ii=0;ii<2;++ii)
  {
    const bool selected=aOn==(0==ii);
    const s32 x=ii?136:56;
    Fill(x,80,64,20,selected?RGB15(31,31,0):RGB15(6,6,6));
    Text(84,ii?"Off":"On",selected?0:RGB15(20,20,20),x+32);
  }
}

static bool StatesOn(CIniFile& aIni)
{
  aIni.RenameItem("system","savestates","rts"); //its name up to 1.1
  return aIni.GetInt("system","rts",0)&&aIni.GetInt("system","softreset",1);
}

static void Settings()
{
  const u32 size=256*192;
  u16* old=(u16*)malloc(size*4); // the picture with "Loading" comes back after it
  if(!old) return;
  vu16* const screen[2]={(vu16*)0x06000000,(vu16*)0x06020000};
  for(u32 ii=0;ii<2;++ii) for(u32 jj=0;jj<size;++jj) old[ii*size+jj]=screen[ii][jj];
  Fill(0,0,256,192,0);
  CIniFile ini(SFN_GLOBAL_SETTINGS);
  const bool before=StatesOn(ini);
  bool on=before;
  Text(20,"Wood Loader settings",RGB15(31,31,0));
  Text(56,"Real Time Save and in-game menu",RGB15(31,31,31));
  ShowChoice(on);
  Text(112,"In a game, L + R + SELECT opens the menu.",RGB15(20,20,20));
  Text(126,"Every game needs 30 MB on the memory card.",RGB15(20,20,20));
  Text(162,"LEFT / RIGHT: change     A: OK     B: Cancel",RGB15(31,31,31));
  for(u32 last=Keys();;)
  {
    swiWaitForVBlank();
    const u32 now=Keys(),down=now&~last;
    last=now;
    if(down&(KEY_LEFT|KEY_RIGHT)) {on=down&KEY_LEFT;ShowChoice(on);}
    if(down&KEY_B) {on=before;break;}
    if(down&KEY_A) break;
  }
  if(on!=before)
  {
    ini.SetInt("system","rts",on);
    if(on) ini.SetInt("system","softreset",1); // the in-game menu needs it
    if(!ini.SaveIniFile(SFN_GLOBAL_SETTINGS))
    {
      Fill(0,56,256,136,0);
      Text(84,"The settings could not be saved.",RGB15(31,31,31));
      for(u32 ii=0;ii<180;++ii) swiWaitForVBlank();
    }
  }
  while(Keys()) swiWaitForVBlank(); // not for the game
  for(u32 ii=0;ii<2;++ii) for(u32 jj=0;jj<size;++jj) screen[ii][jj]=old[ii*size+jj];
  free(old);
}

extern "C" u32 statesMain(SStates* aStates)
{
  if(ELM_Mount()&1) return 0;
  gCheatFile=aStates->cheatFile;
  if(aStates->ask)
  {
    Settings();
    CIniFile ini(SFN_GLOBAL_SETTINGS);
    if(!StatesOn(ini)) {ELM_Unmount();return 0;}
  }
  u32 res=0;
  u8 header[512];
  int f=open(aStates->game,O_RDONLY);
  if(f>=0)
  {
    const bool good=read(f,header,sizeof(header))==(ssize_t)sizeof(header);
    close(f);
    if(good&&3!=header[0x12]) // not for games which are only for DSi
    {
      FindSkin();
      uiSettings().loadSettings();
      while(StateFileRestart()) ; // of a game before, this one is started by the menu
      FindCheats(aStates,header);
      u32 offset=aStates->cheatOffset;
      if(!aStates->cheatCount&&HasSelected(aStates)) {offset=RTS_CHEATS_OFF;aStates->cheatSize=0;} // turned off in the menu
      res=PrepareStateFile(aStates->game,aStates->save,offset,aStates->cheatSize);
      if(progressWnd().isVisible()) Clear();
      if(!res)
      {
        Text(KTextY,"No save states for this start:",RGB15(31,31,31));
        Text(KTextY+14,"they need 30 MB of free space in few pieces.",RGB15(31,31,31));
        for(u32 ii=0;ii<180;++ii) swiWaitForVBlank();
        Clear();
      }
    }
  }
  ELM_Unmount();
  return res;
}
