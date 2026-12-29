/*
    savefiles.h - save files and backups which belong to a game

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __SAVEFILES_H__
#define __SAVEFILES_H__
#include <string>
// Names: <save>.sav for the default slot, <save>.1.sav to <save>.3.sav for the others, <save> is the game with or without .nds.
// Backups: <save file>.1.bak to <save file>.3.bak by the user, <save file>.bak by a load of a save state (see statefile.cpp)
#define SAVE_BACKUPS 3
std::string BackupName(const std::string& aSaveName,u32 aNumber); // 0 - the one of save states
std::string FileDate(const std::string& aName); // empty if there is no such file

// Copy that is never half done: the old file stays until the new one is complete
bool ReplaceFile(const std::string& aSource,const std::string& aDest);

// After the game was copied or moved to other folder
void PasteSaves(const std::string& aRom,const std::string& aNewRom,bool aMove);
// After the game was deleted. Asks
void DeleteSaves(const std::string& aRom);

// Saves with the ending that is not selected in the settings
bool HasOldNames(const std::string& aRom);
bool RenameSaves(const std::string& aRom);
#endif
