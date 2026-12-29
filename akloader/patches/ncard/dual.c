/*
    dual.c - games of more than 256 MB on N-Card, runs on arm9 inside of a game

    The card shows a game with a table of 16384 parts of 16 KB. Bigger games have two tables, and this code changes them before the game
    reads something in the other half. Nothing is written to the flash memory. The idea, the commands for a change while dma waits for
    the card and the places of the first and last parts are from XuluMenu (dual/runtime.c).

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <stdbool.h>

typedef unsigned int u32;
typedef volatile unsigned short vu16;
typedef volatile unsigned int vu32;

#define AUXSPICNT (*(vu16*)0x40001a0)
#define ROMCTRL   (*(vu32*)0x40001a4)
#define COMMAND   ((vu32*)0x40001a8)
#define FIFO      (*(vu32*)0x4100010)
#define IME       (*(vu32*)0x4000208)
#define DMA(n)    ((vu32*)(0x40000b0+(n)*12))

enum
{
  KHalf=0x10000000,
  KBusy=0x80000000,
  KReady=0x00800000,
  KWait=1<<21,
  KTargetMode=3<<21
};

typedef struct // filled by the loader, same order there. Stays in memory when the game restarts itself
{
  u32 slot[2];
  u32 active;
  u32 retries; //only for the test
} TState;

// The game can not know about an error, and wrong data could get into its save. So it stops here, with a red picture
static __attribute__((noinline,noreturn)) void stop(void)
{
  IME=0;
  *(vu32*)0x4000000=0x10000;
  *(vu16*)0x400006c=0;
  *(vu16*)0x5000000=31;
  while(true);
}

static __attribute__((noinline)) void idle(void)
{
  for(u32 ii=0;ROMCTRL&KBusy;) if(++ii==KWait) stop();
}

static __attribute__((noinline)) void write(u32 aCommand,u32 aValue)
{
  COMMAND[0]=aCommand|((aValue>>24)<<8)|((aValue>>8)&0xff00)<<8|(aValue&0xff00)<<16;
  COMMAND[1]=aValue&0xff;
}

static __attribute__((noinline)) bool set(u32 aValue)
{
  write(0xc1,aValue);
  ROMCTRL=0xaf000000;
  for(u32 ii=0;;)
  {
    const u32 control=ROMCTRL; //once for both bits
    if(control&KReady) break;
    if(!(control&KBusy)) return false;
    if(++ii==KWait) stop();
  }
  (void)FIFO;
  idle();
  return true;
}

static inline bool cardDma(u32 aControl) //turned on and waits for the card
{
  return (aControl&0xb8000000)==0xa8000000;
}

void dual(u32 aCommand,u32 anAddress,TState* aState)
{
  idle();
  const u32 ime=IME;
  IME=0;
  idle(); //an interrupt could have used the card
  const u32 aux=AUXSPICNT;
  if(0xb7==aCommand)
  {
    anAddress&=2*KHalf-1;
    const u32 half=anAddress/KHalf;
    if(half!=aState->active)
    {
      u32 control[4];
      for(u32 ii=0;ii<4;++ii)
      {
        control[ii]=DMA(ii)[2];
        if(cardDma(control[ii])) DMA(ii)[2]=0; //it would take the answers
      }
      AUXSPICNT=0x8000;
      for(u32 pass=0;;++pass)
      {
        if(set(0x07000000)&&set(0x08000000|aState->slot[half])&&set(0x09000000)&&set(0x0fb40000)) break;
        if(pass==3) stop();
        ++aState->retries;
      }
      aState->active=half;
      for(u32 ii=0;ii<4;++ii) if(cardDma(control[ii])) DMA(ii)[2]=control[ii];
    }
    // One dma can be for many sectors. If it is stopped above, it starts again with the target in its register, so that always has to be
    // the one of the next sector. A running dma does not look at the register, and the game writes it for a new one
    for(u32 ii=0;ii<4;++ii) if(cardDma(DMA(ii)[2])&&!(DMA(ii)[2]&KTargetMode)) DMA(ii)[1]+=512;
    if(half) //see NCardPrepare() in the menu
    {
      anAddress-=KHalf;
      if(anAddress<0x8000) anAddress+=KHalf-0x8000; //the card does not show the first 32 KB
      else if(anAddress>=KHalf-0x8000) anAddress=KHalf-0xc000+(anAddress&0x3fff); //the last 3 parts are the same
    }
  }
  AUXSPICNT=0xc000|(aux&0x1fff);
  write(aCommand,anAddress);
  IME=ime;
}
