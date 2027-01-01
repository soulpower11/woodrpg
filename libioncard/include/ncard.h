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
  KNCardParamSave=0x23fd910,
  KNCardParamBanks=0x23fd914,  //TNCardBanks
  KNCardParamSlot2=0x23fd924,  //second table, 0: the game has only one
  KNCardParamMenu=0x23fd928,   //table with the boot file of Wood + number of its first part there, 0: no way back from the game
  KNCardParamRts=0x23fd92c,    //the same for the file of the in-game menu, 0: no menu
  KNCardParamCode=0x23fd930,   //KNCardCodeBlocks sectors: blocks of this file for the code of the game, see ncardStore()
  KNCardCodeBlocks=3,
  KNCardParamSum=0x23fd93c,    //only for homebrew: sum of the programs in the boot file, see ReadBootloader
  KNCardBankFirst=0x400000,    //the area for banks
  KNCardBankEnd=0x600000
};

typedef enum
{
  ENCard4K,   //EEPROM 4 Kbit
  ENCard512K, //EEPROM 64 and 512 Kbit
  ENCard2M    //flash, 2 Mbit. For 1 Mbit too
} TNCardSave;

// Saves of 4 Mbit: the save memory has only one half, the other one is in a "bank" of 256 KB in the flash memory. The bank of the half
// in the save memory is empty. The code in the game is akloader/patches/ncard/bank.c
typedef struct
{
  u32 bank[2]; //0: not used
  u32 pages;   //of a block
  u32 live;    //which half is in the save memory
} TNCardBanks;

// Saves of 8 and 16 Mbit use the same words, with 0 as the second one: place of the save file in the table of the game, 0, count of its pages,
// first free place in the save memory. The code in the game is akloader/patches/ncard/pages.c

typedef enum
{
  ENCardBankData,
  ENCardBankEmpty,
  ENCardBankBad //not complete, or can not be read
} TNCardBank;

bool ncardInit(void);  //once at the start of the menu, before the first access to files
bool ncardFault(void);
typedef struct {u32 id,pages,sectors,files,table;  u32 retries; //wrong data from the card, right after reading again
} TNCardInfo; //chip, pages of a block, size, start of the files, table of blocks
void ncardInfo(TNCardInfo* aInfo);
// Completes every open block. Before that the new data is there, but a part of the old block is still used too
bool ncardFlush(void); //the card did not answer. Only a restart helps

// The table. All files have to be written before this, a write can move the parts of the game
bool ncardAddress(u32 aSector,u32* anAddress); //place in the chip of 16 KB from this sector on. false: not in one piece
u32 ncardMoves(void);                          //how many times ncardAddress() has finished a block. Places from before can be wrong then
u32 ncardKnown(const u32* aMap,u32 aCount);    //so many of the first places are in a table which is in the card already
u32 ncardPublish(const u32* aMap,u32 aCount);  //writes the table, or finds the same one. 0 - error
// Games of more than 256 MB have two tables of KNCardParts, see akloader/patches/ncard/dual.c
bool ncardPublish2(const u32* aMap,u32* aSlots);  //2*KNCardParts places
// Table for the boot file of Wood, for the way back from a game. The next tables do not overwrite what is kept
bool ncardKeepMenu(const u32* aMap,u32 aCount);  //keeps this table if it is there already, writes nothing. 0 parts: keeps nothing
void ncardKeep(const u32* aSlots);               //both tables of the game
// The last search for a place, a letter for each block. k: written, m: kept for the menu or the game, -: not tried,
// b: marked as bad or data of another program, e: not erased, n: not empty after it, w: not written, v: wrong data after it
const char* ncardTableStates(void);
bool ncardCheckTables(const u32* aSlots);        //does the card show the right data with both of them. For the loader, before ncardActivate()
bool ncardActivate(u32 aSlot,TNCardSave aSave); //the card has no files after this, only the game
bool ncardReadGame(u32 anOffset,u32* aBuffer);  //512 bytes, after ncardActivate()

bool ncardSelect(u32 aSlot);                    //another table, after ncardActivate()

u32 ncardBlockSize(void);
// Writes new data into a whole block of a file, at the same place in the chip, so the tables stay right. The rest of the block is lost.
// Writes nothing if the data is there already
bool ncardStore(u32 aSector,const void* aData,u32 aSize);

// Blocks for save states, the game writes them by itself
bool ncardBlockStart(u32 aSector); //is it the first sector of a block
bool ncardStateBlock(u32 aSector,u32* aPlace,bool aWrite); //address + number in the file system. aWrite: writes zeros if it is not complete

// The save memory, KNCardSave bytes
bool ncardReadSave(u8* aData);
bool ncardWriteSave(const u8* aData,const u8* aCurrent); //only parts which are not the same. aCurrent can be NULL

// Banks, KNCardSave bytes
bool ncardBankValid(u32 aBank);
TNCardBank ncardReadBank(u32 aBank,u8* aData);
bool ncardEraseBank(u32 aBank);
bool ncardWriteBank(u32 aBank,const u8* aData); //erases it, and checks the data
bool ncardTestBank(u32 aBank,bool aUsed,u8* aWork); //a new one: writes two patterns, then erases it. aUsed: also if it is not empty

enum //why the last function for a bank failed
{
  ENCardBankOk,
  ENCardBankAddress,
  ENCardBankMarked, //bad in the factory
  ENCardBankUsed,
  ENCardBankErase,  //status of the chip
  ENCardBankBlank,  //not empty after it was erased
  ENCardBankProgram,
  ENCardBankVerify
};
u32 ncardBankError(u32* aPage); //page in the bank

#ifdef __cplusplus
}
#endif

#endif
