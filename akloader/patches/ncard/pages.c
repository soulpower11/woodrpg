/*
    pages.c - saves of 8 and 16 Mbit on N-Card, runs on arm7 inside of a game

    The save memory has only 2 Mbit. The save file stays in the flash memory, and the table of the game shows it after the game, so it is
    read like the game. Pages which the game changes go to the save memory. The menu puts them into the file at its next start. Nothing is
    written to the flash memory while the game runs.

    There is space for about 950 pages (240 KB) since the last start of the menu. If it is full, the game gets an error.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "bank.h"
#include "pages.h"

typedef struct // filled by the loader, the same place as TState in bank.c. Must stay in memory when the game restarts itself
{
  u32 base;   //of the save file in the table of the game
  u32 zero;
  u32 count;  //pages of the save
  u32 next;   //first free place
  u8* buffer; //2 KB
  u32 unused;
} TState;

typedef struct
{
  u32 result;
  u32 unused[2];
  u32 source;
  u32 target;
  u32 size;
} TInfo;

typedef enum {ERead,EWrite,EVerify} TType;

enum
{
  KNone=0xffff,
  KList=512,    //places in the buffer: 0 - from the file, then entries, then a page
  KPart=768
};

static NOINLINE void readFile(u32 anAddress,u32* aData) //512 bytes
{
  while(ROMCTRL&KBusy);
  COMMAND[0]=0xb7;
  for(u32 ii=1;ii<5;++ii,anAddress<<=8) COMMAND[ii]=anAddress>>24;
  for(u32 ii=5;ii<8;++ii) COMMAND[ii]=0;
  ROMCTRL=0xb11802fe; //KNCardTimingGame
  for(u32 state;(state=ROMCTRL)&KBusy;) if(state&KReady) *aData++=FIFO;
}

static NOINLINE u32 store(u32 aPos,const u8* aData,u32 aSize,u8* aBuffer) //in one part of 256 bytes. Writes can fail, so check them
{
  for(u32 pass=0;pass<4;++pass)
  {
    sramWrite(aPos,aData,aSize);
    sramRead(aPos&~255,(u32*)aBuffer,256,false);
    u32 same=0;
    while(same<aSize&&aBuffer[(aPos&255)+same]==aData[same]) ++same;
    if(same==aSize) return 0;
  }
  return 1;
}

static NOINLINE u32 find(TState* aState,u32 aPage)
{
  const u32 at=PAGES_INDEX+aPage*4;
  sramRead(at&~255,(u32*)(aState->buffer+KList),256,false);
  const u32 entry=*(u32*)(aState->buffer+KList+(at&255));
  return PAGES_VALID(entry,PAGES_PLACES(aState->count))?(entry&0xffff):KNone;
}

static u32 change(TState* aState,const u8* aData,u32 aPos,u32 aSize,u32 aPlace,const u8* anOld) //in one page
{
  const u32 data=PAGES_DATA(aState->count),in=aPos&255;
  u8* part=aState->buffer+KPart;
  if(aPlace!=KNone) return store(data+aPlace*PAGES_PAGE+in,aData,aSize,part);
  const u32 place=aState->next;
  if(place>=PAGES_PLACES(aState->count)) return 1;
  // The entry is the last thing, so after a power cut there is the old page or the complete new one
  u8* page=aState->buffer+KPart+256;
  for(u32 ii=0;ii<PAGES_PAGE;++ii) page[ii]=(ii-in<aSize)?aData[ii-in]:anOld[ii];
  const u32 entry=PAGES_ENTRY(place);
  if(store(data+place*PAGES_PAGE,page,PAGES_PAGE,part)) return 1;
  aState->next=place+1;
  return store(PAGES_INDEX+aPos/PAGES_PAGE*4,(const u8*)&entry,4,part);
}

void bankMain(TState* aState,TInfo* anInfo,TType aType)
{
  if(!(EXMEM&0x800)) return; //the card belongs to arm9
  SPICNT=0xc0;
  BUSY=1;
  u8* data=(u8*)(ERead==aType?anInfo->target:anInfo->source);
  u32 pos=ERead==aType?anInfo->source:anInfo->target,rest=anInfo->size,last=~0;
  while(rest)
  {
    pos&=aState->count*PAGES_PAGE-1;
    u32 part=PAGES_PAGE-(pos&255);
    if(part>rest) part=rest;
    const u32 place=find(aState,pos/PAGES_PAGE);
    const u8* old=aState->buffer+KPart;
    if(place!=KNone) sramRead(PAGES_DATA(aState->count)+place*PAGES_PAGE,(u32*)old,256,false);
    else
    {
      if(pos>>9!=last) readFile(aState->base+(pos&~511),(u32*)aState->buffer);
      last=pos>>9;
      old=aState->buffer+(pos&256);
    }
    const u8* from=old+(pos&255);
    u32 same=0;
    if(ERead==aType) for(;same<part;++same) data[same]=from[same];
    else while(same<part&&data[same]==from[same]) ++same;
    if(same<part&&(EVerify==aType||change(aState,data,pos,part,place,old)))
    {
      anInfo->result=1;
      break;
    }
    data+=part;pos+=part;rest-=part;
  }
  BUSY=0;
}
