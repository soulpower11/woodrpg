/*
    stub.c - save states, the part that always stays in the memory of the game

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#if defined(CARD_dstt)
#include "card_dstt.h"
#elif defined(CARD_ezp)
#define CARD_STUB
#include "card_ezp.h"
#elif defined(CARD_dspico)
#define CARD_STUB
#include "card_dspico.h"
#elif defined(CARD_edge)
#define CARD_STUB
#include "card_edge.h"
#elif defined(CARD_ncard)
#define CARD_STUB
#include "card_ncard.h"
#elif defined(CARD_ak2)
#include "card_ak2.h"
#elif defined(CARD_r4ds)
#include "card_r4ds.h"
#else
#include "card_ace3dsp.h"
#endif
#ifndef CARD_SHIFT
#define CARD_SHIFT(x) (x)
#endif
#ifndef CARD_READY
#define CARD_READY 0x27586001
#endif
#include "rts.h"
#include "config.h"
void flushAll(void);
#ifdef CARD_ncard
#define HOLD 5 //frames. The same in stub.s
#else
#define HOLD 8
#endif

#define SHARED (c->shared) // keys of arm7, +4 sdState, +12 state of the handler of arm7, +16 its place

typedef void (*TEngine)(u32 anAction,SConfig* aConfig,u32* aFrame,u32 aFinish);

#ifdef CARD_ncard
// start is in sectors of the table, shift is the place of the table
static __attribute__((noinline)) u32 read(u32 sector,u32 count,u32 shift) //gives the sum of the data, the same as in the loader
{
  u32 sum=0;
  const u32 end=sector+count;
  for(u32* p=(u32*)RTS_X;sector<end;++sector)
  {
    cardSector512(sector,p);
    for(u32 ii=128;ii;--ii) sum=sum*33+*p++;
  }
  return sum;
}
#else
static void read(u32 sector,u32 count,u32 shift)
{
  u32* p=(u32*)RTS_X;
#ifdef CARD_BLOCK // sectors come after each other there, shift is always 0. Up to 3 sectors more at the end do no harm
  for(;(s32)count>0;count-=4,sector+=4,p+=512) cardRead4(sector,MOVE_READ,p,4);
#else
  cardReadOpen(sector<<CARD_SHIFT(shift));
  while(1)
  {
    cardReadData(p);p+=128;
    if(!--count) break;
    ++sector;
    cardReadNext(sector<<CARD_SHIFT(shift));
  }
  cardReadStop();
#endif
}
#endif

#ifdef CARD_ncard
static __attribute__((noinline)) void end(SConfig* c)
{
  const u32* tables=(const u32*)c->lastTarget;
  const u32 game=tables?tables[tables[2]]:c->keyLoad;
  if(game) cardSelect(game);
  // the game can be about to read the id of the card, other commands are always written again
  volatile u32* card=(volatile u32*)0x40001a0;
  card[2]=0xb8;
  *(volatile u16*)card=c->port;
  *(volatile u32*)(SHARED+12)=-2;
}
#endif

static void work(u32 action,SConfig* c,u32* frame)
{
  const u32 rom=CARD_ROMCNT;
#if CARD_STREAM
  volatile u32* sdState=(volatile u32*)(SHARED+4);
#endif
  // Command of the card for the next read of the game is ready
#if CARD_STREAM
  const u32 ready=*sdState;
#elif defined(CARD_ncard)
  const u32 ready=0; //the game reads by itself
  if(R32(SHARED+4)) return; //arm7 stores a save of 4 Mbit now, see ncard/bank.c
#else
  // The driver leaves this value when the command to read a sector is there, see setupTransfer. The game writes its own
  // with the start of the transfer. The command itself (0x40001a8) can not be read in melonDS, maybe on consoles as well
  const u32 ready=(rom==CARD_READY);
#endif
  // both bits are cleared while the code of the loader uses the card, 0x2000 stays there after a game used infrared.
  // Size of the last transfer is 4 bytes when a sector is ready and the game is about to read it.
  if((rom&0x80000000)||!(R16(0x40001a0)&0x6000)||(ready&&((rom>>24)&7)==7)) return;
  volatile u32* dma=(volatile u32*)0x40000b8;
  for(u32 ii=4;ii;--ii,dma+=3) if((*dma>>27)>=0x15) return; //dma is on for card, gba slot or 3d
  // 3d is often busy at the start of a frame, it is ready soon
  if(R16(0x4000304)&8)
  {
    volatile u32* gx=(volatile u32*)0x4000600;
    for(u32 ii=0x4000;(*gx&0x0c004000)!=0x04000000;) if(!--ii) return;
    // Polygons are not in a state: wait until the game has not started to draw the next picture. Some never stop
    if(gx[1]&&c->held<12) return;
  }
  // stop arm7: it stays in the loop of its handler and writes keys there
  volatile u32* state=(volatile u32*)(SHARED+12);
  volatile u16* keys=(volatile u16*)SHARED;
  *state=-20;
  *keys=0xffff;
  u32 ii=0x80000;
  do
  {
    c->held=R16(0x4000100); //when arm7 stops, for the engine. It clears this
    if(!--ii) {*state=-2;return;}
  }
  while(*keys==0xffff);

#if CARD_STREAM
  if(*sdState) cardReadStop();
  *sdState=0;
#endif
  flushAll();
#ifdef CARD_ncard
  if(c->lastTarget|c->keyLoad) cardSelect(c->shift);
  // What the game or its cheats have changed there, compared to the copy
  SChanges* changes=c->changes;
  u32 count=0;
  u32* memory=(u32*)RTS_X;
  for(u32 sector=c->start+RTS_SWAP_SECTOR;memory<(u32*)(RTS_X+RTS_CODE_SECTORS*512);++sector)
  {
    cardSector512(sector,changes->sector);
    for(u32 ii=0;ii<128;++ii,++memory) if(changes->sector[ii]!=*memory)
    {
      if(count==c->changesMax) {end(c);return;} //it could not come back
      changes->word[count].address=(u32)memory;
      changes->word[count++].value=*memory;
    }
  }
  changes->count=count;
#else
  const u32* p=(const u32*)RTS_X;
  u32 sector=c->start+RTS_SWAP_SECTOR;
#ifdef CARD_BLOCK
  for(u32 ii=RTS_SWAP_SECTORS/4;ii;--ii,p+=512,sector+=4) cardWrite4(sector,(u32*)p,4);
#elif defined(CARD_dspico)
  cardWriteAll(sector,p,RTS_SWAP_SECTORS); // shift is always 0
#elif defined(CARD_edge)
  cardWriteAll(sector,(u32*)p,RTS_SWAP_SECTORS,c->shift);
#else
  cardWriteOpen(sector<<c->shift);
  for(u32 ii=RTS_SWAP_SECTORS;ii;--ii,p+=128,++sector) cardWriteData(sector<<c->shift,p);
  cardWriteStop();
#endif
#endif
#ifdef RTS_LOW
  read(c->start+RTS_ENGINE_LOW,RTS_ENGINE_SECTORS,c->shift);
#else
  read(c->start+RTS_ENGINE_SECTOR,RTS_ENGINE_SECTORS,c->shift);
#endif
  flushAll();
  // After a load all memory and the stack are of the time of the save, nothing from above can be used.
  // The engine leaves the right content of its own memory at the place for it.
  ((TEngine)RTS_X)(action,c,frame,(u32)c+c->finish);
}

void rtsEnd(SConfig* c)
{
#ifdef CARD_ncard
  u32 count=16; //single wrong bits are possible
  while(read(c->start+RTS_SWAP_SECTOR,RTS_CODE_SECTORS,0)!=c->sum&&--count) ;
  for(count=c->changes->count;count--;) *(u32*)c->changes->word[count].address=c->changes->word[count].value;
  end(c);
#else
  read(c->start+RTS_SWAP_SECTOR,RTS_SWAP_SECTORS,c->shift);
#endif
  flushAll();
#ifndef CARD_ncard
  // the game can be about to read the id of the card, other commands are always written again
  volatile u32* card=(volatile u32*)0x40001a0; //one base for both is shorter
  card[2]=0xb8;
  *(volatile u16*)card=c->port;
  *(volatile u32*)(SHARED+12)=-2;
#endif
  R16(0x4000204)=c->owner;
}

void rtsMain(u32 keys,SConfig* c,u32* frame)
{
  volatile u32* io=(volatile u32*)0x4000204;
  if(!(io[3]&io[4]&1)) return; //only in vblank
  if(++c->held>90) c->held=0; //busy for too long
  if(c->held<=HOLD) c->wish=keys; //keys of a longer combination of the game are pressed one after another
  if(c->held<HOLD) return;
  // Not in the code of the loader: it is different for each card, a state would come back to a wrong place there.
  // Registers of the stub, of resetpatch9 (5) and of the bios (6) are on the stack, the last one is the address in the game.
  // The loader is in the same 16 KB as the stub
  if(!((frame[14+5+5]^(u32)c)>>14)) return;
  if(R32(SHARED+0x80)) return; //the game uses the card, lock of the sdk
  // the sdk gives the card to arm7 when it is not used, registers are not visible then
  const u16 owner=*(volatile u16*)io;
  c->owner=owner;
  // and arm7 comes first in main memory. It waits there while arm9 works, so this is changed as well
  *(volatile u16*)io=owner&~0x8800;
  c->port=R16(0x40001a0);
#ifdef CARD_ncard
  if((c->port&0x2040)!=0x2040) work(ACTION_MENU,c,frame); //there is nothing else. Not while arm7 sends something to the save chip
#else
  work(c->wish==c->keyMenu?ACTION_MENU:c->wish==c->keySave?ACTION_SAVE:ACTION_LOAD,c,frame);
#endif
  *(volatile u16*)io=owner;
}
