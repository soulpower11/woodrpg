/*
    card_ncard.h - card access for the in-game menu, N-Card and its clones
    The menu of Wood puts the state file into the table of the game, so it is read like the game. Nothing is written there: the engine runs
    over code of the game which does not change, and the loader has made a copy of this code in the file. See libioncard/README.md
    Only a save state writes to the chip, into places which are only for that: nand.c

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 12
#define CARD_STREAM 0
#define CARD_READONLY
#define CARD_PACK 1
#define CARD_SHIFT(x) 0

// p: the answer. Commands: 0xb7 - data at an address, 0xc1 - settings
static void __attribute__((noinline)) cardCommand(u32 command,u32 value,u32 control,u32* p)
{
  CARD_CR1H=0x80;
  CARD_CMD=command|(bswap(value)<<8);
  CARD_CMD2=value&0xff;
  CARD_ROMCNT=control;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) *p++=CARD_DATA;
  } while(st&0x80000000);
}

static void cardSector512(u32 sector,u32* p) {cardCommand(0xb7,sector<<9,0xb11802fe,p);} // KNCardTimingGame

// slot: place of the table, as in ncard/dual.c
static __attribute__((noinline)) void cardSelect(u32 slot)
{
  u32 answer;
  for(u32 ii=7;ii<10;++ii) cardCommand(0xc1,(ii<<24)|(ii==8?slot:0),0xaf000000,&answer);
  cardCommand(0xc1,0x0fb40000,0xaf000000,&answer);
}

#ifndef CARD_STUB
static u32 cardNow;
static inline void cardReadOpen(u32 sector) {cardNow=sector;}
static inline void cardReadNext(u32 sector) {cardNow=sector;}
static inline void cardReadData(u32* p) {cardSector512(cardNow,p);}
static inline void cardReadStop(void) {}
static inline void cardWriteOpen(u32 sector) {}
static inline void cardWriteData(u32 sector,const u32* p) {}
static inline void cardWriteStop(void) {}
#endif
