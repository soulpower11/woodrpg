/*
    pico.cpp - Wood as a loader for Pico Launcher, see woodloader/README.md
    Everything that the menu of Wood does before a game starts and the loader does not

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "pico.h"
#if defined(_PICO)
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <elm.h>
#include "../../share/flags.h"
#include "../../patches/rts/rts.h"
#include "../../patches/rts/font.h"
#include "../../../woodloader/states/states.h"
#include "reset.h"

// start7.s copies this from the header of woodloader7.bin
struct SPicoParams
{
  u32 iMagic;
  char iGame[256];
  char iSave[256];
  u32 iArgumentsLength;
  char iArguments[256];
  char iLauncher[256];
};
#define PICO_PARAMS ((SPicoParams*)0x023fd900)
#define PICO_MAGIC  0x444f4f57 // "WOOD"
#define PICO_CHEATS ((const u32*)0x06880000) // VRAM E, start9.s copies them to there: length, number, cheats. The loader does not use it
#define PICO_LAUNCHER_FILE "fat0:/__rpg/woodLauncher.txt"
#define PICO_GAME_FILE "fat0:/__rpg/woodGame.bin"
#define RTS_SETTINGS_FILE "fat0:/__rpg/rts/settings.bin"

// "Reset" of the in-game menu starts the same game again: all what the menu has given is in PICO_GAME_FILE
struct SPicoGame
{
  u32 iMagic;
  u32 iParams[3];
  char iGame[264];
  char iSave[264];
  char iCheats[64];
};
static SPicoGame gGame; // iCheats is empty if the cheats come from the menu

static SPicoParams gParams;

// "fat:/name", "/name" and "name" -> "fat0:/name". false: not on this memory card
static bool fullName(char* aTarget,const char* aName)
{
  const char* colon=strchr(aName,':');
  if(colon)
  {
    if(strncasecmp(aName,"fat:",4)&&strncasecmp(aName,"fat0:",5)) return false;
    aName=colon+1;
  }
  while('/'==*aName) ++aName;
  if(!*aName) return false;
  strcpy(aTarget,"fat0:/");
  strcat(aTarget,aName);
  return true;
}

static int readText(const char* aFile,char* aText,int aSize)
{
  int f=open(aFile,O_RDONLY),size=0;
  if(f>=0) {size=read(f,aText,aSize-1);close(f);}
  if(size<0) size=0;
  aText[size]=0;
  return size;
}

// Only once after "Reset" in the in-game menu
static bool restartGame()
{
  SRtsSettings settings;
  int f=open(RTS_SETTINGS_FILE,O_RDWR);
  if(f<0) return false;
  bool res=read(f,&settings,sizeof(settings))==(ssize_t)sizeof(settings)&&RTS_MAGIC==settings.magic&&settings.restart;
  if(res)
  {
    settings.restart=0;
    lseek(f,0,SEEK_SET);
    write(f,&settings,sizeof(settings));
  }
  close(f);
  if(!res) return false;
  f=open(PICO_GAME_FILE,O_RDONLY);
  if(f<0) return false;
  res=read(f,&gGame,sizeof(gGame))==(ssize_t)sizeof(gGame)&&PICO_MAGIC==gGame.iMagic&&0==access(gGame.iGame,F_OK);
  close(f);
  if(!res) memset(&gGame,0,sizeof(gGame));
  return res;
}

static const char AKMENU_NEXT[]="fat:/_nds/akmenunext/launcher.nds";
static const char TWILIGHT_MENU[]="fat:/BOOT.NDS"; // this one gives the driver of the card to its other files

#define TEXT2(s) #s
#define TEXT(s) TEXT2(s)
static bool gSelect; // was held at the start

static void showText(s32 x,const char* aText)
{
  for(const char* p=aText;*p;++p)
  {
    const u32 ii=*p-32+5; // font.h begins with 5 pictures of buttons
    for(u32 yy=0;yy<FONT_HEIGHT;++yy)
      for(u32 xx=0;xx<16;++xx)
        if(font[ii].row[yy]&(0x8000>>xx)) ((vu16*)0x06000000)[(178+yy)*256+x+xx]=((vu16*)0x06020000)[(178+yy)*256+x+xx]=RGB15(16,16,16)|0x8000;
    x+=font[ii].width;
  }
}

void picoVersion(void)
{
  gSelect=!(REG_KEYINPUT&KEY_SELECT);
  showText(6,"Wood Loader " TEXT(PICO_VERSION));
}

bool picoStart(char* aGame,char* aSave,u32* aParams)
{
  memcpy(&gParams,PICO_PARAMS,sizeof(gParams));
  PICO_PARAMS->iMagic=0; // it can be still there after a reset
  DC_FlushRange(PICO_PARAMS,32);
  gParams.iGame[255]=gParams.iSave[255]=gParams.iLauncher[255]=0;
  char text[256];
  if(PICO_MAGIC!=gParams.iMagic)
  {
    memset(&gParams,0,sizeof(gParams));
    if(restartGame())
    {
      strcpy(aGame,gGame.iGame);strcpy(aSave,gGame.iSave);
      memcpy(aParams,gGame.iParams,sizeof(gGame.iParams));
      return true;
    }
    readText(PICO_LAUNCHER_FILE,text,sizeof(text));
    if(fullName(aGame,text)&&0==access(aGame,F_OK)) return true;
    // the launcher did not give its name, or it was renamed
    static const char* const names[]={"fat:/LAUNCHER.nds",AKMENU_NEXT,TWILIGHT_MENU,"fat:/_picoboot.nds"};
    for(u32 ii=0;ii<sizeof(names)/sizeof(names[0]);++ii)
    {
      if(fullName(aGame,names[ii])&&0==access(aGame,F_OK)) return true;
    }
    return false;
  }
  if(!fullName(aGame,gParams.iGame)) return false;
  if(gParams.iSave[0]&&!fullName(aSave,gParams.iSave)) return false;
  // after a reset nothing is in the memory any more, so the way back is kept in a file
  if(!gParams.iLauncher[0]) // AKMenu-Next gives its name only for homebrew, TWiLight Menu++ never. The header is still the one of the menu
  {
    const char* menu=!memcmp((const void*)0x027ffe00,"TWLM",4)?TWILIGHT_MENU:AKMENU_NEXT;
    char name[64];
    if(fullName(name,menu)&&0==access(name,F_OK)) strcpy(gParams.iLauncher,menu);
  }
  char name[264];
  if(fullName(name,gParams.iLauncher))
  {
    readText(PICO_LAUNCHER_FILE,text,sizeof(text));
    if(strcmp(text,gParams.iLauncher))
    {
      int f=open(PICO_LAUNCHER_FILE,O_WRONLY|O_CREAT|O_TRUNC);
      if(f>=0) {write(f,gParams.iLauncher,strlen(gParams.iLauncher));close(f);}
    }
  }
  aParams[0]=PATCH_SOFT_RESET|PATCH_DMA|PATCH_SD_SAVE|((PICO_CHEATS[0]&&PICO_CHEATS[1])?PATCH_CHEATS:0);
  return true;
}

// Same sizes as PrefillGame() and launchRom() of the menu
static u32 saveSize(const u8* aHeader)
{
  u32 code;
  memcpy(&code,aHeader+0xc,4);
  if(0x45444759!=code) switch(code&0xffffff) // the USA version of YGD* has a small one
  {
    case 0x385959: return 8192;
    case 0x593241: case 0x4c5a41: case 0x494b42: case 0x503643: case 0x574d49: case 0x4e4259: case 0x544556: return 1048576;
    case 0x444759: case 0x565042: return 2097152;
    case 0x425841: case 0x414156: return 8388608;
    case 0x425855: case 0x524f55: return 32*1024*1024;
  }
  u32 size=524288; // not in the table
  int f=open("fat0:/__rpg/savesize.bin",O_RDONLY);
  if(f<0) return size;
  static const u32 sizes[]={0,0,512,8192,65536,262144,524288,1048576,0,0,131072,2097152,4194304,8388608}; // SAVE_TYPE of the menu
  u32 part[128];
  bool done=false;
  for(int got;!done&&(got=read(f,part,sizeof(part)))>=8;)
  {
    for(int ii=0;ii<got/8&&!done;++ii)
    {
      if(part[ii*2]!=code) continue;
      const u32 type=(part[ii*2+1]>>8)&0xff;
      if(type&&type<sizeof(sizes)/sizeof(sizes[0])&&(1==type||sizes[type])) size=sizes[type];
      done=true;
    }
  }
  close(f);
  return size;
}

static u32 saveMask(u32 aSize)
{
  if(!aSize) return PATCH_SAVE_NO;
  if(aSize<=512||aSize>8388608) return 0; // 32 MB too, same as in the menu
  u32 mask=0;
  for(u32 size=512;size<aSize;size<<=1) ++mask;
  return mask;
}

// Setting of the menu of Wood, up to the end of the line. NULL: not there
static const char* setting(const char* aName)
{
  static char text[4096];
  const u32 length=strlen(aName);
  readText("fat0:/__rpg/globalsettings.ini",text,sizeof(text));
  for(char* line=text;line&&*line;)
  {
    char* next=strpbrk(line,"\r\n");
    if(next) *next++=0;
    while(' '==*line||'\t'==*line) ++line;
    if(!strncasecmp(line,aName,length)&&(' '==line[length]||'\t'==line[length]||'='==line[length]))
    {
      line+=length;
      while(' '==*line||'\t'==*line||'='==*line) ++line;
      return line;
    }
    line=next;
  }
  return NULL;
}

// true: game.sav, false: game.nds.sav, also without the setting
static bool saveExtension()
{
  const char* text=setting("saveext");
  return text&&!strncasecmp(text,".sav",4);
}

static void saveName(char* aTarget,const char* aGame,bool aReplace)
{
  strcpy(aTarget,aGame);
  char* end=aTarget+strlen(aTarget);
  if(aReplace&&end-aTarget>4&&'.'==end[-4]) end-=4;
  strcpy(end,".sav");
}

void picoSaveFile(const char* aGame,char* aSave,u32* aParams)
{
  u8 header[32];
  int f=open(aGame,O_RDONLY);
  if(f<0) return;
  const bool good=read(f,header,sizeof(header))==(ssize_t)sizeof(header);
  u32 arm7=0; // address of the arm7 program
  lseek(f,0x38,SEEK_SET);
  read(f,&arm7,4);
  close(f);
  if(!good) return;
  if(arm7>=0x037f8000||!memcmp(header+0xc,"####",4)) {aSave[0]=0;aParams[0]&=~PATCH_CHEATS;return;} // homebrew
  if(!aSave[0])
  {
    saveName(aSave,aGame,saveExtension()); // the menu gave no name: the same one as in the menu of Wood
  }
  const u32 size=saveSize(header);
  aParams[0]|=(saveMask(size)<<PATCH_SAVE_SHIFT)&PATCH_SAVE_MASK;
  f=open(aSave,O_WRONLY|O_CREAT);
  if(f<0) return;
  const off_t old=lseek(f,0,SEEK_END);
  if(old>=0&&(u32)old<size)
  {
    u8* buffer=(u8*)0x2000000; // nothing is loaded yet
    const u32 step=128*1024;
    memset(buffer,0,step);
    for(u32 tail=size-old;tail;)
    {
      const u32 part=tail>step?step:tail;
      if(write(f,buffer,part)!=(ssize_t)part) break;
      tail-=part;
    }
    memset(buffer,0,step);
  }
  close(f);
}

static bool settingOn(const char* aName,bool aDefault)
{
  const char* text=setting(aName);
  return text?0!=atoi(text):aDefault;
}

// The settings of this game come before the ones of all games
static bool ownSetting(unsigned int aValue,bool aAll) {return GAME_GLOBAL==aValue?aAll:GAME_ON==aValue;}

static void gameSettings(const char* aGame,bool& aStates,bool& aReset,bool& aDma)
{
  SGameList list;
  SGameEntry entry;
  int f=open(GAME_LIST,O_RDONLY);
  findGame(f,aGame,&list,&entry);
  if(f>=0) close(f);
  aStates=ownSetting(gameStates(&entry),settingOn("rts",settingOn("savestates",false)));
  aReset=ownSetting(gameReset(&entry),settingOn("softreset",true));
  aDma=ownSetting(gameDma(&entry),settingOn("dma",true));
}

// The file for the states is made by woodStates.bin, see woodloader/states
void picoStates(const char* aGame,const char* aSave,u32* aParams)
{
  if(gGame.iMagic) return; // the same game again
  unlink(PICO_GAME_FILE);
  if((aParams[0]&PATCH_SAVE_MASK)==0&&!aSave[0]) return; // homebrew
  if(0==access(STATES_FILE,F_OK)) showText(104,"Hold SELECT at start for settings");
  const bool ask=gSelect||!(REG_KEYINPUT&KEY_SELECT);
  bool on,reset,dma;
  gameSettings(aGame,on,reset,dma);
  if(!dma) aParams[0]|=PATCH_NO_DMA;
  if(!reset) aParams[0]&=~PATCH_SOFT_RESET;
  if(!ask&&(!on||!reset)) return;
  int f=open(STATES_FILE,O_RDONLY);
  if(f<0) return;
  const int size=read(f,(void*)STATES_START,STATES_END-STATES_START);
  close(f);
  bool res=false;
  static SStates states;
  strcpy(gGame.iCheats,"fat0:/");
  strcat(gGame.iCheats,strstr(gParams.iLauncher,"akmenunext")?"_nds/akmenunext/cheats/usrcheat.dat":!strcmp(gParams.iLauncher,TWILIGHT_MENU)?"_nds/TWiLightMenu/extras/usrcheat.dat":"_pico/usrcheat.dat");
  if(size>64&&STATES_MAGIC==((u32*)STATES_START)[1])
  {
    states.game=aGame;states.save=aSave;states.cheatFile=gGame.iCheats;states.ask=ask;
    states.cheatCount=(aParams[0]&PATCH_CHEATS)?PICO_CHEATS[1]:0;
    ELM_Unmount(); // the program has its own, it changes the table of the memory card
    DC_FlushAll();
    IC_InvalidateAll();
    res=((TStates)STATES_START)(&states);
    ELM_Mount();
  }
  zeroMemoryITCM((void*)STATES_START,STATES_END-STATES_START);
  DC_FlushAll();
  if(ask) // it could be changed now
  {
    gameSettings(aGame,on,reset,dma);
    if(dma) aParams[0]&=~PATCH_NO_DMA;
    else aParams[0]|=PATCH_NO_DMA;
    if(reset) aParams[0]|=PATCH_SOFT_RESET;
    else aParams[0]&=~PATCH_SOFT_RESET;
  }
  if(!res) {memset(&gGame,0,sizeof(gGame));return;}
  aParams[0]|=PATCH_RTS;
  if(states.cheatSize)
  {
    aParams[0]|=PATCH_CHEATS;
    aParams[1]=states.cheatOffset;aParams[2]=states.cheatSize;
  }
  else gGame.iCheats[0]=0;
  gGame.iMagic=PICO_MAGIC;
  memcpy(gGame.iParams,aParams,sizeof(gGame.iParams));
  if(!gGame.iCheats[0]) gGame.iParams[0]&=~PATCH_CHEATS; // after a reset the ones of the menu are not in the memory any more
  strcpy(gGame.iGame,aGame);strcpy(gGame.iSave,aSave);
  f=open(PICO_GAME_FILE,O_WRONLY|O_CREAT|O_TRUNC);
  if(f>=0) {write(f,&gGame,sizeof(gGame));close(f);}
}

const char* picoCheatFile(void) {return gGame.iCheats[0]?gGame.iCheats:NULL;}

u32 picoCheats(u32* aTarget,u32* aEnd)
{
  const u32* source=PICO_CHEATS;
  const u32* end=source+source[0]/4;
  u32 count=source[1],result=0;
  if(end>source+0x4000) return 0;
  for(source+=2;count&&source<end;--count)
  {
    const u32 words=source[0]/4;
    ++source;
    if(words>(u32)(end-source)||words+3>(u32)(aEnd-aTarget)) break;
    *aTarget++=0x01000000|(words+2); // form of usrcheat.dat: selected, length, no name and no note, codes
    *aTarget++=0;
    *aTarget++=words;
    for(u32 ii=0;ii<words;++ii) *aTarget++=source[ii];
    source+=words;
    ++result;
  }
  return result;
}

u32 picoArguments(char* aTarget)
{
  const u32 length=gParams.iArgumentsLength<=sizeof(gParams.iArguments)?gParams.iArgumentsLength:0;
  memcpy(aTarget,gParams.iArguments,length);
  return length;
}
#endif
