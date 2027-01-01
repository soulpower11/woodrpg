/*
    main.cpp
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

#include <stdio.h>
#include "version.h"
#include <nds.h>
#include <cstdio>
#include <vector>
#include <map>
#include <list>

#include <elm.h>

#include "dbgtool.h"
#include "gdi.h"
#include "ui.h"

#include "systemfilenames.h"
#include "../../../akloader/share/kernelfile.h"
#include "mainlist.h"
#include "startmenu.h"
#include "mainwnd.h"
#include "timer.h"

#include "datetime.h"
#include "calendarwnd.h"
#include "bigclock.h"
#include "calendar.h"

#include "inifile.h"
#include "irqs.h"

#include "diskicon.h"
#include "progresswnd.h"
#include "language.h"
#include "fontfactory.h"

#include "userwnd.h"
#include "sram.h"
#include "exptools.h"
#include "statefile.h"
#include "romlauncher.h"
#include "plainskin.h"
#if defined(_STORAGE_ncard)
#include <ncard.h>
#include "ncardlauncher.h"
#include "loading_bin.h"
#endif
#include "unicode.h"
#include <fcntl.h>
#include <unistd.h>

using namespace akui;

#ifdef __cplusplus
extern "C" {
#endif
void __libnds_exit(int rc) {}
#ifdef __cplusplus
}
#endif

#ifdef __BLOCKSDS__
extern "C" char* fake_heap_end;
#endif

// MoonShell 2 leaves the name of a program to start in this file
static std::string readExtLink(void)
{
  std::string result;
  int f=open("fat0:/moonshl2/extlink.dat",O_RDWR);
  if(f<0) return result;
  u32 id=0;
  if(sizeof(id)==read(f,&id,sizeof(id))&&0x30545845==id) //EXT0
  {
    ALIGN(4) u16 name[256];
    if(0x610==lseek(f,0x610,SEEK_SET)&&sizeof(name)==read(f,name,sizeof(name)))
    {
      name[255]=0;
      if(name[0]) result="fat0:"+unicode_to_local_string(name,256,NULL);
    }
    id=0; //use it only once
    lseek(f,0,SEEK_SET);
    write(f,&id,sizeof(id));
  }
  close(f);
  return result;
}

#if defined(_STORAGE_ncard)
// The game starts again: the same picture as in the loader, see showMsg() there
static void drawLoading(void)
{
  gdi().fillRect(0,0,0,0,SCREEN_WIDTH,SCREEN_HEIGHT,GE_MAIN);
  gdi().setPenColor(RGB15(31,31,11),GE_MAIN);
  for(u32 ii=0;ii<256*24;++ii) if((loading_bin[ii/8]>>(7-(ii&7)))&1) gdi().drawPixel(ii&255,84+ii/256,GE_MAIN);
  gdi().present(GE_MAIN);
}
#endif

// calendar, clock and other things of the upper screen
static void drawScreens(void)
{
  calendarWnd().init();
  calendarWnd().draw();
  calendar().init();
  calendar().draw();
  bigClock().init();
  bigClock().draw();

  userWindow().draw();

  gdi().present( GE_MAIN );
  gdi().present( GE_SUB );
}

#if defined(KERNEL_ID)
static void saveWoodPath(const std::string& name)
{
  CIniFile ini(SFN_GLOBAL_SETTINGS);
  ini.SetString("system",woodPathKey(),name);
  ini.SaveIniFile(SFN_GLOBAL_SETTINGS);
}

// Menus of many cards do not tell where Wood is. If it is not in the root, reset and the menu in the game do not work until it is
// found: up to 200 folders are searched, the ones near the root first
static void searchWoodFile(void)
{
  if(findWoodFile(SFN_KERNEL,SFN_KERNEL_SECOND)) return;
  std::vector<std::string> folders(1,"fat0:/");
  static char name[KERNEL_NAME_SIZE];
  for(size_t ii=0;ii<folders.size();++ii)
  {
    const std::string folder=folders[ii];
    DIR_ITER* dir=diropen(folder.c_str());
    if(!dir) continue;
    std::string found;
    struct stat st;
    while(found.empty()&&0==dirnext(dir,name,&st))
    {
      if(st.st_mode&S_IFDIR)
      {
        if('.'!=name[0]&&strcasecmp(name,"__rpg")&&folders.size()<200) folders.push_back(folder+name+"/");
      }
      else if(folder.length()+strlen(name)<KERNEL_NAME_SIZE&&isWoodName(name,&st)&&isWoodFile((folder+name).c_str())) found=folder+name;
    }
    dirclose(dir);
    if(!found.empty()) {saveWoodPath(found);return;}
  }
}

// A launcher tells the name of the file with its folder, a start by the card or a reset does not. Reset goes back to this file
static void rememberWoodFile(const char* aStarted)
{
  if(!aStarted) return;
  const char* path=strchr(aStarted,':'); //can be fat:/, sd:/ and others, nds-miniboot has only /
  path=path?path+1:aStarted;
  if('/'!=*path) return;
  const std::string name=std::string("fat0:")+path;
  if(name.length()>=KERNEL_NAME_SIZE) return;
  static char old[KERNEL_NAME_SIZE];
  const char* second=SFN_KERNEL_SECOND;
  if(readWoodPath(old)?name==old:(!strcasecmp(name.c_str(),SFN_KERNEL)||(second&&!strcasecmp(name.c_str(),second)))) return;
  if(!isWoodFile(name.c_str())) return;
  saveWoodPath(name);
}
#endif

// A reset of a game or homebrew leaves this number there, see akloader/patches/resetpatch9.s
static bool cameFromGame(void)
{
  vu16* mark=(vu16*)0x2fffc42;
  const bool res=0x208==*mark;
  *mark=0;
  return res;
}

// The menu works without skins and fonts, but the user may not know why it looks like this
static void checkFiles(void)
{
  std::string missing;
  if(isPlainSkin()) missing=SFN_UI_DIRECTORY;
  std::string font=fontFactory().missing;
  if(font.size())
  {
    struct stat st;
    if(0!=stat(SFN_FONTS_DIRECTORY SFN_DEFAULT_FONT,&st)) font=SFN_FONTS_DIRECTORY;
    missing+=(missing.size()?", ":"")+font;
  }
  if(missing==gs().knownMissing) return;
  if(missing.size())
  {
    std::string text=missing;
    for(size_t pos;text.npos!=(pos=text.find("fat0:/"));) text.erase(pos,6);
    if(ID_ALWAYS!=messageBox(NULL,LANG("missing files","title"),formatString(LANG("missing files","text").c_str(),text.c_str()),LANG("message box","ok"),LANG("missing files","never"),MB_OK_NEVER)) return;
  }
  gs().knownMissing=missing; // empty if all is there again
  gs().saveSettings();
}

int main(int argc,char** argv)
{
    const bool fromGame=cameFromGame();
#ifdef __BLOCKSDS__
    fake_heap_end=(char*)0x02320000; //the same limit as before, loader is copied to the end of memory
#endif
#if defined(_STORAGE_ace3dsp)
    // black instead of white until everything is ready
    REG_POWERCNT|=POWER_ALL_2D;
    BG_PALETTE[0]=0;BG_PALETTE_SUB[0]=0;
    REG_DISPCNT=0x10000;REG_DISPCNT_SUB=0x10000;
#endif
    irq().init();

    windowManager();

    // init basic system
    sysSetBusOwners( BUS_OWNER_ARM9, BUS_OWNER_ARM9 );

    // init tick timer/fps counter
    timer().initTimer();

    // init inputs
    initInput();

    //turn led on
#ifdef __BLOCKSDS__
    ledBlink((PM_LedStates)PM_LED_ON);
#else
    ledBlink(PM_LED_ON);
#endif

    // init graphics
    gdi().init();
#ifdef DEBUG
    gdi().switchSubEngineMode();
#endif//DEBUG
    dbg_printf( "gdi ok\n" );

    //wait_press_b();
    // init fat
    //bool succ = fatInitDefault();
#if defined(_STORAGE_ncard)
    ncardInit();
#endif
    bool succ = (ELM_Mount()&1)?false:true;
    if( !succ )
    {
        dbg_printf( "init fat %d\n", succ );
#if defined(__BLOCKSDS__) && defined(_STORAGE_ace3dsp)
        // everything else is on the memory card, without this the screen stays empty
        videoSetMode( MODE_0_2D ); BG_PALETTE[0] = 0; // the other screen is black
        consoleDemoInit();
        printf( "Wood %s.%s\n\nThe memory card can not be used.\n\nIs this kernel for your card?\nIs the format FAT16 or FAT32?\n", AKMENU_VRESION_MAIN, AKMENU_VRESION_SUB );
#if defined(_STORAGE_ncard)
        TNCardInfo info;
        ncardInfo(&info);
        printf("\nChip %08lx, %lu pages\nSectors %lu\nFiles %08lx, table %08lx\n",(unsigned long)info.id,(unsigned long)info.pages,(unsigned long)info.sectors,(unsigned long)info.files,(unsigned long)info.table);
#endif
        const char* driver = cardAddedDriver( false );
        if( driver ) printf( "\nDriver added to Wood:\n%s\n", driver );
        while( 1 ) swiDelay( 1000 );
#endif
    }

    //wait_press_b();

#if defined(KERNEL_ID)
    if(succ)
    {
      rememberWoodFile(argc>0?argv[0]:NULL);
      searchWoodFile();
    }
#endif

    // setting scripts
    gs().loadSettings();

    bool restart=false;
#if defined(_STORAGE_ace3dsp)
    restart=StateFileRestart(); //reset from the menu in the game: the game starts again, this menu is not shown
    if(restart) *(vu16*)0x0400006c=*(vu16*)0x0400106c=0x8010;
#endif

    // init unicode
    //if( initUnicode() )
    //    _FAT_unicode_init( unicodeL2UTable, unicodeU2LTable, unicodeAnkTable );
    cwl();


    lang(); // load language file
    gs().language=lang().GetInt("font","language",gs().language);
    uiSettings().loadSettings();
    fontFactory().makeFont(); // load font file, the skin can have its own


    bool saveListOK = saveManager().importSaveList( SFN_CUSTOM_SAVELIST, SFN_OFFICIAL_SAVELIST );
    if( !saveListOK ) {
        //messageBox( NULL,
        //    LANG("no savelist","title"),
        //    LANG("no savelist", "text"), MB_OK );
        dbg_printf("WARNING: savelist.bin missed\n");
    }


    gdi().initBg(SFN_LOWER_SCREEN_BG);

    cMainWnd * wnd = new cMainWnd( 0, 0, 256, 192, NULL, "main window" );
    wnd->init();

    progressWnd().init();

    diskIcon().loadAppearance( SFN_CARD_ICON_BLUE );
    diskIcon().show();

    windowManager().update();
    timer().updateFps();

    if(!restart) drawScreens();
#if defined(_STORAGE_ncard)
    if(restart)
    {
      drawLoading();
      REG_MASTER_BRIGHT=0; //the other screen stays black
    }
#endif

    dbg_printf( "loop start\n" );

    irq().vblankStart();

    // enter last directory
    std::string lastDirectory="...",lastFile="...";
    if(gs().enterLastDirWhenBoot||gs().autorunWithLastRom||restart)
    {
      CIniFile f;
      if(f.LoadIniFile(SFN_LAST_SAVEINFO))
      {
        lastFile=f.GetString("Save Info","lastLoaded","");
        if(""==lastFile)
        {
          lastFile="...";
        }
        else if(gs().enterLastDirWhenBoot)
        {
          size_t slashPos=lastFile.find_last_of('/');
          if(lastFile.npos!=slashPos) lastDirectory=lastFile.substr(0,slashPos+1);
        }
      }
    }

    { //backup save data from chip to flash. pressing LShift+Up aborts backup.
#if defined(_STORAGE_rpg)
      INPUT & inputs = updateInput();
      if((inputs.keysHeld&(KEY_UP|KEY_L))==(KEY_UP|KEY_L))
      {
        u32 ret = messageBox( NULL, LANG("abort save", "title"), LANG("abort save", "text"), MB_YES | MB_NO );
        if(ret==ID_YES)
        {
          saveManager().clearLastInfo();
          saveManager().clearSaveBlocks();
        }
        else saveManager().backupSaveData();
      }
      else
      {
        saveManager().backupSaveData();
      }
#elif defined(_STORAGE_r4) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
#if !defined(_STORAGE_ncard) //would wear the chip at each start
      if(!gs().autorunWithLastRom) saveManager().clearLastInfo();
#endif
#if defined(NCARD_READONLY)
      NCardTest();
#elif defined(_STORAGE_ncard)
      if(restart) NCardKeepSave(); else NCardBackup();
#endif
#endif
      //backup gba sram save date to flash.
      if(gs().gbaAutoSave&&expansion().IsValid())
      {
        CIniFile f;
        if(f.LoadIniFile(SFN_LAST_GBA_SAVEINFO))
        {
          std::string psramFile=f.GetString("Save Info","lastLoaded","");
          if(psramFile!="")
          {
            cSram::SaveSramToFile(psramFile.c_str(),cExpansion::EPsramPage);
            f.SetString("Save Info","lastLoaded","");
            f.SaveIniFile(SFN_LAST_GBA_SAVEINFO);
          }
          std::string norFile=f.GetString("Save Info","lastLoadedNOR","");
          if(norFile!="")
          {
            std::string norFileSave=norFile+".sav";
            FILE* saveFile=fopen(norFileSave.c_str(),"rb");
            if(saveFile)
            {
              cSram::sSaveInfo saveInfo;
              cSram::ProcessRAW(saveFile,saveInfo);
              u8* bufFile=(u8*)malloc(saveInfo.size);
              if(bufFile)
              {
                memset(bufFile,0,saveInfo.size);
                fread(bufFile,saveInfo.size,1,saveFile);
                u8* bufData=cSram::SaveSramToMemory(cExpansion::ENorPage,saveInfo,false);
                if(bufData)
                {
                  if(memcmp(bufFile,bufData,saveInfo.size)!=0)
                  {
                    cSram::SaveSramToFile(norFile.c_str(),cExpansion::ENorPage);
                  }
                  free(bufData);
                }
                free(bufFile);
              }
              fclose(saveFile);
            }
          }
        }
      }
    }

    std::string extLink=readExtLink();
    if(""!=extLink) autoLaunchRom(extLink);

    if(restart)
    {
      if("..."!=lastFile) autoLaunchRom(lastFile);
#if defined(_STORAGE_ace3dsp)
      StateFileRestart(); //could not start: next game is not the same
#endif
      drawScreens();
#if defined(_STORAGE_ncard) && !defined(NCARD_READONLY)
      *(vu16*)0x0400006c=*(vu16*)0x0400106c=0;
      windowManager().update();
      NCardBackup();
#endif
      *(vu16*)0x0400006c=*(vu16*)0x0400106c=0;
    }

    if(gs().autorunWithLastRom&&!fromGame&&"..."!=lastFile) //only at power on
    {
      INPUT & inputs = updateInput();
      if(!(inputs.keysHeld&KEY_B)) autoLaunchRom(lastFile);
    }

    dbg_printf("lastDirectory '%s'\n", lastDirectory.c_str() );
    if(!wnd->_mainList->enterDir("..."!=lastDirectory?lastDirectory:gs().startupFolder)) wnd->_mainList->enterDir("...");
    if("..."!=lastFile) wnd->_mainList->selectByPath(lastFile);

    if(*(u32*)0x04000604) fifoSendValue32(FIFO_USER_01,MENU_MSG_SHUTDOWN);

    checkFiles();

    while( true )
    {
      timer().updateFps();

      INPUT & inputs = updateInput();

      processInput( inputs );

      //swiWaitForVBlank();

      windowManager().update();

      gdi().present( GE_MAIN );
    }

    return 0;
}
