/*
    card_ace3dsp.h - card access for save states, Ace3DS+ / R4iLS
    Commands follow the zlib licensed Ace3DS+ driver of DS-Homebrew/DLDI, (C) 2023 lifehackerhansol, see third_party.txt.
    Each sector is a transfer of its own, nothing has to be stopped.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 1 // in states: they have code of the loader for this card
#define CARD_STREAM 0 // no transfer stays open between reads of the game

static void cardCommand(u32 id,u32 sector,u32 last)
{
  sector=bswap(sector);
  CARD_CMD=id|(sector<<8);
  CARD_CMD2=(sector>>24)|(last<<24);
}

// repeats the command until the answer is 0
static void cardReady(void)
{
  u32 data;
  do
  {
    CARD_ROMCNT=0xa7586000;
    while(!(CARD_ROMCNT&0x800000)) ;
    data=CARD_DATA;
    while(CARD_ROMCNT&0x80000000) ;
  } while(data);
}

static void cardReadOpen(u32 sector)
{
  CARD_CR1H=0x80;
  cardCommand(0xb9,sector,0);
  cardReady();
}

static void cardReadData(u32* p)
{
  CARD_CMD=0xba;
  CARD_CMD2=0;
  CARD_ROMCNT=0xa1586000;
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
  CARD_ROMCNT=0xe1586000;
  u32 st;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000) CARD_DATA=*p++;
  } while(st&0x80000000);
  cardCommand(0xbc,sector,(0xbc^sector^(sector>>8)^(sector>>16)^(sector>>24))&0xff);
  cardReady();
}

static inline void cardWriteStop(void) {}
