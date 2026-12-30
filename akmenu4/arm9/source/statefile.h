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
#if defined(_STORAGE_ncard)
#include "../../../akloader/patches/rts/rts.h"
#endif
// Makes the file for save states of the game: engine, map of the file, skin for the menu in the game, place of cheats and of the save file.
// aSaveName: empty if the game has no save file on the card
bool PrepareStateFile(const std::string& aRomPath,const std::string& aSaveName,u32 aCheatOffset,u32 aCheatSize);
// The save from before a state was loaded is in this file until now. Writes it to <save file>.bak. Before the game gets other slot
void WriteStateBackup(const std::string& aRomPath,const std::string& aSaveName);
// Size of this file if it is not there yet, otherwise 0. For one progress bar with the save file
u32 StateFileNew(const std::string& aRomPath,u32 aSaveSize);
// true if the game has to start again ("Reset" in the game)
bool StateFileRestart(void);
// Settings of the menu in the game, the same for all games. Numbers of the choices, 0 is the default:
// menu L+R+SELECT, L+R+START, L+R+Down. Quick save SELECT+X, off. Quick load SELECT+Y, off. Ask before replacing on, off
enum {EIgmMenu,EIgmSave,EIgmLoad,EIgmAsk,EIgmCount};
void InGameSettings(u8* aValues);
bool SetInGameSettings(const u8* aValues);
// File with the states of the game, empty if there is none
std::string StateFile(const std::string& aRomPath);
#if defined(_STORAGE_ncard)
bool NCardTurnOn(void); //the game starts again to turn on save states for it. Only true once
std::string NCardSlotFile(const std::string& aRomPath); //name of the file with the states
#define NCARD_MENU_FILE "fat0:/__rpg/rts/menu.bin" //for all games
u32 NCardStateSize(void); //size of a new file for one game
std::string NCardStateFile(const std::string& aRomPath,u32 aCheatOffset,u32 aCheatSize); //makes the file for the in-game menu, empty: error
bool NCardWriteStates(const std::string& aFile,const SRtsStates& aStates); //into this file: where the engine can write states
#endif
#endif
