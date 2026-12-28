/*
    edge.h - EDGE, memory card. For the menu, the loader and homebrew (dldi/edge_sd)

    The card passes commands of the SD protocol on. All commands and their order are in libioedge/README.md
    Only commands from that list may be sent: what others do is not known, the card has a chip of its own that must not be changed.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __EDGE_H__
#define __EDGE_H__

#include "edge_commands.h"
typedef unsigned char edg8;
typedef unsigned int edg32;
#define EDG_CR1H    (*(volatile edg8*)0x40001a1)
#define EDG_ROMCNT  (*(volatile edg32*)0x40001a4)
#define EDG_CMD     ((volatile edg8*)0x40001a8)
#define EDG_DATA    (*(volatile edg32*)0x4100010)

enum {EDG_NONE=0xa0406000,EDG_SHORT=0xa7406000,EDG_READ=0xa1406000,EDG_WRITE=0xe1406000};
enum {EDG_PLAIN=0,EDG_ANSWER=1,EDG_OPEN_READ=2,EDG_OPEN_WRITE=3,EDG_NEXT_READ=6,EDG_NEXT_WRITE=7,EDG_STOP_READ=EC_ANSWER,EDG_STOP_WRITE=EC_STOP_WRITE};
enum {EDG_WAIT_START=15000,EDG_WAIT=400000,EDG_WAIT_WRITE=100000}; //one question takes about 5 us

static edg32 edgRca; //address of the memory card, for the question about its status
static edg32 edgBytes; //1 - addresses are bytes, not sectors: card without SDHC

static void edgCommand(edg32 id,edg32 value,edg32 romcnt)
{
  while(EDG_ROMCNT&0x80000000) ;
  EDG_CR1H=0xc0;
  EDG_CMD[0]=id>>24;EDG_CMD[1]=id>>16;EDG_CMD[2]=id>>8;EDG_CMD[3]=id;
  EDG_CMD[4]=value>>24;EDG_CMD[5]=value>>16;EDG_CMD[6]=value>>8;EDG_CMD[7]=value;
  EDG_ROMCNT=romcnt;
}

// takes the answer, "count" words of it are kept
static void edgTake(edg32* to,edg32 count)
{
  edg32 state;
  do
  {
    state=EDG_ROMCNT;
    if(state&0x800000)
    {
      const edg32 data=EDG_DATA;
      if(count) {*to++=data;--count;}
    }
  } while(state&0x80000000);
}

static edg32 edgShort(edg32 id,edg32 value)
{
  edg32 data=0;
  edgCommand(id,value,EDG_SHORT);
  edgTake(&data,1);
  return data;
}

static edg32 edgWait(edg32 limit)
{
  for(;limit;--limit) if(edgShort((edg32)EC_STATUS<<24,0)&0x01010101) return 1;
  return 0;
}

static void edgPause(edg32 count) {while(count--) edgShort((edg32)EC_STATUS<<24,0);}
static void edgSd(edg32 form,edg32 command,edg32 value) {edgShort(((edg32)EC_SD<<24)|0x4000|(form<<16)|(command<<8)|(value>>24),value<<8);}
static void edgNext(edg32 form) {edgShort(((edg32)EC_SD<<24)|(form<<16),0);}
static void edgSpeed(edg32 value) {edgCommand(((edg32)EC_SPEED<<24)|(value<<16),0,EDG_NONE);while(EDG_ROMCNT&0x80000000) ;}

// first two words of the answer
static edg32 edgAsk(edg32 command,edg32 value,edg32* answer)
{
  edgSd(EDG_ANSWER,command,value);
  if(!edgWait(EDG_WAIT_START)) return 0;
  edgCommand((edg32)EC_ANSWER<<24,0,EDG_READ);
  edgTake(answer,2);
  return 1;
}

// start of the memory card, as after power on
static edg32 edgStartOnce(void)
{
  edg32 answer[2],sdhc,tries=0;
  edgSpeed(0);
  edgSd(EDG_PLAIN,0,0);
  if(!edgWait(EDG_WAIT_START)) return 0;
  edgPause(2000);
  sdhc=edgAsk(8,0x1aa,answer)&&(answer[1]&0xff)==0xaa;
  if(!sdhc)
  {
    edgSpeed(0);
    edgSd(EDG_PLAIN,0,0);
    edgWait(EDG_WAIT_START);
  }
  do
  {
    if(++tries>1000||!edgAsk(55,0,answer)||!edgAsk(41,sdhc?0x40fc0000:0xfc0000,answer)) return 0;
    edgPause(200);
  } while(!(answer[0]&0x8000));
  edgBytes=!(sdhc&&(answer[0]&0x4000));
  if(!edgAsk(2,0,answer)||!edgAsk(3,0,answer)) return 0;
  {
    const edg32 address=((answer[0]&0xff00)<<16)|(answer[0]&0xff0000);
    edgRca=address;
    if(!edgAsk(9,address,answer)||!edgAsk(7,address,answer)) return 0;
    if(!edgAsk(55,address,answer)||!edgAsk(6,2,answer)) return 0; //4 lines for data
    if(!edgAsk(16,512,answer)||!edgAsk(13,address,answer)) return 0;
  }
  edgSpeed(4);
  return 1;
}

static edg32 edgStart(void)
{
  for(edg32 tries=0;tries<3;++tries) if(edgStartOnce()) return 1;
  return 0;
}

static edg32 edgRead(edg32 sector,edg32 count,edg8* to)
{
  edg32 good=1;
  if(!count) return 1;
  edgSd(EDG_OPEN_READ,18,edgBytes?sector<<9:sector);
  while(1)
  {
    edg32 state;
    if(!edgWait(EDG_WAIT)) {good=0;break;}
    edgCommand((edg32)EC_TAKE<<24,0,EDG_READ);
    do
    {
      state=EDG_ROMCNT;
      if(state&0x800000)
      {
        const edg32 data=EDG_DATA;
        if((edg32)to&3) {to[0]=data;to[1]=data>>8;to[2]=data>>16;to[3]=data>>24;}
        else *(edg32*)to=data;
        to+=4;
      }
    } while(state&0x80000000);
    if(!--count) break;
    edgNext(EDG_NEXT_READ);
  }
  edgSd(EDG_STOP_READ,12,0);
  return edgWait(EDG_WAIT)&&good;
}

static void edgData(const edg8* from)
{
  edg32 state;
  edgCommand((edg32)EC_GIVE<<24,0,EDG_WRITE); //data comes before the command to write it
  do
  {
    state=EDG_ROMCNT;
    if(state&0x800000)
    {
      EDG_DATA=from[0]|(from[1]<<8)|(from[2]<<16)|((edg32)from[3]<<24);
      from+=4;
    }
  } while(state&0x80000000);
}

#ifndef EDG_COUNT
#define EDG_COUNT(what)
#endif

// asks the memory card itself: ready for data, state "transfer". It is needed after every CMD24, without it about one of 400
// writes got no answer (2 GB card)
static edg32 edgIdle(void)
{
  edg32 answer[2],limit;
  for(limit=0;limit<5000;++limit)
  {
    if(!edgAsk(13,edgRca,answer)) return 0;
    if(((answer[0]>>24)&0x1f)==9) return 1;
  }
  return 0;
}

static edg32 edgSame(edg32 sector,const edg8* with)
{
  edg32 state,same=1;
  edgSd(EDG_OPEN_READ,18,edgBytes?sector<<9:sector);
  if(!edgWait(EDG_WAIT)) return 0;
  edgCommand((edg32)EC_TAKE<<24,0,EDG_READ);
  do
  {
    state=EDG_ROMCNT;
    if(state&0x800000)
    {
      const edg32 data=EDG_DATA;
      if(data!=(with[0]|(with[1]<<8)|(with[2]<<16)|((edg32)with[3]<<24))) same=0;
      with+=4;
    }
  } while(state&0x80000000);
  edgSd(EDG_STOP_READ,12,0);
  return edgWait(EDG_WAIT)&&same;
}

// One sector is written with CMD24: the memory card takes no more than that. With CMD25 a write without an answer goes on
// with zeros in the sectors behind it. After a failure only a new start of the memory card helps: after CMD12 alone the
// next data were wrong
static edg32 edgWriteOne(edg32 sector,const edg8* from)
{
  for(edg32 tries=0;tries<4;++tries)
  {
    if(tries&&!edgStart()) return 0;
    edgData(from);
    edgSd(EDG_OPEN_WRITE,24,edgBytes?sector<<9:sector);
    if(!edgWait(EDG_WAIT_WRITE)) {EDG_COUNT(0);continue;}
    if(!edgIdle()) {EDG_COUNT(1);continue;}
    if(edgSame(sector,from)) return 1;
    EDG_COUNT(2);
  }
  return 0;
}

static edg32 edgWrite(edg32 sector,edg32 count,const edg8* from)
{
#ifndef _KERNEL_cyclods // not tested there
  // Many sectors at once: only with SDHC, there no write was ever seen without an answer. After a failure all of them are
  // written again, one by one
  if(!edgBytes&&count>7)
  {
    edg32 good=1,ii;
    for(ii=0;ii<count&&good;++ii)
    {
      edgData(from+(ii<<9));
      if(!ii) edgSd(EDG_OPEN_WRITE,25,sector);
      else edgNext(EDG_NEXT_WRITE);
      good=edgWait(EDG_WAIT_WRITE);
    }
    edgSd(EDG_STOP_WRITE,12,0);
    if(edgWait(EDG_WAIT_WRITE)&&edgIdle()&&good) return 1;
    EDG_COUNT(3);
    if(!edgStart()) return 0;
  }
#endif
  for(;count;--count,++sector,from+=512) if(!edgWriteOne(sector,from)) return 0;
  return 1;
}

#endif
