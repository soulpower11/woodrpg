/*
    fast.c - saves of 4 Mbit on N-Card: the loops for all data

    This part is in the game itself, in the place of its own code for the save. That is mostly the fast memory of arm7, the memory of
    bank.c takes 5 times as long. There are 890 bytes. It works at each address, so no tables and no variables here.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "bank.h"

static NOINLINE void start(u32 aFirst,u32 aSecond,u32 aControl) //8 bytes of a command, first one is the highest
{
  while(ROMCTRL&KBusy);
  for(u32 ii=0;ii<4;++ii)
  {
    COMMAND[ii]=aFirst>>24;
    COMMAND[ii+4]=aSecond>>24;
    aFirst<<=8;aSecond<<=8;
  }
  ROMCTRL=aControl;
}

static inline u32 receive(void)
{
  while(!(ROMCTRL&KReady));
  return FIFO;
}

static inline void send(u32 aValue)
{
  while(!(ROMCTRL&KReady));
  FIFO=aValue;
}

NOINLINE u32 word(u32 aFirst,u32 aSecond,u32 aControl)
{
  start(aFirst,aSecond,aControl);
  return receive();
}

NOINLINE void readSector(u32* aData)
{
  start(0xd0000000,0,0xa1000000);
  for(u32 ii=0;ii<128;++ii) aData[ii]=receive();
}

NOINLINE void sendSector(const u32* aData)
{
  start(0xd3000000,aData[0]&0xff,0xe1000008);
  u32 value=aData[0];
  for(u32 ii=1;ii<129;++ii)
  {
    const u32 next=ii<128?aData[ii]:0xff;
    send((value>>8)|(next<<24));
    value=next;
  }
}

//---- memory with battery. Each byte is in a word of 16 bits

NOINLINE void window(u32 aValue) //0: commands go to this memory, 0x21: normal
{
  word(0xc10d0000|aValue<<8,0,0xaf000000);
  while(ROMCTRL&KBusy);
}

u32 sramPart(u32* aData,bool aCompare); //sd_save.s

// Only complete parts of 256 bytes. aCompare: not 0 if there are different bytes, nothing is written to aData
NOINLINE u32 sramRead(u32 aPos,u32* aData,u32 aSize,bool aCompare)
{
  u32 res=0;
  window(0);
  for(;aSize;aSize-=256,aPos+=256,aData+=64)
  {
    const u32 at=0x08000000+aPos*2;
    start(at>>8,at<<24,0xa9180000);
    res|=sramPart(aData,aCompare);
  }
  window(0x21);
  return res;
}

// The second command has to follow the first one at once
NOINLINE void sramWrite(u32 aPos,const u8* aData,u32 aSize)
{
  window(0);
  while(aSize)
  {
    u32 part=128-(aPos&127);
    if(part>aSize) part=aSize;
    const u32 at=0x08000000+aPos*2;
    word(0x87000000|at>>8,at<<24|aData[0]<<8,0xaf000000);
    start((1<part)?0x7e000000|aData[1]<<8:0,(2<part)?0x7e000000|aData[2]<<8:0,0xe9000000);
    for(u32 ii=3;ii<131;++ii) send(ii<part?0x7e|aData[ii]<<16:0);
    aPos+=part;aData+=part;aSize-=part;
  }
  window(0x21);
}

