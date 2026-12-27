/*
    card_dstt.h - card access for save states, DSTT hardware with SDHC (r4i-sdhc.com and others)
    Commands follow the zlib licensed code of DS-Homebrew/DLDI for this hardware.
    (C) 2023 lifehackerhansol, see third_party.txt.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 0
#define CARD_STREAM 1 // a transfer stays open between reads of the game, sdState shows it

static u32 card4(void)
{
  CARD_ROMCNT=0xa7180000;
  while(!(CARD_ROMCNT&0x800000)) ;
  return CARD_DATA;
}

static void cardPoll(u32 cmd)
{
  R8(0x40001a8)=cmd;
  while(card4()) ;
}

// end of a command, then wait. One function: the stub has a size limit
static __attribute__((noinline)) void cardDone(u32 cmd)
{
  card4();
  cardPoll(cmd);
}

static void cardParam(u32 cmd,u32 param,u32 tail)
{
  param=bswap(param);
  CARD_CMD=cmd|(param<<8);
  CARD_CMD2=(param>>24)|tail;
}

static void cardHost(u32 sdio,u32 param)
{
  cardParam(0x51,param,(sdio<<8)|0x10000);
  cardDone(0x50);
  R8(0x40001a8)=0x52;
  card4();
}

static void cardWriteDone(void)
{
  R8(0x40001a8)=0x56;
  cardDone(0x50);
}

static inline void cardReadOpen(u32 sector)
{
  CARD_CR1H=0x80;
  cardParam(0x54,sector,0);
  cardDone(0x80);
}

static void cardReadData(u32* p)
{
  R8(0x40001a8)=0x81;
  CARD_ROMCNT=0xa1180000;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) *p++=CARD_DATA;
  } while(st&0x80000000);
}

static inline void cardReadNext(u32 sector)
{
  CARD_CMD=0x51;
  CARD_CMD2=0x70000;
  cardDone(0x80);
}

static inline void cardReadStop(void) {CARD_CR1H=0x80;cardHost(12,0);}

static inline void cardWriteOpen(u32 sector)
{
  CARD_CR1H=0x80;
  cardHost(25,sector);
}

static void cardWriteData(u32 sector,const u32* p)
{
  cardWriteDone(); // of the sector before, does nothing for the first one
  R8(0x40001a8)=0x82;
  CARD_ROMCNT=0xe1180000;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) CARD_DATA=*p++;
  } while(st&0x80000000);
  cardPoll(0x50);
}

static inline void cardWriteStop(void)
{
  cardHost(12,0);
  cardWriteDone();
}
