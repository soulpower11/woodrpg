/*
    globalsettings.h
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

#ifndef _GLOBALSETTINGS_H_
#define _GLOBALSETTINGS_H_

#include <nds.h>
#include <string>
#include <vector>
#include "singleton.h"
#include "../../share/fifotool.h"

bool isSkin(const std::string& name); // folder in __rpg/ui with uisettings.ini

class CIniFile;

class cGlobalSettings
{
public:
  enum TViewMode
  {
    EViewList=0,
    EViewIcon=1,
    EViewInternal=2,
    EViewSmall=3
  };
  enum TResetHotkey
  {
    EHotkeyCount=5
  };
  enum TFileListType // in the order of the file with settings, Wood had the first three
  {
    EFilesGames=0,
    EFilesSaves=1,
    EFilesAll=2,
    EFilesBackups=3
  };
  enum TSaves
  {
    ESavesAsk=0,
    ESavesYes=1,
    ESavesNo=2
  };
  enum TSlot2Mode
  {
    ESlot2Ask=0,
    ESlot2Gba=1,
    ESlot2Nds=2
  };
public:

    cGlobalSettings();

    ~cGlobalSettings();

public:

    void loadSettings();
    bool saveSettings();
    bool leaveSafeMode(void);
    void updateSafeMode(void);
    void loadListSettings(CIniFile& ini);
    void checkSkin();
    static u32 CopyBufferSize(void);
    void nextBrightness(void);
    bool isHiddenName(const std::string& aName) const; // own list in the file with settings
#if defined(_STORAGE_r4)
    void setBrightness(u32 level);
#endif
public:
    u8          fontHeight;
#if defined(_STORAGE_r4)
    u8          brightness;
#endif
    u8          language;
    u8          fileListType;
    u8          romTrim;
    std::string langDirectory;
    std::string uiName;
    std::string startupFolder;
    bool        showHiddenFiles;
    std::vector<std::string> hiddenFileNames;
    bool        enterLastDirWhenBoot;
    bool        showGbaRoms;
    int         viewMode;
    bool        gbaSleepHack;
    bool        gbaAutoSave;
    bool        Animation;
    bool        cheats;
    bool        softreset;
    bool        dma;
    bool        sdsave;
    bool        cheatDB;
    int         slot2mode;
    bool        saveExt;
    bool        sortDown; // Z to A
    bool        hideExtension; // of games
    bool        invertedScrolling; // the list follows the stylus
    u8          copySaves; // along with the game, TSaves
    u8          deleteSaves;
    bool        askFavorites; // before a game is removed from them
    std::string knownMissing; // files the user does not want to be told about
    bool        safeMode;
    bool        lockStartMenu; // START does nothing, only in the file
    bool        show12hrClock;
    bool        autorunWithLastRom;
    bool        homebrewreset;
    u8          resetHotkey;
    bool        saveStates;
#if defined(_STORAGE_ncard)
    bool        gameMenu; //in-game menu, it works without save states
    u8          stateWarning; //SRtsStates::warning
#endif
    bool lameboy; //prepare 3in1 for lameboy
};


typedef t_singleton< cGlobalSettings > globalSettings_s;
inline cGlobalSettings & gs() { return globalSettings_s::instance(); }

#endif//_GLOBALSETTINGS_H_
