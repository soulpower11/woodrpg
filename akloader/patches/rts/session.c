/*
    session.c - things of a state that belong to this start of the game, not to the time of the save.
    The loader puts code for the save file in the game, it knows the place of this file on the memory card. It has to be
    of now: the save file can be at other place, or the state is from other card. Addresses of the loader are different for
    each kind of card as well.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

#define HEADER_SPEED R32(0x23ffe60)
// Games with DSi features have the header there again (0x2fffa80) and take the timing for the id of the card from it.
// They check the id with each read, a wrong one stops the game
#define HEADER2_SPEED R32(0x23ffae0)
#define HEADER2_GAME R32(0x23ffa8c)
#define HEADER_GAME R32(0x23ffe0c)
static u32 bootInfo[4];
#define BOOT_INFO(ii) R32(0x23ff800+((ii)&1)*4+((ii)>>1)*0x400) // 0x27ff800, 0x27ffc00: id at the start of the console

u32 driver[256];
static u32 speed; //of the card in the header of the game, the loader changes it
static u32 wramPlace; //places: where the loader has put it, and in memory of arm7 where the game copies it
static bool found;

static bool isDriver(const u32* p) {return p[0]==0xe28fc001&&p[1]==0xe12fff1c&&p[2]==0xb0ffb5ff;} //start of sd_save.s
static void words(u32* to,const u32* from,u32 size) {for(size=(size+3)>>2;size;--size) *to++=*from++;}
static bool arm9Code(const SConfig* c) {return c->driver<0x2300000;} //save_nand.s, always stays there

// before the state is loaded
void sessionKeep(const SConfig* c)
{
  found=false;wramPlace=0;speed=HEADER_SPEED;
  for(u32 ii=0;ii<4;++ii) bootInfo[ii]=BOOT_INFO(ii);
  if(!c->driver||c->driverSize>sizeof(driver)) return;
  if(arm9Code(c)||isDriver((const u32*)c->driver)) {words(driver,(const u32*)c->driver,c->driverSize);found=true;}
  for(u32 pos=0x37f8000;pos<0x3810000-16&&!wramPlace&&!arm9Code(c);pos+=WORK_SIZE-16)
  {
    const u32 size=0x3810000-pos<WORK_SIZE?0x3810000-pos:WORK_SIZE;
    arm7(CMD_COPY,pos,(u32)WORK,size);
    for(u32 ii=0;ii+3<=size/4;++ii) if(isDriver(WORK+ii)) {wramPlace=pos+ii*4;break;}
  }
  if(wramPlace&&!found)
  {
    arm7(CMD_COPY,wramPlace,(u32)WORK,c->driverSize);
    words(driver,WORK,c->driverSize);
    found=true;
  }
}

#ifndef CARD_READONLY
// Timing of the card for data of the game, 0x40001a4. By CARD_ID, see KGameRomCtrl, KOrrHigh and KOrrLow in patches_da.cpp
static const u32 timing[]={0xa1180000,0xa1416000,0xa1416000,0xa1446000,0xa1586000,0xa1416000,0xa1416000
#ifdef CARD_PLAIN
  ,0xa1184000
#endif
};
#define TIMINGS (sizeof(timing)/sizeof(timing[0]))
static bool replace(u32* p,u32 count,const u32* from,const u32* to)
{
  bool found=false;
  for(;count;--count,++p)
  {
    if(*p>>25!=0x50) continue;
    for(u32 ii=0;ii<3;++ii) if(*p==from[ii]) {*p=to[ii];found=true;break;}
  }
  return found;
}

// The game compares the id of the card with the one from its start
u32 chipId(void)
{
  flush();
  CARD_CR1H=0x80;
  CARD_CMD=0xb8;CARD_CMD2=0;
  CARD_ROMCNT=0xa7000000|(timing[CARD_ID]&0xffffff);
  u32 id=0,st;
  do {st=CARD_ROMCNT;if(st&0x800000) id=CARD_DATA;} while(st&0x80000000);
  return id;
}

#else
u32 chipId(void) {return 0;}
#endif

static void chipChange(u32 from,u32 to)
{
  // It is somewhere in the variables of the game. A number like this can be there by chance too, but not often
  for(u32 write=0,count=0;write<2;++write)
    for(u32 a=0x2000000;a<0x2400000;a+=4)
    {
      if(a==RTS_X) a+=RTS_X_ALL;
      if(R32(a)!=from) continue;
      if(write) R32(a)=to; else if(++count>8) return;
    }
}

static bool inRam(u32 address) {return address-0x2000000<0x400000&&!(address&3)&&address-RTS_X>=RTS_X_ALL;}

// after it
void sessionApply(const SConfig* c,u32 keepStart,u32 keepSize,u32 list,u32 sectors,u32 card,u32 chip)
{
#ifndef CARD_READONLY
  if(c->lastTarget) R32(c->lastTarget)=0xffffffff; //of other time
  // the next game takes the id from there as well
  const u32 id=now.h.chip;
  if(chip&&id&&chip!=id) chipChange(chip,id);
#endif
  for(u32 ii=0;ii<4;++ii) BOOT_INFO(ii)=bootInfo[ii];
#ifndef CARD_READONLY
  if(card!=CARD_ID&&card<TIMINGS&&timing[card]!=timing[CARD_ID])
  {
    // games can have the value in a variable
    const u32 before=(HEADER_SPEED&~0x7000000)|0xa1000000,now=(speed&~0x7000000)|0xa1000000;
    const u32 from[3]={timing[card],before|timing[card],before},to[3]={timing[CARD_ID],now|timing[CARD_ID],now};
    for(u32 a=0x2000000;a<0x2400000;a+=0x1000) if(a-RTS_X>=RTS_X_SIZE&&a-keepStart>=keepSize) replace((u32*)a,0x400,from,to);
    replace((u32*)0x1ff8000,0x2000,from,to);
    replace((u32*)(getDtcm()&~0xfff),0x1000,from,to);
    for(u32 ii=0;ii<RTS_SWAP_SECTORS;++ii)
    {
      readSector(RTS_SWAP_SECTOR+ii,WORK);
      if(replace(WORK,128,from,to)) writeSector(RTS_SWAP_SECTOR+ii,WORK);
    }
  }
#endif
  if(found)
  {
    u32* p=(u32*)c->driver;
    if(arm9Code(c)||isDriver(p)) words(p,driver,c->driverSize);
    if(wramPlace)
    {
      arm7(CMD_COPY,wramPlace,(u32)WORK,16);
      if(isDriver(WORK))
      {
        words(WORK,driver,c->driverSize);
        arm7(CMD_COPY,(u32)WORK,wramPlace,c->driverSize);
      }
    }
  }
  if(HEADER2_GAME==HEADER_GAME&&HEADER2_SPEED==HEADER_SPEED) HEADER2_SPEED=speed;
  HEADER_SPEED=speed;
  if(!c->patches) return;
  const u32* p=(const u32*)c->patches;
  const u32 count=p[0];
  ++p;
  if(sectors*512>WORK_SIZE) sectors=0; //as if the state had no list
  for(u32 ii=0;ii<sectors;++ii) readSector(list+ii,WORK+ii*128);
  if(sectors&&WORK[0]==count)
  {
    // The same list of the time of the save. Addresses of the loader and timing of the card can be different.
    // Some functions of the game run from itcm, they are copied by the game
    const u32* old=WORK+1;
    for(u32 ii=0;ii<count;++ii,p+=2,old+=2)
    {
      if(p[0]!=old[0]||p[1]==old[1]) continue;
      if(inRam(p[0])&&R32(p[0])==old[1]) R32(p[0])=p[1];
      else if(ii&&p[-2]==p[0]-4)
      {
        // Some games move a part of their code when they start (Animal Crossing). The word before has to be the same too
        for(u32 a=0x2000004;a<0x2400000;a+=4)
        {
          if(a==RTS_X) a+=RTS_X_ALL;
          if(R32(a)==old[1]&&R32(a-4)==p[-1]) R32(a)=p[1];
        }
      }
      for(u32 a=0x1ff8000;a<0x2000000;a+=4) if(R32(a)==old[1]) R32(a)=p[1];
    }
  }
  else for(u32 ii=0;ii<count;++ii,p+=2)
  {
    if(inRam(p[0])&&R32(p[0])-keepStart<keepSize&&p[1]-keepStart<keepSize) R32(p[0])=p[1];
  }
}
