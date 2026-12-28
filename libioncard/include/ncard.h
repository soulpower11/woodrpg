/*
    ncard.h - N-Card and clones: table for games and memory for saves, see README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __NCARD_H__
#define __NCARD_H__

#include <nds/ndstypes.h>

#ifdef __cplusplus
extern "C" {
#endif

enum
{
  KNCardPart=16*1024,          //one entry of the table
  KNCardParts=16384,           //256 MB
  KNCardSave=256*1024,         //memory with battery
  KNCardTimingGame=0xb11802fe, //for the header of a game
  //from the menu to the loader, after the other parameters
  KNCardParamSlot=0x23fd90c,
  KNCardParamSave=0x23fd910
};

typedef enum
{
  ENCard4K,   //EEPROM 4 Kbit
  ENCard512K, //EEPROM 64 and 512 Kbit
  ENCard2M    //flash, 2 Mbit. For 1 Mbit too
} TNCardSave;

bool ncardInit(void);  //once at the start of the menu, before the first access to files
bool ncardFault(void);
typedef struct {u32 id,pages,sectors,files,table;  u32 retries; //wrong data from the card, right after reading again
} TNCardInfo; //chip, pages of a block, size, start of the files, table of blocks
void ncardInfo(TNCardInfo* aInfo);
// Completes every open block. Before that the new data is there, but a part of the old block is still used too
bool ncardFlush(void); //the card did not answer. Only a restart helps

// The table. All files have to be written before this, a write can move the parts of the game
bool ncardAddress(u32 aSector,u32* anAddress); //place in the chip of 16 KB from this sector on. false: not in one piece
u32 ncardPublish(const u32* aMap,u32 aCount);  //writes the table, or finds the same one. 0 - error
bool ncardActivate(u32 aSlot,TNCardSave aSave); //the card has no files after this, only the game
bool ncardReadGame(u32 anOffset,u32* aBuffer);  //512 bytes, after ncardActivate()

// The save memory, KNCardSave bytes
bool ncardReadSave(u8* aData);
bool ncardWriteSave(const u8* aData,const u8* aCurrent); //only parts which are not the same. aCurrent can be NULL

#ifdef __cplusplus
}
#endif

#endif
