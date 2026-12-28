/*
    pico.h - Wood as a loader for Pico Launcher, see woodloader/README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __PICO_H__
#define __PICO_H__

#if defined(_PICO)
#include <nds.h>

#define PICO_RETURN_FILE "fat0:/__rpg/woodReturn.bin"

void picoVersion(void); //shows it under "Loading"
// Takes the names and settings which the launcher has left. Also used after the reset of a game: starts the launcher then
bool picoStart(char* aGame,char* aSave,u32* aParams);
void picoSaveFile(const char* aGame,char* aSave,u32* aParams); //makes the save file
void picoStates(const char* aGame,const char* aSave,u32* aParams); //save states and the in-game menu, if they are on in the settings of Wood
const char* picoCheatFile(void); //usrcheat.dat of the menu if the in-game menu needs it, else NULL: picoCheats() has the cheats
u32 picoCheats(u32* aTarget,u32* aEnd); //returns number of cheats
u32 picoArguments(char* aTarget);
#endif

#endif
