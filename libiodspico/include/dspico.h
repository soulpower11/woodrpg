/*
    dspico.h - DSpico, memory card. For the menu, the loader and homebrew (dldi/dspico_sd)

    Commands follow the zlib licensed code of LNH-team: dspico-firmware, dspico-dldi. (C) 2025 LNH team, see third_party.txt.
    A command that comes while the memory card is busy stops the firmware of the card, so E4 ("is it ready?") is repeated before
    every one. After the end of a write was seen E4 never says "ready" again until something is read. So each write ends with a
    read, and everything can start with E4. See also akloader/patches/include/dspico/request.s

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __DSPICO_H__
#define __DSPICO_H__

typedef unsigned char dsp8;
typedef unsigned int dsp32;
#define DSP_CR1H    (*(volatile dsp8*)0x40001a1)
#define DSP_ROMCNT  (*(volatile dsp32*)0x40001a4)
#define DSP_CMD     ((volatile dsp8*)0x40001a8)
#define DSP_DATA    (*(volatile dsp32*)0x4100010)

enum {DSP_ASK=0xa0406000,DSP_POLL=0xa7446000,DSP_READ=0xa1444000,DSP_WRITE=0xe1486000};
enum {DSP_FIRST=2,DSP_LAST=1};

static void dspCommand(dsp32 id,dsp32 value,dsp32 romcnt)
{
  while(DSP_ROMCNT&0x80000000) ;
  DSP_CR1H=0xc0;
  DSP_CMD[0]=id>>24;DSP_CMD[1]=id>>16;DSP_CMD[2]=id>>8;DSP_CMD[3]=id;
  DSP_CMD[4]=value>>24;DSP_CMD[5]=value>>16;DSP_CMD[6]=value>>8;DSP_CMD[7]=value;
  DSP_ROMCNT=romcnt;
}

static dsp32 dspReady(void)
{
  dsp32 data=0,state;
  dspCommand(0xe4000000,0,DSP_POLL);
  do
  {
    state=DSP_ROMCNT;
    if(state&0x800000) data=DSP_DATA;
  } while(state&0x80000000);
  return data;
}

static void dspWait(void) {while(!dspReady()) ;}

// the sector can be fetched after this
static void dspAsk(dsp32 sector)
{
  dspCommand(0xe3000000,sector,DSP_ASK);
  dspWait();
}

// Other programs can leave the card in the state where E4 never ends, it is the same after power on.
// The time is enough for the end of a write
static void dspStart(void)
{
  for(dsp32 ii=0x14000;ii;--ii) if(dspReady()) return;
  dspAsk(0);
}

static void dspRead(dsp32 sector,dsp32 count,dsp8* to)
{
  if(!count) return;
  dspWait();
  dspAsk(sector);
  while(1)
  {
    dsp32 state;
    dspCommand(0xe5000000,0,DSP_READ);
    do
    {
      state=DSP_ROMCNT;
      if(state&0x800000)
      {
        const dsp32 data=DSP_DATA;
        if((dsp32)to&3) {to[0]=data;to[1]=data>>8;to[2]=data>>16;to[3]=data>>24;}
        else *(dsp32*)to=data;
        to+=4;
      }
    } while(state&0x80000000);
    if(!--count) break;
    dspWait(); //the card reads the next sector without a command
  }
}

static void dspWrite(dsp32 sector,dsp32 count,const dsp8* from)
{
  dsp32 flags=DSP_FIRST;
  if(!count) return;
  dspWait();
  for(dsp32 ii=0;ii<count;++ii)
  {
    dsp32 state;
    if(ii>1) dspWait(); //the card has two buffers
    if(ii+1==count) flags|=DSP_LAST;
    dspCommand(0xf6e10d98|flags,sector+ii,DSP_WRITE);
    do
    {
      state=DSP_ROMCNT;
      if(state&0x800000)
      {
        DSP_DATA=from[0]|(from[1]<<8)|(from[2]<<16)|((dsp32)from[3]<<24);
        from+=4;
      }
    } while(state&0x80000000);
    flags=0;
  }
  if(count>1) dspWait();
  dspWait();
  dspAsk(sector+count-1);
}

#endif
