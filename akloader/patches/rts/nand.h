/*
    nand.h - save states of N-Card in the flash memory, see nand.c

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __NAND_H__
#define __NAND_H__
#include "draw.h"

// Sectors of a place: the first block is for everything that is known in the end, its last page is the header
#define NAND_STATE 0x100000 // numbers of readSector() from here on: place<<14|sector
#define NAND_AT(place,sector) (NAND_STATE|((place)<<14)|(sector))
#define NAND_PAGE 2048

extern union UStates {SRtsStates s;u32 sector[128];} statesSector;
#define states statesSector.s
extern bool nandError;   //something could not be read
extern u32 nandSum;      //of all sectors since nandStart()
extern u8 nandOrder[RTS_STATES_BLOCKS]; //which block of the place is used for which part

void nandForget(void);   //the table was read, the chip has other page now
void nandRead(u32 sector,u32* p); //uses nandOrder
bool nandErase(u32 place,u32 block); //false: error. The block has to be closed
bool nandClose(u32 place,u32 block); //empty, but the file system still knows it
void nandStart(u32 place,u32 first); //sectors follow in one go from here on. Blocks after the first one are erased when it is their turn
bool nandPut(const u32* p); //one sector. 0 - empty
bool nandEnd(void);      //rest of the page, and closes the block
bool nandHeader(const u32* p); //the last page of the first block, it closes this block
u32 nandBad(void);       //the block of the last error
u32 saveMemorySum(const SConfig* c); //of the save of the game, 0 - not possible. Reads only
u32 sum(u32 v,const u32* p,u32 words);
#endif
