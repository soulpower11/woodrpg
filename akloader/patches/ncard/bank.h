/*
    bank.h - code for saves of 4 Mbit in two parts, see bank.c

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __BANK_H__
#define __BANK_H__

#include <stdbool.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

#define NOINLINE __attribute__((noinline))

#define SPICNT  (((vu8*)0x40001a1)[0])
#define COMMAND ((vu8*)0x40001a8)
#define ROMCTRL (*(vu32*)0x40001a4)
#define FIFO    (*(vu32*)0x4100010)
#define EXMEM   (*(vu16*)0x4000204)
#define BUSY    (*(vu32*)0x27fff64) //no way back to the menu now, see resetpatch9.s. Other cards have the state of their driver there

enum
{
  KPage=2048,
  KBusy=0x80000000,
  KReady=0x00800000,
  KReply=0xa7000000,
  KAddress=0xb7000001
};

// Results are 0 if everything is right
u32 word(u32 aFirst,u32 aSecond,u32 aControl); //8 bytes of a command, first one is the highest. Returns the first word of the answer
u32 eccPart(const u32* aData,u32* aAll); //of 512 bytes: xor of the places of all words with an odd number of bits. aAll: xor of all words
void readSector(u32* aData); //512 bytes from the flash memory, after the command for the place
void sendSector(const u32* aData);
u32 sramRead(u32 aPos,u32* aData,u32 aSize,bool aCompare); //from the save memory, only complete parts of 256 bytes. aCompare: not 0 if there are different bytes, aData stays
void sramWrite(u32 aPos,const u8* aData,u32 aSize);

#endif
