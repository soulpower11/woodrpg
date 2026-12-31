/*
    statefile.h

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __STATEFILE_H__
#define __STATEFILE_H__
#include <nds.h>
#include <string>
// Makes the file for save states of the game: engine, map of the file, skin for the menu in the game, place of cheats and of the save file.
// aSaveName: empty if the game has no save file on the card
bool PrepareStateFile(const std::string& aRomPath,const std::string& aSaveName,u32 aCheatOffset,u32 aCheatSize);
// The save from before a state was loaded is in this file until now. Writes it to <save file>.bak. Before the game gets other slot
void WriteStateBackup(const std::string& aRomPath,const std::string& aSaveName);
// Size of this file if it is not there yet, otherwise 0. For one progress bar with the save file
u32 StateFileNew(const std::string& aRomPath,u32 aSaveSize);
// true if the game has to start again ("Reset" in the game)
bool StateFileRestart(void);
// Keys in the game as they are set there. aMenu: 0 - L+R+SELECT, 1 - L+R+START, 2 - L+R+Down. aSave, aLoad: false if turned off
void InGameKeys(u32& aMenu,bool& aSave,bool& aLoad);
// File with the states of the game, empty if there is none
std::string StateFile(const std::string& aRomPath);
#endif
