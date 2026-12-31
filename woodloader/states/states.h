/*
    states.h - between woodloader (akloader/arm9/source/pico.cpp) and woodStates.bin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __WOOD_STATES_H__
#define __WOOD_STATES_H__

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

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

// Name of a setting for a single game, such as "rts-ABCE" with the code of the game. "=" and the like would break the line
#define STATES_NAME_SIZE 16
static inline void statesName(char* aName,const char* aSetting,const char* aGame)
{
  char code[5]="";
  int f=open(aGame,O_RDONLY);
  if(f>=0) {if(lseek(f,12,SEEK_SET)!=12||read(f,code,4)!=4) code[0]=0;close(f);}
  strcpy(aName,aSetting);
  strcat(aName,"-");
  char* end=aName+strlen(aName);
  for(int ii=0;ii<4;++ii)
  {
    const char c=code[ii];
    *end++=((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z'))?c:'_';
  }
  *end=0;
}

typedef unsigned int (*TStates)(SStates*); // 0: no save states for this start
#endif
