/*
    states.h - between woodloader (akloader/arm9/source/pico.cpp) and woodStates.bin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __WOOD_STATES_H__
#define __WOOD_STATES_H__

#define STATES_FILE    "fat0:/__rpg/woodStates.bin"
#define STATES_START   0x02000000 // woodStates.bin is copied to this place, nothing is loaded there yet
#define STATES_END     0x023b0000 // its memory ends here
#define STATES_MAGIC   0x32545357 // WST2, second word of the file. Another number for another SStates

typedef struct
{
  const char* game;         // names begin with fat0:/
  const char* save;         // empty: no save file
  const char* cheatFile;    // usrcheat.dat of the menu
  unsigned int ask;         // 1: show the settings first
  unsigned int cheatCount;  // number of cheats which the menu has turned on
  unsigned int cheatOffset; // results: this game in the file, size is 0 without cheats
  unsigned int cheatSize;
} SStates;

typedef unsigned int (*TStates)(SStates*); // 0: no save states for this start
#endif
