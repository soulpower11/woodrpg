/*
    card_ezp.h - card access for save states, EZ-Flash Parallel
    Commands follow the zlib licensed code of LNH-team/pico-loader for this card, (C) 2025 LNH team, see third_party.txt and
    patches/include/ezp/request.s

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 2
#define CARD_PACK 1 // states are compressed, a write takes very long
#define CARD_STREAM 0 // no transfer stays open between reads of the game
// The card gives a request that was not fetched before any other one. The menu does not start while the game has one, see stub.c

static void cardCommand(u32 id,u32 value)
{
  CARD_CR1H=0x80;
  CARD_CMD=id+0x1000000; // one sector
  CARD_CMD2=bswap(value);
}

// MOVE_READ to the buffer, MOVE_WRITE to the card, MOVE_CHECK returns 0 if both are the same. Reads are 4 sectors in one
// transfer: every fetch starts at the first sector of the request again, so they can not be fetched one by one.
// The last bit is a part of the pause, does not matter. Values are those of the driver which comes with the card
enum {MOVE_READ=0xa35a6000,MOVE_WRITE=0xe15a6000,MOVE_CHECK=0xa35a6001,WAIT_READ=0xa75860c9,WAIT_WRITE=0xa7586191};
// words - size of p, the rest of the transfer is ignored
static u32 __attribute__((noinline)) cardMove(u32 mode,u32* p,u32 words)
{
  u32 st,wrong=0;
  const u32* end=p+words;
  CARD_ROMCNT=mode;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000)
    {
      if(mode&0x40000000) CARD_DATA=*p++;
      else
      {
        const u32 v=CARD_DATA;
        if(p>=end) continue;
        wrong|=v^*p;
        if(!(mode&1)) *p=v;
        ++p;
      }
    }
  } while(st&0x80000000);
  return wrong;
}

// repeats the command until the answer is 0
static void cardReady(u32 mode)
{
  u32 zero=0;
  while(cardMove(mode,&zero,1)) ;
}

// 4 sectors after each other, this takes hardly longer than one. Only the first 'count' are used
static u32 __attribute__((noinline)) cardRead4(u32 sector,u32 mode,u32* p,u32 count)
{
  cardCommand(0xb9+0x3000000,sector);
  cardReady(WAIT_READ);
  cardCommand(0xba,0);
  return cardMove(mode,p,count*128);
}

// 4 sectors in one write, which takes the same time as one. More is not possible. The card answers "ready" for too long after it,
// a command which comes then is lost or gets old data: pause, read back, and write again if it is wrong. See
// patches/include/ezp/sd_write.s. The first read is before the write: 1 ms, and most of the memory is often the same as last
// time. A write takes 12 ms, but 21-24 ms if the sectors are in two blocks of 4 of the card. The first try has no pause, it was
// right every time in this order.
#define CARD_BLOCK 4
static void __attribute__((noinline)) cardWrite4(u32 sector,u32* p,u32 count)
{
  for(u32 pause=1;cardRead4(sector,MOVE_CHECK,p,count)&&pause<0x100000;pause=pause*2|0x4000)
  {
    u32 ii;
    for(ii=0;ii<count;++ii) {cardCommand(0xbb,ii);cardMove(MOVE_WRITE,p+ii*128,128);}
    cardCommand(0xbc-0x1000000+(count<<24),sector);
    cardReady(WAIT_WRITE);
    for(ii=pause;ii;--ii) asm volatile("");
  }
}

#ifndef CARD_STUB // the engine reads and writes single sectors, most of them after each other
static u32 block[CARD_BLOCK*128],blockSector,blockCount; // for reads: sectors which are left, for writes: which are there
static void __attribute__((noinline)) cardCopy(u32* to,const u32* p) {for(u32 ii=0;ii<128;++ii) to[ii]=p[ii];}

static void __attribute__((noinline)) cardReadOpen(u32 sector) {cardRead4(sector,MOVE_READ,block,4);blockCount=4;}
static inline void cardReadNext(u32 sector) {if(!blockCount) cardReadOpen(sector);}
static inline void cardReadData(u32* p) {cardCopy(p,block+(4-blockCount)*128);--blockCount;}
static inline void cardReadStop(void) {blockCount=0;}

static inline void cardWriteOpen(u32 sector) {blockCount=0;}
static void __attribute__((noinline)) cardWriteStop(void)
{
  if(blockCount) cardWrite4(blockSector,block,blockCount);
  blockCount=0;
}
static void cardWriteData(u32 sector,const u32* p)
{
  if(!blockCount) blockSector=sector;
  cardCopy(block+blockCount*128,p);
  ++blockCount;
  if(!((sector+1)%CARD_BLOCK)) cardWriteStop(); // never over the end of a block of the card
}
#endif
