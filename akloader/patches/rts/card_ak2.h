/*
    card_ak2.h - card access for save states, Acekard 2, R4iTT and others with the same hardware
    See patches/include/ak2/sd_core.s for the commands. No other one may be sent.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 5
#define CARD_STREAM 1 // a transfer stays open between reads of the game, sdState shows it

static void __attribute__((noinline)) cardSend(u32 id,u32 value,u32 romcnt)
{
  CARD_CMD=id;
  CARD_CMD2=value;
  CARD_ROMCNT=romcnt;
  while(CARD_ROMCNT&0x80000000) ;
}

static void __attribute__((noinline)) cardState(u32 state)
{
  do
  {
    CARD_CMD=0xc0;
    CARD_CMD2=0;
    CARD_ROMCNT=0xa7406004;
    while(!(CARD_ROMCNT&0x800000)) ;
  } while(((CARD_DATA>>4)&15)!=state);
}

static void cardSd(u32 id,u32 value) {cardSend(id,bswap(value),0xa0406050);}

static inline void cardReadOpen(u32 sector)
{
  CARD_CR1H=0x80;
  cardSd(0x120004d5,sector);
  cardState(7);
}

static void cardReadData(u32* p)
{
  CARD_CMD=0xb7;
  CARD_CMD2=0x1300;
  CARD_ROMCNT=0xa1406004;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) *p++=CARD_DATA;
  } while(st&0x80000000);
}

static inline void cardReadNext(u32 sector) {cardState(7);}

static __attribute__((noinline)) void cardReadStop(void)
{
  CARD_CR1H=0x80;
  cardState(7);
  cardSend(0x0c0001d5,0,0xa0406050);
  for(volatile u32 ii=0x100;ii;--ii) ;
  cardState(0);
}

static inline void cardWriteOpen(u32 sector) {CARD_CR1H=0x80;}

static void cardWriteData(u32 sector,const u32* p)
{
  cardSd(0x180005d5,sector);
  for(u32 ii=64;ii;--ii,p+=2) cardSend(p[0],p[1],0xa0406000);
  cardState(0);
}

static inline void cardWriteStop(void) {}
