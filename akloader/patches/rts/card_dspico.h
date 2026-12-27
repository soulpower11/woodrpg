/*
    card_dspico.h - card access for save states, DSpico
    Commands follow the zlib licensed code of LNH-team/dspico-dldi, (C) 2025 LNH team, see third_party.txt. See patches/include/dspico/request.s for the order of them.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "card.h"
#define CARD_ID 3
#define CARD_STREAM 0 // no transfer stays open between reads of the game
#define CARD_READY 0x27446001 // see setupTransfer in patches/include/ezp/card_dma.s

// also waits for the end. p is not used if there is no data. The answer of E4 is the last word
static u32 __attribute__((noinline)) cardMove(u32 id,u32 value,u32 romcnt,u32* p)
{
  u32 st,v=0;
  CARD_CR1H=0x80;
  CARD_CMD=id;
  CARD_CMD2=bswap(value);
  CARD_ROMCNT=romcnt;
  do
  {
    st=CARD_ROMCNT;
    if(st&0x800000)
    {
      if(romcnt&0x40000000) CARD_DATA=*p++;
      else {v=CARD_DATA;if(p) *p++=v;}
    }
  } while(st&0x80000000);
  return v;
}

static void __attribute__((noinline)) cardWait(void) {while(!cardMove(0xe4,0,0xa7446000,0)) ;}
static void __attribute__((noinline)) cardAsk(u32 sector) {cardWait();cardMove(0xe3,sector,0xa0406000,0);cardWait();}

static inline void cardReadOpen(u32 sector) {cardAsk(sector);}
static void __attribute__((noinline)) cardReadData(u32* p) {cardMove(0xe5,0,0xa1446000,p);}
static inline void cardReadNext(u32 sector) {cardWait();} // the card reads the next one without a command
static inline void cardReadStop(void) {}

// flags: 2 - first sector, 1 - last one. The card has two buffers: 'wait' from the third sector on
enum {CARD_FIRST=2,CARD_LAST=1};
static void __attribute__((noinline)) cardSend(u32 sector,const u32* p,u32 flags,u32 wait)
{
  if(wait) cardWait();
  cardMove(0x980de1f6|(flags<<24),sector,0xe1486000,(u32*)p);
}

#ifdef CARD_STUB
static inline void cardWriteAll(u32 sector,const u32* p,u32 count) // more than 1
{
  const u32 last=sector+count-1;
  cardWait();
  cardSend(sector,p,CARD_FIRST,0);
  for(u32 wait=0;sector!=last;wait=1) {p+=128;++sector;cardSend(sector,p,sector==last,wait);}
  cardWait();
  cardAsk(sector);
}
#else // the number of sectors is not known: one is kept back
static u32 heldData[128],heldSector,heldCount;
static inline void cardWriteOpen(u32 sector) {heldCount=0;cardWait();}
static void __attribute__((noinline)) cardWriteHeld(u32 last)
{
  cardSend(heldSector,heldData,(heldCount==1?CARD_FIRST:0)|last,heldCount>2);
}
static void cardWriteData(u32 sector,const u32* p)
{
  if(heldCount) cardWriteHeld(0);
  ++heldCount;heldSector=sector;
  for(u32 ii=0;ii<128;++ii) heldData[ii]=p[ii];
}
static void __attribute__((noinline)) cardWriteStop(void)
{
  if(!heldCount) return;
  cardWriteHeld(CARD_LAST);
  if(heldCount>1) cardWait();
  heldCount=0;
  cardAsk(heldSector);
}
#endif
