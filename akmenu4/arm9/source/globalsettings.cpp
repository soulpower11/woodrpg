/*
    globalsettings.cpp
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

#include "globalsettings.h"
#include "plainskin.h"
#include "inifile.h"
#include "systemfilenames.h"
#include "fontfactory.h"
#include <string.h>
#include <sys/stat.h>
#include <sys/dir.h>
#include <elm.h>

cGlobalSettings::cGlobalSettings()
{
    fontHeight=12;
#if defined(_STORAGE_r4)
    brightness=1;
#endif
    language=1;
    langDirectory="English";
    uiName="zelda";
    startupFolder="...";
    fileListType=0;
    romTrim=0;
    showHiddenFiles=false;
    enterLastDirWhenBoot=true;
    showGbaRoms=true;
    viewMode=EViewInternal;
    gbaSleepHack=false;
    gbaAutoSave=false;
    Animation=true;
    cheats=false;
    softreset=true;
    dma=true;
    sdsave=true;
    cheatDB=false;
    slot2mode=ESlot2Ask;
    saveExt=false;
    sortDown=false;
    hideExtension=false;
    invertedScrolling=true;
    copySaves=ESavesAsk;
    deleteSaves=ESavesAsk;
    askFavorites=true;
    lockStartMenu=false;
    safeMode=false;
    show12hrClock=false;
    autorunWithLastRom=false;
    homebrewreset=false;
    resetHotkey=0;
    saveStates=false;
#if defined(_STORAGE_ncard)
    gameMenu=false;
    stateWarning=0;
#endif
    lameboy=true;
}

// use any if selected one does not exist. Without a skin the menu has the look of plainskin.cpp
bool isSkin(const std::string& name)
{
    struct stat st;
    return !name.empty()&&'.'!=name[0]&&0==stat((SFN_UI_DIRECTORY+name+"/uisettings.ini").c_str(),&st);
}

void cGlobalSettings::checkSkin()
{
    if(isSkin(uiName)) return;
    if(isSkin("ACE"))
    {
        uiName="ACE";
        return;
    }
    DIR_ITER* dir=diropen(SFN_UI_DIRECTORY);
    if(NULL==dir)
    {
        usePlainSkin();
        return;
    }
    struct stat st;
    char name[MAX_FILENAME_LENGTH];
    std::string found;
    while(found.empty()&&0==dirnext(dir,name,&st))
    {
        if(isSkin(name)) found=name;
    }
    dirclose(dir);
    if(found.empty()) usePlainSkin();
    else uiName=found;
}

void cGlobalSettings::loadSettings()
{
    std::string temp;
    CIniFile ini( SFN_GLOBAL_SETTINGS );
    fontHeight = ini.GetInt( "system", "fontHeight", fontHeight );
    langDirectory = ini.GetString( "system", "langDirectory", langDirectory );
    uiName = ini.GetString( "system", "uiName", uiName );
    checkSkin();
    startupFolder = ini.GetString( "system", "startupFolder", startupFolder );
    if('/'!=startupFolder[startupFolder.length()-1]) startupFolder+='/';
    romTrim = ini.GetInt( "system", "romTrim", romTrim );
    ini.GetStringVector( "system", "hiddenFileNames", hiddenFileNames, ',' );
    for( size_t ii = 0; ii < hiddenFileNames.size(); ++ii )
    {
      std::string& name = hiddenFileNames[ii];
      name.erase( 0, name.find_first_not_of( ' ' ) );
      name.erase( name.find_last_not_of( " /" ) + 1 );
    }
    lockStartMenu = ini.GetInt( "system", "LockStartMenu", lockStartMenu );
    enterLastDirWhenBoot = ini.GetInt( "system", "enterLastDirWhenBoot", enterLastDirWhenBoot );
    gbaSleepHack=ini.GetInt("system","gbaSleepHack",gbaSleepHack);
    gbaAutoSave=ini.GetInt("system","gbaAutoSave",gbaAutoSave);
    Animation=ini.GetInt("system","Animation",Animation);
    cheats=ini.GetInt("system","cheats",cheats);
    softreset=ini.GetInt("system","softreset",softreset);
    dma=ini.GetInt("system","dma",dma);
    sdsave=ini.GetInt("system","sdsave",sdsave);
    safeMode=ini.GetInt("system","safemode",safeMode);
    show12hrClock=ini.GetInt("system","Show12hrClock",show12hrClock);
    autorunWithLastRom=ini.GetInt("system","autorunWithLastRom",autorunWithLastRom);
    homebrewreset=ini.GetInt("system","homebrewreset",homebrewreset);
    u32 hotkey=ini.GetInt("system","resethotkey",resetHotkey); // other kernels keep a key mask here
    resetHotkey=(hotkey<EHotkeyCount)?hotkey:0;
    ini.RenameItem("system","savestates","rts"); //its name up to 1.65.5
    saveStates=ini.GetInt("system","rts",saveStates);
#if defined(_STORAGE_ncard)
    const int menu=ini.GetInt("system","gamemenu",-1);
    if(menu<0) {gameMenu=saveStates;saveStates=false;} //older builds had only the menu, with the name of the states
    else gameMenu=menu;
    const u32 warning=ini.GetInt("system","statewarning",stateWarning);
    stateWarning=(warning<3)?warning:0;
#endif

    lameboy=ini.GetInt("system","lameboy",lameboy); // only in the file, not in the menu, same as 1.36+

    loadListSettings( ini );

    temp = ini.GetString( "system", "slot2mode", "ask" );
    slot2mode = (temp=="gba")?ESlot2Gba:((temp=="nds")?ESlot2Nds:ESlot2Ask);

    temp = ini.GetString( "system", "saveext", ".nds.sav" );
    saveExt = (temp==".sav");

    sortDown=!ini.GetInt("system","sortListAlpha",1); // name of AKAIO
    hideExtension=ini.GetInt("system","hideExtension",hideExtension); // same
    invertedScrolling=ini.GetInt("system","invertedScrolling",invertedScrolling); // same

    temp=ini.GetString("system","copySaves","ask");
    copySaves=(temp=="yes")?ESavesYes:((temp=="no")?ESavesNo:ESavesAsk);
    temp=ini.GetString("system","deleteSaves","ask");
    deleteSaves=(temp=="yes")?ESavesYes:((temp=="no")?ESavesNo:ESavesAsk);
    askFavorites=ini.GetInt("system","askFavorites",askFavorites);
    knownMissing=ini.GetString("system","knownMissing","");

    struct stat st;
    if(0==stat(SFN_CHEATS,&st)) cheatDB=true;

#if defined(_STORAGE_r4)
    CIniFile iniBacklight(SFN_BACKLIGHT);
    brightness=iniBacklight.GetInt("brightness","brightness",brightness);
    setBrightness(brightness);
#endif
    updateSafeMode();
}

bool cGlobalSettings::isHiddenName(const std::string& aName) const
{
  for(size_t ii=0;ii<hiddenFileNames.size();++ii)
  {
    if(!strcasecmp(hiddenFileNames[ii].c_str(),aName.c_str())) return true;
  }
  return false;
}

bool cGlobalSettings::saveSettings()
{
    // the commented code means those parameters are not allow to change in menu
    CIniFile ini( SFN_GLOBAL_SETTINGS );
    //ini.SetInt( "system", "fontHeight", fontHeight );
    ini.SetString( "system", "uiName", uiName );
    ini.SetString( "system", "langDirectory", langDirectory );
    ini.SetInt( "system", "fileListType", fileListType );
    ini.SetInt( "system", "romTrim", romTrim );
    ini.SetInt( "system", "showHiddenFiles", showHiddenFiles );
    ini.SetInt("system","gbaSleepHack",gbaSleepHack);
    ini.SetInt("system","gbaAutoSave",gbaAutoSave);
    ini.SetInt("system","Animation",Animation);
    ini.SetInt("system","cheats",cheats);
    ini.SetInt("system","softreset",softreset);
    ini.SetInt("system","dma",dma);
    ini.SetInt("system","sdsave",sdsave);
    ini.SetInt("system","safemode",safeMode);
    ini.SetInt("system","Show12hrClock",show12hrClock);
    ini.SetInt("system","autorunWithLastRom",autorunWithLastRom);
    ini.SetInt("system","homebrewreset",homebrewreset);
    ini.SetInt("system","resethotkey",resetHotkey);
#if defined(_STORAGE_ace3dsp)
    ini.RenameItem("system","savestates","rts");
    ini.SetInt("system","rts",saveStates);
#endif
#if defined(_STORAGE_ncard)
    ini.SetInt("system","gamemenu",gameMenu);
    ini.SetInt("system","statewarning",stateWarning);
#endif

    ini.SetString( "system", "viewMode", (viewMode==EViewList)?"list":((viewMode==EViewIcon)?"icon":((viewMode==EViewSmall)?"smallicon":"internal")) );
    ini.SetString( "system", "slot2mode", (slot2mode==ESlot2Gba)?"gba":((slot2mode==ESlot2Nds)?"nds":"ask") );
    ini.SetString( "system", "saveext", saveExt?".sav":".nds.sav" );
    ini.SetInt("system","sortListAlpha",!sortDown);
    ini.SetInt("system","hideExtension",hideExtension);
    ini.SetInt("system","invertedScrolling",invertedScrolling);
    ini.SetString("system","copySaves",(copySaves==ESavesYes)?"yes":((copySaves==ESavesNo)?"no":"ask"));
    ini.SetString("system","deleteSaves",(deleteSaves==ESavesYes)?"yes":((deleteSaves==ESavesNo)?"no":"ask"));
    ini.SetInt("system","askFavorites",askFavorites);
    ini.SetString("system","knownMissing",knownMissing);

    bool saved=ini.SaveIniFile( SFN_GLOBAL_SETTINGS );
    updateSafeMode();
    return saved;
}

// those that are not used in Safe Mode
void cGlobalSettings::loadListSettings(CIniFile& ini)
{
  fileListType=ini.GetInt("system","fileListType",fileListType);
  showHiddenFiles=ini.GetInt("system","showHiddenFiles",showHiddenFiles);
  const std::string temp=ini.GetString("system","viewMode","icon");
  viewMode=(temp=="list")?EViewList:((temp=="icon")?EViewIcon:((temp=="smallicon")?EViewSmall:EViewInternal));
}

bool cGlobalSettings::leaveSafeMode(void)
{
  CIniFile ini(SFN_GLOBAL_SETTINGS);
  loadListSettings(ini);
  safeMode=false;
  return saveSettings();
}

void cGlobalSettings::updateSafeMode(void)
{
  if(safeMode)
  {
    fileListType=0;
    showHiddenFiles=false;
    viewMode=EViewInternal;
  }
}

u32 cGlobalSettings::CopyBufferSize(void)
{
  if(font().FontRAM()<300*1024) return 1024*1024;
  return 512*1024;
}

void cGlobalSettings::nextBrightness(void)
{
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
  fifoSendValue32(FIFO_USER_01,MENU_MSG_BRIGHTNESS_NEXT);
#elif defined(_STORAGE_r4)
  fifoSendValue32(FIFO_USER_01,MENU_MSG_BRIGHTNESS_GET);
  while(!fifoCheckValue32(FIFO_USER_01));
  u32 currentLevel=fifoGetValue32(FIFO_USER_01);
  brightness=(currentLevel+1)&3;

  setBrightness(brightness);
  CIniFile ini(SFN_BACKLIGHT);
  ini.SetInt("brightness","brightness",brightness);
  ini.SaveIniFile(SFN_BACKLIGHT);
#endif
}

#if defined(_STORAGE_r4)
void cGlobalSettings::setBrightness(u32 level)
{
  fifoSendValue32(FIFO_USER_01,MENU_MSG_BRIGHTNESS_SET0+(brightness&3));
}
#endif
