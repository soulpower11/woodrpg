/*
    card_r4ds.h - card access for save states, original R4
    Same as Ace3DS+, but with addresses in bytes (the callers shift them) and without a checksum. See libior4

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
// How the card is asked, 0x40001a4. The one of r4-dsl.net is only safe without encryption: in a DSi it stops with the first encrypted command
#ifdef CARD_PLAIN
#define PORT 0x184000
#define CARD_ID 7 // other cards do not know it: their games would read this way too
#else
#define PORT 0x586000
#define CARD_ID 4
#endif
#define CARD_STREAM 0 // no transfer stays open between reads of the game
#define CARD_PACK 1 // states are compressed, a write is slow: 2.2 ms for a sector on R4 SDHC, a read 0.8 ms
#define CARD_COMPARE 1 // what is on the card already is not written again

// sector: address in bytes, or the number of the sector (R4 SDHC with a changed program for the card)
static void cardCommand(u32 id,u32 sector,u32 last)
{
  sector=bswap(sector);
  CARD_CMD=id|(sector<<8);
  CARD_CMD2=(sector>>24)|(last<<24);
}

// about 10 us. Other code for this card always needs some time between two commands
static void cardPause(void) {for(u32 ii=0xc0;ii;--ii) asm volatile("");}

// repeats the command until the answer is 0. With a pause before and after each command
static void __attribute__((noinline)) cardReady(void)
{
  u32 data;
  do
  {
    cardPause();
    CARD_ROMCNT=0xa7000000|PORT;
    while(!(CARD_ROMCNT&0x800000)) ;
    data=CARD_DATA;
    while(CARD_ROMCNT&0x80000000) ;
  } while(data);
  cardPause();
}

static void cardReadOpen(u32 sector)
{
  CARD_CR1H=0x80;
  cardCommand(0xb9,sector,0);
  cardReady();
}

// The address of cardReadOpen stays in the registers. The first R4 does not look at it here, R4 SDHC needs it
static void cardReadData(u32* p)
{
  R8(0x40001a8)=0xba;
  CARD_ROMCNT=0xa1000000|PORT;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) *p++=CARD_DATA;
  } while(st&0x80000000);
}

static inline void cardReadNext(u32 sector) {cardReadOpen(sector);}
static inline void cardReadStop(void) {}

static inline void cardWriteOpen(u32 sector) {CARD_CR1H=0x80;}

static void cardWriteData(u32 sector,const u32* p)
{
  cardCommand(0xbb,sector,0);
  CARD_ROMCNT=0xe1000000|PORT;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) CARD_DATA=*p++;
  } while(st&0x80000000);
  cardCommand(0xbc,sector,0);
  cardReady();
}

static inline void cardWriteStop(void) {}
