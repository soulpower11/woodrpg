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

// Settings of single games: the file of the menu of Wood, see SAVE_INFO_EX in akmenu4/arm9/source/savemngr.h
#define GAME_LIST          "fat0:/__rpg/gamedata.bin"
#define GAME_LIST_MAGIC    0x42474b41
#define GAME_RESET         0x08   // flags
#define GAME_DMA           0x80
#define GAME_RESET_GLOBAL  0x0002 // flags2
#define GAME_DMA_GLOBAL    0x0008
#define GAME_STATES_OFF    0x2000 // flags2, none of both: global
#define GAME_STATES_ON     0x4000
#define GAME_DEFAULT       0x020e // flags2 of a new entry: reset, cheats, dma and sd save are global

enum {GAME_GLOBAL,GAME_ON,GAME_OFF};

typedef struct {unsigned int magic,itemSize,count,reserved;} SGameList;

typedef struct
{
  unsigned char id[18]; // title, code and checksum of the header
  unsigned char saveType,flags;
  unsigned int flags2,reserved[2];
} SGameEntry;

// Place of the game in the open file, 0: it is not there, aEntry is a new one then
static inline unsigned int findGame(int aFile,const char* aGame,SGameList* aList,SGameEntry* aEntry)
{
  unsigned char id[18];
  memset(id,0,sizeof(id));
  memset(aEntry,0,sizeof(*aEntry));
  int f=open(aGame,O_RDONLY);
  if(f>=0) {read(f,id,16);lseek(f,0x15e,SEEK_SET);read(f,id+16,2);close(f);}
  if(aFile>=0&&read(aFile,aList,sizeof(*aList))==(int)sizeof(*aList)&&GAME_LIST_MAGIC==aList->magic&&aList->itemSize>=24&&aList->itemSize<=512)
  {
    const unsigned int size=aList->itemSize<sizeof(*aEntry)?aList->itemSize:sizeof(*aEntry);
    for(unsigned int ii=0,place=sizeof(*aList);ii<aList->count;++ii,place+=aList->itemSize)
    {
      if(aList->itemSize!=size&&lseek(aFile,place,SEEK_SET)<0) break;
      if(read(aFile,aEntry,size)!=(int)size) break;
      if(!memcmp(aEntry->id,id,sizeof(id))) return place;
    }
  }
  else memset(aList,0,sizeof(*aList));
  memset(aEntry,0,sizeof(*aEntry));
  memcpy(aEntry->id,id,sizeof(id));
  aEntry->flags2=GAME_DEFAULT;
  return 0;
}

static inline unsigned int gameReset(const SGameEntry* aEntry) {return (aEntry->flags2&GAME_RESET_GLOBAL)?GAME_GLOBAL:((aEntry->flags&GAME_RESET)?GAME_ON:GAME_OFF);}
static inline unsigned int gameDma(const SGameEntry* aEntry) {return (aEntry->flags2&GAME_DMA_GLOBAL)?GAME_GLOBAL:((aEntry->flags&GAME_DMA)?GAME_ON:GAME_OFF);}
static inline unsigned int gameStates(const SGameEntry* aEntry) {return (aEntry->flags2&GAME_STATES_OFF)?GAME_OFF:((aEntry->flags2&GAME_STATES_ON)?GAME_ON:GAME_GLOBAL);}

typedef unsigned int (*TStates)(SStates*); // 0: no save states for this start
#endif
