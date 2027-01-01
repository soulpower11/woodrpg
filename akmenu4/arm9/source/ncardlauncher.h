/*
    ncardlauncher.h - games and saves on N-Card and its clones

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __NCARDLAUNCHER_H__
#define __NCARDLAUNCHER_H__

#if defined(_STORAGE_ncard)

#include <string>
#include "romlauncher.h"
#include "savemngr.h"

// The save of the last game: from the memory of the card to its file. At the start of the menu, and before the next game.
// false: it is still only in the card, a new game would overwrite it
bool NCardBackup(void);
// Instead of it for a reset of the game: the save stays in the card, it is copied at the next start of the menu. NCardCheck() copies
// it first if it is for another game or not complete
void NCardKeepSave(void);
#if defined(NCARD_DUALTEST)
bool NCardTables(const std::string& aRom,u32* aSlots); //finds the parts of the game and writes its tables
void NCardDual(const std::string& aRom,u32 aSize); //test of a game of more than 256 MB, ncarddual.cpp
#endif
#if defined(NCARD_READONLY)
void NCardTest(void); //shows what is known about the card
#endif
// Small file (up to 512 bytes, the rest is aFill) without much wear of the chip. false: too long, or an error
bool NCardWriteNote(const char* aName,const std::string& aText,char aFill);
// Can the game be started, and which size has its save. Makes the save file
TLaunchResult NCardCheck(const std::string& aRom,const std::string& aSave,SAVE_TYPE& aType);
// Save to the card, table for the game and for Wood (aReset: way back from the game, aMenu: in-game menu, only with aReset). No file may be written after this
std::string NCardErrorCode(void); //for ELaunchCardError: the step, and the blocks for tables
void NCardHomebrew(void); //table for Wood, so a homebrew can go back to the menu
u32 NCardMenuKey(void); //SRtsSettings::menu, after NCardPrepare()
u32 NCardReadMenuKey(void); //the same from the file
bool NCardWriteMenuKey(u32 aKey);
TLaunchResult NCardPrepare(const std::string& aRom,const std::string& aSave,SAVE_TYPE aType,bool aReset,bool aMenu,u32 aCheatOffset,u32 aCheatSize); //offset and size: the game in usrcheat.dat, as in SRtsInfo

#endif

#endif
