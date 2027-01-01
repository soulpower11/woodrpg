/*
    ezp.h - EZ-Flash Parallel, memory card. For the menu, the loader and homebrew (dldi/ezp_sd)

    Commands follow the zlib licensed code of LNH-team/pico-loader for this card, (C) 2025 LNH team, see third_party.txt.
    DS-Homebrew/DLDI has a driver for it as well (ez5n, (C) 2023-2024 lifehackerhansol) with the same commands. Up to 4 sectors for each command, that is
    2.5 times faster than single ones. The card answers to more than 4 with wrong data.
    A write takes about 10 ms. For a short time after it the card still answers "ready", also when it is not: a command which
    comes then is lost or gets old data. So there is a pause, and everything is read back and written again if it is wrong.
    Nothing is written if the card has the same data already.
    The card keeps a request until it is fetched and ignores other ones: never ask for something and leave it.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __EZP_H__
#define __EZP_H__

typedef unsigned char ezp8;
typedef unsigned int ezp32;
#define EZP_CR1H    (*(volatile ezp8*)0x40001a1)
#define EZP_ROMCNT  (*(volatile ezp32*)0x40001a4)
#define EZP_CMD     ((volatile ezp8*)0x40001a8)
#define EZP_DATA    (*(volatile ezp32*)0x4100010)
#define EZP_SECTORS 4 //for one command

// timing of the driver which comes with the card
enum {EZP_WAIT_READ=0xa75860c8,EZP_WAIT_WRITE=0xa7586190,EZP_READ=0xa05a6000,EZP_WRITE=0xe05a6000};

static void ezpCommand(ezp8 id,ezp8 count,ezp32 value)
{
  while(EZP_ROMCNT&0x80000000) ;
  EZP_CR1H=0xc0;
  EZP_CMD[0]=id;EZP_CMD[1]=0;EZP_CMD[2]=0;EZP_CMD[3]=count;
  EZP_CMD[4]=value>>24;EZP_CMD[5]=value>>16;EZP_CMD[6]=value>>8;EZP_CMD[7]=value;
}

static void ezpWait(ezp8 id,ezp8 count,ezp32 sector,ezp32 romcnt)
{
  ezp32 data,state;
  do
  {
    data=1;
    ezpCommand(id,count,sector);
    EZP_ROMCNT=romcnt;
    do
    {
      state=EZP_ROMCNT;
      if(state&0x800000) data=EZP_DATA;
    } while(state&0x80000000);
  } while(data);
}

static ezp32 ezpLast[16],ezpLastSize; //start of the data which was written last. Size 0: there was another read after its check

static void ezpRead(ezp32 sector,ezp32 count,ezp8* to)
{
  ezpLastSize=0;
  while(count)
  {
    const ezp32 part=count<EZP_SECTORS?count:EZP_SECTORS;
    const ezp8* end=to+part*512;
    ezp32 state;
    ezpWait(0xb9,part,sector,EZP_WAIT_READ);
    ezpCommand(0xba,0,0);
    EZP_ROMCNT=EZP_READ|((part<3?part:3)<<24); //512, 1024 or 2048 bytes
    do
    {
      state=EZP_ROMCNT;
      if(state&0x800000)
      {
        const ezp32 data=EZP_DATA;
        if(to>=end) continue; //3 sectors
        if((ezp32)to&3) {to[0]=data;to[1]=data>>8;to[2]=data>>16;to[3]=data>>24;}
        else *(ezp32*)to=data;
        to+=4;
      }
    } while(state&0x80000000);
    sector+=part;count-=part;
  }
}

// Single sectors in order: 4 are read at once and the rest is kept. Every write forgets them
static ezp32 ezpKept[512],ezpKeptSector=0xffffffff,ezpNext=0xffffffff;

static void ezpReadAhead(ezp32 sector,ezp32 count,ezp8* to)
{
  while(count&&sector-ezpKeptSector<EZP_SECTORS&&ezpKeptSector!=0xffffffff)
  {
    const ezp8* from=(const ezp8*)(ezpKept+(sector-ezpKeptSector)*128);
    if(((ezp32)to&3)==0) for(int ii=0;ii<128;++ii) ((ezp32*)to)[ii]=((const ezp32*)from)[ii];
    else for(int ii=0;ii<512;++ii) to[ii]=from[ii];
    ++sector;--count;to+=512;ezpNext=sector;
  }
  if(!count) return;
  if(count==1&&sector==ezpNext)
  {
    ezpKeptSector=0xffffffff;
    ezpRead(sector,EZP_SECTORS,(ezp8*)ezpKept);
    ezpKeptSector=sector;
    ezpReadAhead(sector,1,to);
    return;
  }
  ezpRead(sector,count,to);
  ezpNext=sector+count;
}

static bool ezpSame(ezp32 sector,ezp32 count,const ezp8* from) //count: up to EZP_SECTORS
{
  const ezp8* end=from+count*512;
  ezp32 state,wrong=0;
  ezpWait(0xb9,count,sector,EZP_WAIT_READ);
  ezpCommand(0xba,0,0);
  EZP_ROMCNT=EZP_READ|((count<3?count:3)<<24);
  do
  {
    state=EZP_ROMCNT;
    if(state&0x800000)
    {
      const ezp32 data=EZP_DATA;
      if(from>=end) continue; //3 sectors
      wrong|=data^(from[0]|(from[1]<<8)|(from[2]<<16)|((ezp32)from[3]<<24));
      from+=4;
    }
  } while(state&0x80000000);
  return !wrong;
}

static void ezpWrite4(ezp32 sector,ezp32 count,const ezp8* from) //count: up to EZP_SECTORS, in one block of the card
{
  for(ezp32 ii=0;ii<count;++ii) //the card has a buffer for each of them
  {
    ezp32 state;
    ezpCommand(0xbb,1,ii);
    EZP_ROMCNT=EZP_WRITE|(1<<24);
    do
    {
      state=EZP_ROMCNT;
      if(state&0x800000)
      {
        EZP_DATA=from[0]|(from[1]<<8)|(from[2]<<16)|((ezp32)from[3]<<24);
        from+=4;
      }
    } while(state&0x80000000);
  }
  ezpWait(0xbc,count,sector,EZP_WAIT_WRITE);
}

static bool ezpDiffers(const ezp8* from)
{
  const ezp8* last=(const ezp8*)ezpLast;
  for(ezp32 ii=0;ii<ezpLastSize;++ii) if(last[ii]!=from[ii]) return true;
  return false;
}

// A read that comes too early gets the data of the read before. If that was the same as what is written now, a lost write would
// look right, and the next read could get old data: bad for the file system. So every write has a read before it which was different
// For many new blocks in a row, as in a copy, this read is left out: the last read was the check of the block before, and if that one
// is different, its data can not look right here. Every 8th one is still read, the rest can be the same as on the card
static ezp32 ezpFresh; //blocks in a row which were not the same

static bool ezpWrite(ezp32 sector,ezp32 count,const ezp8* from)
{
  ezpKeptSector=0xffffffff;
  while(count)
  {
    ezp32 part=EZP_SECTORS-sector%EZP_SECTORS; //sectors in two blocks of the card take twice as long
    if(part>count) part=count;
    const bool look=ezpFresh<8||!(ezpFresh&7)||!ezpDiffers(from);
    bool same=look&&ezpSame(sector,part,from);
    if(same) ezpFresh=0; else ++ezpFresh;
    for(ezp32 checks=6;!same;++checks) //some memory cards need much longer at times, the last try waits up to half a second
    {
      if(checks>9) {ezpLastSize=0;return false;}
      ezpWrite4(sector,part,from);
      ezp32 pause=1; //none for the first look: often it is right already, and if not the next one comes later
      for(ezp32 ii=0;ii<checks+4&&!same;++ii)
      {
        for(ezp32 jj=pause;jj;--jj) asm volatile("");
        same=ezpSame(sector,part,from);
        pause=pause<0x800?0x800:pause*2;
      }
    }
    for(ezpLastSize=0;ezpLastSize<sizeof(ezpLast);++ezpLastSize) ((ezp8*)ezpLast)[ezpLastSize]=from[ezpLastSize];
    sector+=part;count-=part;from+=part*512;
  }
  return true;
}

#endif
