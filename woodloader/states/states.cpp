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
#include "../../akloader/share/nodma.h"
#include <stddef.h>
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

enum {KLeft=12};

static void Text(s32 aY,const char* aText,u32 aColor,s32 aCenter=128) // KLeft: it begins there
{
  s32 x=0;
  for(const char* p=aText;*p;++p) x+=font[*p-32+5].width;
  x=KLeft==aCenter?KLeft:aCenter-x/2;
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

enum {KGlobal=GAME_GLOBAL,KOn=GAME_ON,KOff=GAME_OFF}; // values of "This game"
enum {KStates,KReset,KDma,KSettings};
struct SSetting {u32 all,game;bool on() const {return KGlobal==game?all:KOn==game;}};
static const char* const KNames[KSettings]={"rts","softreset","dma"}; // in globalsettings.ini
static const char* const KTexts[KSettings]={"Real Time Save","Reset in Game","DMA mode"};

static void ShowButton(s32 aX,s32 aY,s32 aW,const char* aText,bool aChosen,bool aRow)
{
  Fill(aX,aY,aW,14,aChosen?(aRow?RGB15(31,31,0):RGB15(13,13,0)):RGB15(6,6,6));
  Text(aY+1,aText,aChosen?(aRow?0:RGB15(31,31,31)):RGB15(20,20,20),aX+aW/2);
}

// Real Time Save needs the reset. The row which was changed last stays, the other setting goes on or off with it
static void Match(u32 aRow,const SSetting* aFrom,SSetting* aTo)
{
  memcpy(aTo,aFrom,sizeof(SSetting)*KSettings);
  SSetting& states=aTo[KStates];
  SSetting& reset=aTo[KReset];
  if(states.all&&!reset.all) {if(aRow%KSettings==KStates) reset.all=true;else states.all=false;}
  if(states.on()&&!reset.on()) {if(aRow==KSettings+KStates) reset.game=KOn;else states.game=KOff;}
}

// aRow: first the settings for all games, then the ones of this game. The last one is not there if the game can not do it
static void ShowChoice(u32 aRow,u32 aRows,const SSetting* aSettings,const SSetting* aBefore)
{
  for(u32 row=0;row<aRows;++row)
  {
    const SSetting& setting=aSettings[row%KSettings];
    const bool here=aRow==row,game=row>=KSettings;
    const s32 y=(game?90-KSettings*15:30)+row*15;
    Text(y+1,KTexts[row%KSettings],here?RGB15(31,31,31):RGB15(20,20,20),KLeft);
    if(game)
    {
      ShowButton(100,y,66,setting.all?"Global (on)":"Global (off)",KGlobal==setting.game,here);
      ShowButton(168,y,38,"On",KOn==setting.game,here);
      ShowButton(208,y,40,"Off",KOff==setting.game,here);
    }
    else
    {
      ShowButton(100,y,50,"On",setting.all,here);
      ShowButton(152,y,50,"Off",!setting.all,here);
    }
  }
  Fill(0,138,256,24,0);
  const bool states=aSettings[KStates].on(),reset=aSettings[KReset].on();
  if(KDma==aRow%KSettings)
  {
    Text(138,"Turn it off if a game hangs.",RGB15(20,20,20));
    if(aRows<KSettings*2) Text(150,"This game can not turn it off.",RGB15(20,20,20));
  }
  else if(memcmp(aSettings,aBefore,sizeof(SSetting)*KSettings))
  {
    Text(138,"Real Time Save needs Reset in Game.",RGB15(31,17,7));
    Text(150,memcmp(aSettings+KStates,aBefore+KStates,sizeof(SSetting))?"So Real Time Save is off now too.":"So the reset is on now too.",RGB15(31,17,7));
  }
  else if(states)
  {
    Text(138,"L + R + SELECT opens the menu in a game.",RGB15(20,20,20));
    Text(150,"Every game needs 30 MB on the memory card.",RGB15(20,20,20));
  }
  else if(reset) Text(138,"L + R + A + B + DOWN goes back to the menu.",RGB15(20,20,20));
}

static void LoadSettings(CIniFile& aIni,const char* aGame,SSetting* aSettings)
{
  aIni.RenameItem("system","savestates","rts"); //its name up to 1.1
  for(u32 ii=0;ii<KSettings;++ii) aSettings[ii].all=0!=aIni.GetInt("system",KNames[ii],KStates!=ii);
  SGameList list;
  SGameEntry entry;
  int f=open(GAME_LIST,O_RDONLY);
  findGame(f,aGame,&list,&entry);
  if(f>=0) close(f);
  aSettings[KStates].game=gameStates(&entry);
  aSettings[KReset].game=gameReset(&entry);
  aSettings[KDma].game=gameDma(&entry);
}

static bool SaveGame(const char* aGame,const SSetting* aSettings)
{
  const u32 states=aSettings[KStates].game,reset=aSettings[KReset].game,dma=aSettings[KDma].game;
  SGameList list;
  SGameEntry entry;
  int f=open(GAME_LIST,O_RDWR);
  const bool there=f>=0;
  if(!there) f=open(GAME_LIST,O_RDWR|O_CREAT);
  if(f<0) return false;
  u32 place=findGame(f,aGame,&list,&entry);
  if(there&&!list.magic&&lseek(f,0,SEEK_END)>0) {close(f);return false;} // not known, it stays as it is
  entry.flags2&=~(GAME_RESET_GLOBAL|GAME_DMA_GLOBAL|GAME_STATES_OFF|GAME_STATES_ON);
  entry.flags&=~(GAME_RESET|GAME_DMA);
  if(KGlobal==dma) entry.flags2|=GAME_DMA_GLOBAL;
  if(KOn==dma) entry.flags|=GAME_DMA;
  if(KGlobal==reset) entry.flags2|=GAME_RESET_GLOBAL;
  if(KOn==reset) entry.flags|=GAME_RESET;
  if(KOn==states) entry.flags2|=GAME_STATES_ON;
  if(KOff==states) entry.flags2|=GAME_STATES_OFF;
  bool res;
  if(place) // only the settings
  {
    const u32 offset=offsetof(SGameEntry,saveType);
    res=lseek(f,place+offset,SEEK_SET)==(off_t)(place+offset)&&write(f,&entry.saveType,6)==6;
  }
  else
  {
    if(!list.magic) {list.magic=GAME_LIST_MAGIC;list.itemSize=sizeof(entry);list.count=0;list.reserved=0;}
    u8 item[512];
    memset(item,0,sizeof(item));
    memcpy(item,&entry,sizeof(entry));
    place=sizeof(list)+list.count*list.itemSize;
    ++list.count;
    if(!place||lseek(f,0,SEEK_SET)) res=false;
    else if(1==list.count) res=write(f,&list,sizeof(list))==(ssize_t)sizeof(list)&&write(f,item,list.itemSize)==(ssize_t)list.itemSize;
    else // the number of games is written last
      res=lseek(f,place,SEEK_SET)==(off_t)place&&write(f,item,list.itemSize)==(ssize_t)list.itemSize
        &&0==lseek(f,0,SEEK_SET)&&write(f,&list,sizeof(list))==(ssize_t)sizeof(list);
  }
  if(close(f)<0) res=false;
  return res;
}

static bool SaveSettings(CIniFile& aIni,const char* aGame,const SSetting* aSettings,const SSetting* aOld)
{
  bool all=false,game=false;
  for(u32 ii=0;ii<KSettings;++ii)
  {
    if(aSettings[ii].all!=aOld[ii].all) {aIni.SetInt("system",KNames[ii],aSettings[ii].all);all=true;}
    if(aSettings[ii].game!=aOld[ii].game) game=true;
  }
  if(game&&!SaveGame(aGame,aSettings)) return false;
  return !all||aIni.SaveIniFile(SFN_GLOBAL_SETTINGS);
}

// true: save states for this start
static bool Settings(const char* aGame)
{
  const u32 size=256*192;
  CIniFile ini(SFN_GLOBAL_SETTINGS);
  SSetting before[KSettings],wanted[KSettings],now[KSettings];
  LoadSettings(ini,aGame,before);
  memcpy(now,before,sizeof(now));
  u16* old=(u16*)malloc(size*4); // the picture with "Loading" comes back after it
  if(old)
  {
    vu16* const screen[2]={(vu16*)0x06000000,(vu16*)0x06020000};
    for(u32 ii=0;ii<2;++ii) for(u32 jj=0;jj<size;++jj) old[ii*size+jj]=screen[ii][jj];
    Fill(0,0,256,192,0);
    Text(4,"Wood Loader settings",RGB15(31,31,0));
    Text(18,"All games",RGB15(31,31,31),KLeft);
    Text(78,"This game",RGB15(31,31,31),KLeft);
    Text(165,"Up / Down: select     Left / Right: change",RGB15(31,31,31));
    Text(178,"A: OK     B: Cancel",RGB15(31,31,31));
    const u32 rows=KSettings*2-(canTurnDmaOff(aGame)?0:1);
    u32 row=KSettings+KStates,changed=KReset;
    memcpy(wanted,before,sizeof(wanted));
    Match(changed,wanted,now);
    ShowChoice(row,rows,now,wanted);
    for(u32 last=Keys();;)
    {
      swiWaitForVBlank();
      const u32 keys=Keys(),down=keys&~last;
      last=keys;
      if(down&KEY_B) {memcpy(now,before,sizeof(now));break;}
      if(down&KEY_A) break;
      if(changed!=row&&(down&(KEY_LEFT|KEY_RIGHT))) {memcpy(wanted,now,sizeof(wanted));changed=row;}
      SSetting& setting=wanted[row%KSettings];
      if((down&KEY_UP)&&row>0) --row;
      else if((down&KEY_DOWN)&&row<rows-1) ++row;
      else if((down&(KEY_LEFT|KEY_RIGHT))&&row<KSettings) setting.all=(down&KEY_LEFT)?1:0;
      else if((down&KEY_LEFT)&&setting.game>KGlobal) --setting.game;
      else if((down&KEY_RIGHT)&&setting.game<KOff) ++setting.game;
      else continue;
      Match(changed,wanted,now);
      ShowChoice(row,rows,now,wanted);
    }
    if(!SaveSettings(ini,aGame,now,before))
    {
      Fill(0,20,256,172,0);
      Text(84,"The settings could not be saved.",RGB15(31,31,31));
      for(u32 ii=0;ii<180;++ii) swiWaitForVBlank();
      memcpy(now,before,sizeof(now));
    }
    while(Keys()) swiWaitForVBlank(); // not for the game
    for(u32 ii=0;ii<2;++ii) for(u32 jj=0;jj<size;++jj) screen[ii][jj]=old[ii*size+jj];
    free(old);
  }
  return now[KStates].on()&&now[KReset].on();
}

extern "C" u32 statesMain(SStates* aStates)
{
  if(ELM_Mount()&1) return 0;
  gCheatFile=aStates->cheatFile;
  if(aStates->ask)
  {
    if(!Settings(aStates->game)) {ELM_Unmount();return 0;}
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
