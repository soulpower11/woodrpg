/*
    statefile.cpp - file for save states of a game, see akloader/patches/rts

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#if defined(_STORAGE_ace3dsp)
#include "plainskin.h"
#include "statefile.h"
#if defined(_STORAGE_ncard)
#include "ncard.h"
#include "ncardlauncher.h"
#endif
#include "savefiles.h"
#include "cheatundo.h"
#include "globalsettings.h"
#include "systemfilenames.h"
#include "inifile.h"
#include "bmp15.h"
#include "fontfactory.h"
#include "ui.h"
#include "../../../akloader/patches/rts/rts.h"
#include "rts_engine_bin.h"
#if defined(_STORAGE_ncard)
#include "rts_engine_low_bin.h"
#endif
#include "progresswnd.h"
#include "language.h"
#include <elm.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <sys/stat.h>

#define FOLDER "fat0:/__rpg/rts"
#define SETTINGS FOLDER"/settings.bin"

static union {SRtsFile file;SRtsInfo info;SRtsCheats cheats;SRtsTheme theme;SRtsSettings settings;SRtsSaveMap saves;SRtsBackup backup;u8 bytes[512];} gSector;

#if defined(_STORAGE_ncard)
static u8* gMemory=NULL; //a new file is made here first
enum {KMemory=RTS_SHARED_PARTS*16*1024};
#endif

static bool Write(int aFile,u32 aSector,const void* aData,u32 aSize)
{
#if defined(_STORAGE_ncard)
  if(aSector>=RTS_THEME_SECTOR) aSector-=RTS_FILE_SKIP; //the code of the game is in the other file
  if(gMemory)
  {
    if(aSector*512+aSize>KMemory) return false;
    memcpy(gMemory+aSector*512,aData,aSize);
    return true;
  }
#endif
  return lseek(aFile,aSector*512,SEEK_SET)==(off_t)(aSector*512)&&write(aFile,aData,aSize)==(ssize_t)aSize;
}

// Pieces of a file on the card, from the sector aFrom to aTo of the file. Returns the number of sectors, 0 - too many pieces
static u32 Pieces(int aFile,SRtsRun* aRuns,u32& aCount,u32 aFrom,u32 aTo)
{
  uint32_t perCluster=1,cluster=1,expected=0,sector=0;
  ELM_SectorsPerClusterFromHandle(aFile,&perCluster);
  u32 position=0;
  aCount=0;
  while(position<aTo&&0!=(cluster=ELM_GetFAT(aFile,cluster,&sector)))
  {
    const bool first=(position<=aFrom&&aFrom<position+perCluster);
    if(position+perCluster>aFrom&&(first||cluster!=expected))
    {
      if(aCount==RTS_MAX_RUNS) return 0;
      aRuns[aCount].file=position;
      aRuns[aCount].card=sector;
      ++aCount;
    }
    expected=cluster+1;
    position+=perCluster;
  }
  return position;
}

// The engine and the skin are 400 KB and are nearly always there already: they are written only if something has changed.
// Files of the skin are known by name, size and time. 0 is never a result
static const std::string* ThemeFiles(u32& aCount)
{
  static std::string files[ERtsImages+2];
  const std::string now[ERtsImages+2]={SFN_LOWER_SCREEN_BG,SFN_FOLDERUP_BUTTON,SFN_BRIGHTNESS_BUTTON,SFN_BUTTON3,SFN_BUTTON4,
    SFN_FORM_TITLE_L,SFN_FORM_TITLE_R,SFN_SPINBUTTON_L,SFN_SPINBUTTON_R,SFN_STARTMENU_BG,SFN_PROGRESS_WND_BG,SFN_PROGRESS_BAR_BG,
    SFN_FORM_TITLE_M,SFN_UI_SETTINGS};
  aCount=ERtsImages+2;
  for(u32 ii=0;ii<aCount;++ii) files[ii]=now[ii];
  return files;
}

static void Add(u32* aSum,const void* aData,u32 aSize)
{
  const u8* p=(const u8*)aData;
  while(aSize--) {aSum[0]=(aSum[0]^*p)*16777619;aSum[1]=aSum[1]*31+*p++;}
}

// Look for a memory card without the folder of the skin, see plainskin.h. The only picture is made here: a bar with the START button.
static bool HasSkin(void)
{
  struct stat st;
  return stat((SFN_UI_SETTINGS).c_str(),&st)==0;
}

static void PlainColors(SRtsTheme& t)
{
  t.formFrame=KPlain.frame;t.formBody=KPlain.body;t.formText=KPlain.brown;t.formTitle=KPlain.grey;t.buttonText=KPlain.grey;
  t.spinNormal=KPlain.button;t.spinFocus=KPlain.focus;t.spinFrame=KPlain.frame;t.spinText=KPlain.grey;t.spinHigh=KPlain.white;
  t.listBar1=t.listBar2=t.popBar=t.mainBar1=t.mainBar2=KPlain.bar;
  t.listText=t.popText=t.mainText=t.folderColor=KPlain.grey;
  t.listHigh=t.popHigh=t.mainHigh=t.startColor=KPlain.white;
  for(u32 ii=0;ii<16;++ii) t.title[ii]=KPlain.frame;
  t.folderX=8;
  t.startX=0;t.startY=KPlainBarY+1;t.startW=KPlainStartW;t.startH=192-KPlainBarY;
  t.menuX=0;t.menuY=KPlainBarY-(t.itemY*2+4*t.itemH); // stands on the button, height as in startMenu() of patches/rts/menu.c
}

static bool PlainPicture(int aFile,SRtsTheme& t)
{
  u16* pixels=new u16[256*192];
  for(u32 y=0;y<192;++y) for(u32 x=0;x<256;++x)
    pixels[y*256+x]=0x8000|(y<KPlainBarY?KPlain.body:x<KPlainStartW?KPlain.bar:KPlain.frame);
  const bool res=Write(aFile,RTS_THEME_SECTOR+1,pixels,256*192*2);
  delete[] pixels;
  t.image[ERtsLower].w=256;t.image[ERtsLower].h=192;t.image[ERtsLower].sector=1;
  return res;
}

static void AddFile(u32* aSum,const std::string& aName)
{
  struct stat st;
  u32 known[2]={0,0};
  if(stat(aName.c_str(),&st)==0) {known[0]=st.st_size;known[1]=st.st_mtime;}
  Add(aSum,aName.c_str(),aName.size()+1);
  Add(aSum,known,sizeof(known));
}

static void Content(u32* aSum)
{
  aSum[0]=0x811c9dc5;aSum[1]=1;
  Add(aSum,rts_engine_bin,rts_engine_bin_size);
#if defined(_STORAGE_ncard)
  Add(aSum,rts_engine_low_bin,rts_engine_low_bin_size);
#endif
  u32 count;
  const std::string* files=ThemeFiles(count);
  for(u32 ii=0;ii<count;++ii) AddFile(aSum,files[ii]);
  if(!uis().font.empty())
  {
    AddFile(aSum,SFN_UI_CURRENT_DIRECTORY+uis().font);
    AddFile(aSum,SFN_FONTS_DIRECTORY+uis().font);
  }
  if(!HasSkin()) Add(aSum,&KPlain,sizeof(KPlain));
  if(!aSum[0]) aSum[0]=1;
}

static bool ReadIndex(int aFile) {return lseek(aFile,0,SEEK_SET)==0&&read(aFile,&gSector,512)==512;}
static u32 gContent[2]; //goes into the index

static bool WriteIndex(int aFile,u32 aSlots,u32 aSaveSectors=0)
{
  const u32 size=aSaveSectors?RTS_SAVE_END(aSaveSectors):RTS_SLOT_SECTOR+aSlots*RTS_SLOT_SECTORS;
  memset(&gSector,0,sizeof(gSector));
  u32 count;
  if(Pieces(aFile,gSector.file.run,count,0,size)<size) return false;
  if(count>1&&gSector.file.run[1].file<RTS_FIRST_SECTORS) return false;
  gSector.file.magic=RTS_MAGIC;
  gSector.file.version=RTS_VERSION;
  gSector.file.runs=count;
  gSector.file.slots=aSlots;
  gSector.file.content[0]=gContent[0];gSector.file.content[1]=gContent[1];
  return Write(aFile,0,&gSector,512);
}

// The menu in the game has the font of the skin too. Its letters are a table in the engine, see font.h of patches/rts:
// 5 signs of the buttons, which stay, then 32-126, 160-255 and the arrow down
static void SkinFont(u8* aEngine,u32 aSize)
{
  enum {ESigns=5,ERows=11,ELetters=95+96+1};
  struct SLetter {u16 width,row[ERows];};
  static const SLetter first={10,{0x3e00,0x7f00,0xf780,0xeb80,0xeb80,0xc180,0xdd80,0x7f00,0x3e00,0,0}}; // sign of A
  if(uis().font.empty()||!fontFactory().ofSkin()) return;
  const u32 size=(ESigns+ELetters)*sizeof(SLetter);
  u32 pos=0;
  while(pos+size<=aSize&&memcmp(aEngine+pos,&first,sizeof(first))) pos+=2;
  if(pos+size>aSize) return;
  SLetter* letters=(SLetter*)(aEngine+pos)+ESigns;
  u16 width,rows[16];
  s32 base=9; // as in the font which is there. Higher letters stand lower, up to the last row
  if(font().Rows('H',16,16,&width,rows))
  {
    s32 top=0;
    while(top<16&&!rows[top]) ++top;
    if(16-top>base) base=16-top<ERows?16-top:ERows;
  }
  for(u32 ii=0;ii<ELetters;++ii)
  {
    const u32 code=ii<95?32+ii:ii<95+96?160+ii-95:0x2193;
    font().Rows(code,base,ERows,&letters[ii].width,letters[ii].row);
  }
}

static bool WriteEngine(int aFile)
{
  const u32 size=RTS_ENGINE_SECTORS*512;
  u8* buffer=new u8[size];
  memset(buffer,0,size);
  decompress(rts_engine_bin,buffer,LZ77); //packed by lz.py
  SkinFont(buffer,size);
  bool res=Write(aFile,RTS_ENGINE_SECTOR,buffer,size);
#if defined(_STORAGE_ncard)
  memset(buffer,0,size);
  decompress(rts_engine_low_bin,buffer,LZ77);
  SkinFont(buffer,size);
  res=res&&Write(aFile,RTS_ENGINE_LOW,buffer,size);
#endif
  delete[] buffer;
  return res;
}

// Bitmaps, colors and places of the skin
static bool WriteTheme(int aFile)
{
  u32 count;
  const std::string* files=ThemeFiles(count); //images come first
  SRtsTheme t;
  memset(&t,0,sizeof(t));
  u32 sector=1;
  for(u32 ii=0;ii<ERtsImages&&HasSkin();++ii)
  {
    cBMP15 bmp=createBMP15FromFile(files[ii]);
    if(!bmp.valid()) continue;
    const u32 w=bmp.width(),h=bmp.height(),sectors=(w*h*2+511)/512;
    if(ERtsLower==ii?(w!=256||h!=192):(w>256||h>192)) continue;
    if(sector+sectors>RTS_THEME_SECTORS) continue;
    u16* pixels=new u16[sectors*256];
    memset(pixels,0,sectors*512);
    for(u32 y=0;y<h;++y) memcpy(pixels+y*w,(const u8*)bmp.buffer()+y*bmp.pitch(),w*2);
    const bool res=Write(aFile,RTS_THEME_SECTOR+sector,pixels,sectors*512);
    delete[] pixels;
    if(!res) return false;
    t.image[ii].w=w;t.image[ii].h=h;t.image[ii].sector=sector;
    sector+=sectors;
  }
  const cUISettings& u=uis();
  t.formFrame=u.formFrameColor;t.formBody=u.formBodyColor;t.formText=u.formTextColor;t.formTitle=u.formTitleTextColor;t.buttonText=u.buttonTextColor;
  t.spinNormal=u.spinBoxNormalColor;t.spinFocus=u.spinBoxFocusColor;t.spinFrame=u.spinBoxFrameColor;t.spinText=u.spinBoxTextColor;t.spinHigh=u.spinBoxTextHighLightColor;
  t.listBar1=u.listViewBarColor1;t.listBar2=u.listViewBarColor2;t.listText=u.listTextColor;t.listHigh=u.listTextHighLightColor;
  t.popText=u.popMenuTextColor;t.popHigh=u.popMenuTextHighLightColor;t.popBar=u.popMenuBarColor;
  cBMP15 title=createBMP15FromFile(SFN_FORM_TITLE_M);
  for(u32 ii=0;ii<16;++ii) t.title[ii]=title.valid()&&ii<title.height()?((const u16*)((const u8*)title.buffer()+ii*title.pitch()))[0]:u.formFrameColor;
  // same defaults as in mainwnd.cpp, mainlist.cpp and startmenu.cpp
  CIniFile ini(SFN_UI_SETTINGS);
  t.mainText=ini.GetInt("main list","textColor",RGB15(7,7,7));
  t.mainHigh=ini.GetInt("main list","textColorHilight",RGB15(31,0,31));
  t.mainBar1=ini.GetInt("main list","selectionBarColor1",RGB15(16,20,24));
  t.mainBar2=ini.GetInt("main list","selectionBarColor2",RGB15(20,25,0));
  t.mainOpacity=ini.GetInt("main list","selectionBarOpacity",100);
  if(t.mainOpacity>100) t.mainOpacity=100;
  t.folderColor=ini.GetInt("folder text","color",0);
  t.folderX=ini.GetInt("folder text","x",20);t.folderY=ini.GetInt("folder text","y",2);
  t.upX=ini.GetInt("folderup btn","x",0);t.upY=ini.GetInt("folderup btn","y",2);
  t.lightX=ini.GetInt("brightness btn","x",240);t.lightY=ini.GetInt("brightness btn","y",1);
  t.startX=ini.GetInt("start button","x",0);t.startY=ini.GetInt("start button","y",172);
  t.startW=ini.GetInt("start button","w",48);t.startH=ini.GetInt("start button","h",10);
  t.startColor=ini.GetInt("start button","textColor",0x7fff);
  t.startText=ini.GetInt("start button","show",1)&&""!=ini.GetString("start button","text","START");
  t.menuX=ini.GetInt("start menu","x",0);t.menuY=ini.GetInt("start menu","y",32);
  t.itemX=ini.GetInt("start menu","itemX",4);t.itemY=ini.GetInt("start menu","itemY",12);
  t.itemH=ini.GetInt("start menu","itemHeight",16);t.itemW=ini.GetInt("start menu","itemWidth",0);t.barLeft=ini.GetInt("start menu","barLeft",2);
  t.spinWidth=ini.GetInt("setting window","spinBoxWidth",108);
  if(!HasSkin()) {PlainColors(t);if(!PlainPicture(aFile,t)) return false;}
  memset(&gSector,0,sizeof(gSector));
  gSector.theme=t;
  return Write(aFile,RTS_THEME_SECTOR,&gSector,512);
}

#if defined(_STORAGE_ncard)
static std::string BaseName(const std::string& aRomPath)
{
  std::string name=aRomPath.substr(aRomPath.find_last_of('/')+1);
  const size_t dot=name.find_last_of('.');
  if(name.npos!=dot) name.resize(dot);
  return name;
}

// The program and the skin of the in-game menu, one file for all games
static bool MenuFile(void)
{
  enum {KSpace=256*1024};
  u32 content[2];
  Content(content);
  int f=open(NCARD_MENU_FILE,O_RDWR|O_CREAT);
  if(f<0) return false;
  const off_t old=lseek(f,0,SEEK_END);
  if(old==KMemory&&ReadIndex(f)&&gSector.file.magic==RTS_MAGIC&&gSector.file.version==RTS_VERSION&&!memcmp(gSector.file.content,content,sizeof(content)))
  {
    close(f);
    return true;
  }
  if(old) //a new file has its size only when it is complete
  {
    close(f);
    unlink(NCARD_MENU_FILE);
    f=open(NCARD_MENU_FILE,O_RDWR|O_CREAT);
    if(f<0) return false;
  }
  // Each write into a block which is already written copies this block, so all of it is written once and in order
  void* space=malloc(KSpace); //for the pictures
  u8* memory=space?(u8*)malloc(KMemory):NULL;
  free(space);
  gMemory=memory;
  bool res=true;
  if(memory) memset(memory,0,KMemory);
  else //the slow way
  {
    const u32 part=16*1024;
    u8* zero=new u8[part];
    memset(zero,0,part);
    for(u32 pos=0;res&&pos<KMemory;pos+=part) res=write(f,zero,part)==(ssize_t)part;
    delete[] zero;
  }
  res=res&&WriteEngine(f)&&WriteTheme(f);
  memset(&gSector,0,sizeof(gSector));
  gSector.file.magic=RTS_MAGIC;
  gSector.file.version=RTS_VERSION;
  gSector.file.runs=1;
  gSector.file.content[0]=content[0];gSector.file.content[1]=content[1];
  res=res&&Write(f,0,&gSector,512);
  gMemory=NULL;
  if(memory)
  {
    res=res&&write(f,memory,KMemory)==(ssize_t)KMemory;
    free(memory);
  }
  if(close(f)!=0) res=false;
  if(!res) unlink(NCARD_MENU_FILE);
  return res;
}

// Only if it is different, each write wears the chip
static bool Update(int aFile,u32 aSector,const void* aData)
{
  const off_t place=(aSector-RTS_INFO_SECTOR)*512;
  if(lseek(aFile,place,SEEK_SET)==place&&read(aFile,&gSector,512)==512&&!memcmp(&gSector,aData,512)) return true;
  return lseek(aFile,place,SEEK_SET)==place&&write(aFile,aData,512)==512;
}

// N-Card: only what the in-game menu reads. The loader writes the code of the game into the rest of the file, see stateParts()
std::string NCardStateFile(const std::string& aRomPath,u32 aCheatOffset,u32 aCheatSize,u32 aSettings)
{
  enum {KFirst=(RTS_SLOT_SECTOR-RTS_INFO_SECTOR)*512};
  const std::string name=BaseName(aRomPath);
  const std::string path=FOLDER"/"+name+".rts";
  union {SRtsInfo i;u8 bytes[512];} info;
  memset(&info,0,sizeof(info));
  strncpy(info.i.name,name.c_str(),sizeof(info.i.name)-1);
  info.i.cheatStart=aCheatOffset;info.i.cheatSize=aCheatSize;
  if(aSettings) {info.i.settingsCard=aSettings;info.i.saves=ncardBlockSize();}
  mkdir(FOLDER,0777);
  if(!MenuFile()) return "";
  int f=open(path.c_str(),O_RDWR|O_CREAT);
  if(f<0) return "";
  bool res=true;
  const off_t old=lseek(f,0,SEEK_END),size=NCardStateSize();
  const off_t undo=RTS_UNDO_FILE*512;
  // Files of older versions have the program there
  if(!(old>=size&&lseek(f,undo,SEEK_SET)==undo&&read(f,&gSector,512)==512&&((const SRtsUndoHeader*)&gSector)->magic==RTS_UNDO_MAGIC))
  {
    if(old)
    {
      close(f);
      unlink(path.c_str());
      f=open(path.c_str(),O_RDWR|O_CREAT);
      if(f<0) return "";
    }
    u8* first=new u8[KFirst];
    memset(first,0,KFirst);
    memcpy(first,&info,512);
    ((SRtsUndoHeader*)(first+undo))->rules=RTS_UNDO_RULES;
    ((SRtsUndoHeader*)(first+undo))->magic=RTS_UNDO_MAGIC; //no cheats, see WriteCheatUndo()
    res=write(f,first,KFirst)==(ssize_t)KFirst;
    delete[] first;
    res=res&&lseek(f,size,SEEK_SET)==size&&fsync(f)==0&&lseek(f,0,SEEK_END)==size; //only takes its space
  }
  res=res&&Update(f,RTS_INFO_SECTOR,&info)&&WriteCheatUndo(f,aRomPath,aCheatOffset,aCheatSize);
  if(close(f)!=0) res=false;
  if(!res) unlink(path.c_str());
  return res?path:"";
}

bool PrepareStateFile(const std::string& aRomPath,const std::string& aSaveName,u32 aCheatOffset,u32 aCheatSize) {return false;}
u32 StateFileNew(const std::string& aRomPath,u32 aSaveSize) {return 0;}
void WriteStateBackup(const std::string& aRomPath,const std::string& aSaveName) {}
std::string StateFile(const std::string& aRomPath)
{
  const std::string path=FOLDER"/"+BaseName(aRomPath)+".rts";
  struct stat st;
  return 0==stat(path.c_str(),&st)?path:"";
}
void InGameSettings(u8* aValues)
{
  memset(aValues,0,EIgmCount);
  aValues[EIgmMenu]=NCardReadMenuKey();
}
bool SetInGameSettings(const u8* aValues) {return NCardWriteMenuKey(aValues[EIgmMenu]);}
bool StateFileRestart(void) //"Reset" in the game leaves two words in memory
{
  vu32* words=(vu32*)(RTS_RESTART+0x400000); //without cache
  const bool res=RTS_MAGIC==words[0]&&words[1]==~RTS_MAGIC;
  words[0]=words[1]=0;
  return res;
}
#else
// The same settings for all games. Returns their sector on the card
static u32 SettingsSector(void)
{
  int f=open(SETTINGS,O_RDWR|O_CREAT);
  if(f<0) return 0;
  if(lseek(f,0,SEEK_END)<512)
  {
    memset(&gSector,0,sizeof(gSector));
    gSector.settings.magic=RTS_MAGIC;
    if(!Write(f,0,&gSector,512)) {close(f);return 0;}
  }
  close(f);
  f=open(SETTINGS,O_RDONLY);
  if(f<0) return 0;
  uint32_t sector=0;
  if(!ELM_GetFAT(f,1,&sector)) sector=0;
  close(f);
  return sector;
}

static bool WriteInfo(int aFile,const std::string& aRomPath,u32 aCheatOffset,u32 aCheatSize,bool aSaves)
{
  SRtsInfo info;
  memset(&info,0,sizeof(info));
  info.settingsCard=SettingsSector();
  info.saves=aSaves;
  if(!info.settingsCard) return false;
  std::string name=aRomPath.substr(aRomPath.find_last_of('/')+1);
  const size_t dot=name.find_last_of('.');
  if(name.npos!=dot) name.resize(dot);
  strncpy(info.name,name.c_str(),sizeof(info.name)-1);
  memset(&gSector,0,sizeof(gSector));
  if(!aCheatSize) info.cheatStart=aCheatOffset;
  else
  {
    int f=open(SFN_CHEATS,O_RDONLY);
    if(f>=0)
    {
      u32 count;
      const u32 to=(aCheatOffset+aCheatSize+511)/512;
      if(Pieces(f,gSector.cheats.run,count,aCheatOffset/512,to)>=to)
      {
        gSector.cheats.runs=count;
        info.cheatStart=aCheatOffset;
        info.cheatSize=aCheatSize;
      }
      close(f);
    }
  }
  if(!Write(aFile,RTS_CHEAT_SECTOR,&gSector,512)) return false;
  memset(&gSector,0,sizeof(gSector));
  gSector.info=info;
  return Write(aFile,RTS_INFO_SECTOR,&gSector,512);
}

static bool EnoughSpace(u32 aSize)
{
  u64 total,used,space;
  return getDiskSpaceInfo("fat0:/",total,used,space)&&space>aSize+0x100000;
}

// Free space of a used card is in many pieces. Next attempts go on with the same window, the bar never goes back
static u32 gPercent=0;    // what the bar shows
static u32 gPercentFrom=0;  // where it was at the start of this attempt
static bool gLastAttempt=false;
static bool gPieces=false; // the last attempt has stopped because of pieces

static bool GoodPieces(int aFile,u32 aSectors)
{
  static SRtsRun run[RTS_MAX_RUNS];
  u32 count;
  fsync(aFile); //the table is read from the card
  gPieces=Pieces(aFile,run,count,0,aSectors)<aSectors||(count>1&&run[1].file<RTS_FIRST_SECTORS);
  return !gPieces;
}

// Takes place on the card for the file, with progress: it is long for 30 MB.
// The window can be there already with the save file, then the same bar goes on after aSaveSectors
static bool Grow(int aFile,u32 aSectors,u32 aSaveSectors)
{
  memset(&gSector,0,sizeof(gSector));
  const u32 step=2048,from=lseek(aFile,0,SEEK_END)/512;
  if(from>=aSectors) return true;
  const u32 before=progressWnd().isVisible()?aSaveSectors:0;
  if(!progressWnd().isVisible())
  {
    progressWnd().setTipText(LANGDEF("progress window","creating states",LANG("progress window","processing save")));
    progressWnd().show();
  }
  bool res=true;
  for(u32 ii=from;res&&ii<aSectors;)
  {
    gPercent=std::max(gPercent,gPercentFrom+(before+ii-from)*(100-gPercentFrom)/(before+aSectors-from));
    progressWnd().setPercent(gPercent);
    ii=std::min(ii+step,aSectors);
    res=Write(aFile,ii-1,&gSector,512)&&(gLastAttempt||GoodPieces(aFile,ii));
  }
  if(res) progressWnd().setPercent(100);
  return res; //the window stays, there can be one more attempt
}

// Size of the save file in sectors, 0 - states are without it
static u32 SaveSectors(const std::string& aSaveName)
{
  struct stat st;
  if(aSaveName.empty()||stat(aSaveName.c_str(),&st)!=0) return 0;
  const u32 sectors=st.st_size/512;
  return (sectors>RTS_SAVE_MAX||st.st_size%512)?0:sectors;
}

// Makes the file big enough. Memory of slots is not cleared, only headers: slots are empty
static bool Extend(int aFile,u32 aSaveSectors)
{
  memset(&gSector,0,sizeof(gSector));
  lseek(aFile,0,SEEK_SET);
  read(aFile,&gSector,512);
  const off_t size=lseek(aFile,0,SEEK_END);
  if(gSector.file.magic==RTS_MAGIC&&gSector.file.version==RTS_VERSION&&size>=(off_t)RTS_SMALL_SECTORS*512)
  {
    // states of a file without the slot for quick keys stay, also when there is no place for one more
    memset(&gSector,0,sizeof(gSector));
    if(size<(off_t)RTS_FILE_SECTORS*512&&EnoughSpace(RTS_FILE_SECTORS*512-size)&&Write(aFile,RTS_SLOT_SECTOR+RTS_QUICK_SLOT*RTS_SLOT_SECTORS,&gSector,512)) Write(aFile,RTS_FILE_SECTORS-1,&gSector,512);
    return true;
  }
  memset(&gSector,0,sizeof(gSector));
  if(!Write(aFile,0,&gSector,512)) return false;
  // place for save files too, so there is only one progress window
  const u32 full=RTS_SAVE_END(aSaveSectors);
  if(aSaveSectors&&EnoughSpace(full*512))
  {
    if(!Grow(aFile,full,aSaveSectors)||!Write(aFile,RTS_BACKUP_SECTOR,&gSector,512)) return false;
  }
  else if(!Grow(aFile,RTS_FILE_SECTORS,aSaveSectors)) return false;
  for(u32 ii=0;ii<RTS_SLOTS;++ii) if(!Write(aFile,RTS_SLOT_SECTOR+ii*RTS_SLOT_SECTORS,&gSector,512)) return false;
  return true;
}

// A load of a state replaces the save file. The one before it is written to a file here
static void WriteBackup(int aFile,const std::string& aSaveName)
{
  if(aSaveName.empty()||lseek(aFile,0,SEEK_END)<(off_t)RTS_SAVE_DATA*512) return;
  lseek(aFile,RTS_BACKUP_SECTOR*512,SEEK_SET);
  if(read(aFile,&gSector,512)!=512) return;
  SRtsBackup backup=gSector.backup;
  if(backup.magic!=RTS_MAGIC||!backup.pending||!backup.sectors||backup.sectors>RTS_SAVE_MAX) return;
  const u32 part=64;
  u8* buffer=new u8[part*512];
  int f=open((aSaveName+".bak").c_str(),O_RDWR|O_CREAT|O_TRUNC);
  bool res=f>=0;
  for(u32 ii=0;res&&ii<backup.sectors;ii+=part)
  {
    const ssize_t size=std::min(part,backup.sectors-ii)*512;
    res=lseek(aFile,(RTS_SAVE_DATA+ii)*512,SEEK_SET)>=0&&read(aFile,buffer,size)==size&&write(f,buffer,size)==size;
  }
  if(f>=0) close(f);
  delete[] buffer;
  if(!res) return;
  CopyDate(aSaveName,aSaveName+".bak");
  memset(&gSector,0,sizeof(gSector));
  backup.pending=0;
  gSector.backup=backup;
  Write(aFile,RTS_BACKUP_SECTOR,&gSector,512);
}

// Place for the save file in each slot. Returns its size in sectors, 0 - states are without it
static u32 ExtendSaves(int aFile,const std::string& aSaveName)
{
  const u32 sectors=SaveSectors(aSaveName);
  if(!sectors) return 0;
  const off_t size=lseek(aFile,0,SEEK_END),end=(off_t)RTS_SAVE_END(sectors)*512;
  if(size<(off_t)RTS_FILE_SECTORS*512) return 0;
  if(size>=end) return sectors;
  if(!EnoughSpace(end-size)) return 0;
  memset(&gSector,0,sizeof(gSector));
  if(size<(off_t)RTS_SAVE_DATA*512&&!Write(aFile,RTS_BACKUP_SECTOR,&gSector,512)) return 0;
  return Grow(aFile,RTS_SAVE_END(sectors),sectors)?sectors:0;
}

static bool WriteSaveMap(int aFile,const std::string& aSaveName,u32 aSectors)
{
  int f=open(aSaveName.c_str(),O_RDONLY);
  if(f<0) return false;
  memset(&gSector,0,sizeof(gSector));
  u32 count;
  const bool res=Pieces(f,gSector.saves.run,count,0,aSectors)>=aSectors;
  close(f);
  gSector.saves.sectors=aSectors;
  gSector.saves.runs=count;
  return res&&Write(aFile,RTS_SAVE_SECTOR,&gSector,512);
}

static bool Prepare(const std::string& aName,const std::string& aRomPath,const std::string& aSaveName,u32 aCheatOffset,u32 aCheatSize)
{
  int f=open(aName.c_str(),O_RDWR|O_CREAT);
  if(f<0) return false;
  bool res=Extend(f,SaveSectors(aSaveName));
  const u32 sectors=res?ExtendSaves(f,aSaveName):0;
  close(f); //table of the card is written now
  if(!res) return false;
  f=open(aName.c_str(),O_RDWR);
  if(f<0) return false;
  // States in the file stay, only the first part is written. A file without the right content says so until it is complete
  u32 content[2];
  Content(content);
  const bool same=ReadIndex(f)&&gSector.file.magic==RTS_MAGIC&&gSector.file.version==RTS_VERSION&&gSector.file.content[0]==content[0]&&gSector.file.content[1]==content[1];
  gContent[0]=same?content[0]:0;gContent[1]=same?content[1]:0;
  const bool saves=sectors&&WriteIndex(f,RTS_SLOTS,sectors)&&WriteSaveMap(f,aSaveName,sectors);
  res=(saves||WriteIndex(f,RTS_SLOTS)||WriteIndex(f,RTS_QUICK_SLOT))&&(same||(WriteEngine(f)&&WriteTheme(f)))&&WriteInfo(f,aRomPath,aCheatOffset,aCheatSize,saves)&&WriteCheatUndo(f,aRomPath,aCheatOffset,aCheatSize);
  if(res&&!same)
  {
    fsync(f);
    if(ReadIndex(f)) {gSector.file.content[0]=content[0];gSector.file.content[1]=content[1];Write(f,0,&gSector,512);}
  }
  close(f);
  return res;
}

static bool gRestart=false;

// Older builds have made <game>.nds.rts
static std::string StateName(const std::string& aRomPath,std::string& aOld)
{
  std::string name=FOLDER+aRomPath.substr(aRomPath.find_last_of('/'));
  aOld=name+".rts";
  const size_t dot=name.find_last_of('.');
  if(dot!=name.npos&&dot>name.find_last_of('/')) name.resize(dot);
  return name+".rts";
}

std::string StateFile(const std::string& aRomPath)
{
  std::string old;
  const std::string name=StateName(aRomPath,old);
  struct stat st;
  return 0==stat(name.c_str(),&st)?name:(0==stat(old.c_str(),&st)?old:"");
}

void WriteStateBackup(const std::string& aRomPath,const std::string& aSaveName)
{
  if(gRestart||aSaveName.empty()) return;
  const std::string name=StateFile(aRomPath);
  if(name.empty()) return;
  int f=open(name.c_str(),O_RDWR);
  if(f<0) return;
  WriteBackup(f,aSaveName);
  close(f);
}

u32 StateFileNew(const std::string& aRomPath,u32 aSaveSize)
{
  std::string old;
  const std::string name=StateName(aRomPath,old);
  struct stat st;
  if(gRestart||!aSaveSize||aSaveSize%512||aSaveSize/512>RTS_SAVE_MAX||stat(name.c_str(),&st)==0||stat(old.c_str(),&st)==0) return 0;
  const u32 size=RTS_SAVE_END(aSaveSize/512)*512;
  return EnoughSpace(size+aSaveSize)?size:0;
}

#define BAD_FILES 32 // most of them are small: the first part of the file has to be in one piece
static std::string BadName(u32 anIndex)
{
  std::string name=FOLDER"/bad00.tmp";
  name[name.size()-6]+=anIndex/10;
  name[name.size()-5]+=anIndex%10;
  return name;
}

bool PrepareStateFile(const std::string& aRomPath,const std::string& aSaveName,u32 aCheatOffset,u32 aCheatSize)
{
  if(gRestart) //the same game again, everything is in the file already
  {
    gRestart=false;
    return true;
  }
  std::string old;
  const std::string name=StateName(aRomPath,old);
  mkdir(FOLDER,0777);
  struct stat st;
  if(old!=name&&stat(name.c_str(),&st)!=0) rename(old.c_str(),name.c_str());
  for(u32 ii=0;ii<BAD_FILES;++ii) unlink(BadName(ii).c_str());
  gPercent=gPercentFrom=0;
  gLastAttempt=gPieces=false;
  if(Prepare(name,aRomPath,aSaveName,aCheatOffset,aCheatSize)) return true;
  // Too many pieces. While the bad files are there, next one comes to other place
  bool res=false;
  for(u32 ii=0;!res&&ii<BAD_FILES&&(!ii||gPieces)&&0==rename(name.c_str(),BadName(ii).c_str());++ii)
  {
    gPercentFrom=gPercent;
    gLastAttempt=(BAD_FILES-1==ii);
    gPieces=false;
    res=Prepare(name,aRomPath,aSaveName,aCheatOffset,aCheatSize);
  }
  if(!res) unlink(name.c_str());
  for(u32 ii=0;ii<BAD_FILES;++ii) unlink(BadName(ii).c_str());
  return res;
}

static const u8 KChoices[EIgmCount]={3,2,2,2};

static bool ReadSettings(int aFile)
{
  memset(&gSector,0,sizeof(gSector));
  return read(aFile,&gSector,512)==512&&gSector.settings.magic==RTS_MAGIC;
}

void InGameSettings(u8* aValues)
{
  memset(aValues,0,EIgmCount);
  int f=open(SETTINGS,O_RDONLY);
  if(f<0) return;
  if(ReadSettings(f))
  {
    const SRtsSettings& s=gSector.settings;
    const u8 values[EIgmCount]={s.menu,s.save,s.load,s.ask};
    for(u32 ii=0;ii<EIgmCount;++ii) if(values[ii]<KChoices[ii]) aValues[ii]=values[ii];
  }
  close(f);
}

bool SetInGameSettings(const u8* aValues)
{
  mkdir(FOLDER,0777);
  int f=open(SETTINGS,O_RDWR|O_CREAT,0666);
  if(f<0) return false;
  if(!ReadSettings(f)) memset(&gSector,0,sizeof(gSector));
  SRtsSettings& s=gSector.settings;
  s.magic=RTS_MAGIC;
  s.menu=aValues[EIgmMenu];s.save=aValues[EIgmSave];s.load=aValues[EIgmLoad];s.ask=aValues[EIgmAsk];
  bool res=Write(f,0,&gSector,512);
  if(close(f)) res=false;
  return res;
}

bool StateFileRestart(void)
{
  int f=open(SETTINGS,O_RDWR);
  if(f<0) return false;
  bool res=false;
  memset(&gSector,0,sizeof(gSector));
  if(read(f,&gSector,512)==512&&gSector.settings.magic==RTS_MAGIC&&gSector.settings.restart)
  {
    gSector.settings.restart=0;
    res=Write(f,0,&gSector,512);
  }
  close(f);
  gRestart=res;
  return res;
}
#endif
#endif
