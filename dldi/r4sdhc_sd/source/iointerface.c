/*
    iointerface.c - R4 SDHC of r4sdhc.com and ndslr4.com, driver for homebrew. Same commands as in libior4, but it does not need libnds.
    The original R4 has its own driver, see dldi/r4ds_sd

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <stdbool.h>
#include <stdint.h>

#define CARD_CR1H   (*(volatile uint8_t*)0x40001a1)
#define CARD_ROMCNT (*(volatile uint32_t*)0x40001a4)
#define CARD_CMD    ((volatile uint8_t*)0x40001a8)
#define CARD_DATA   (*(volatile uint32_t*)0x4100010)

// How the card is asked, 0x40001a4. The one of r4-dsl.net is only safe without encryption: in a DSi it stops with the first encrypted command
#ifdef CARD_PLAIN
#define PORT 0x184000
#else
#define PORT 0x586000
#endif

static void command(uint32_t id,uint32_t address)
{
  CARD_CR1H=0xc0;
  CARD_CMD[0]=id;
  CARD_CMD[1]=address>>24;CARD_CMD[2]=address>>16;CARD_CMD[3]=address>>8;CARD_CMD[4]=address;
  CARD_CMD[5]=CARD_CMD[6]=CARD_CMD[7]=0;
}

static uint32_t answer(void)
{
  uint32_t data=0xffffffff,state;
  CARD_ROMCNT=0xa7000000|PORT;
  do
  {
    state=CARD_ROMCNT;
    if(state&0x800000) data=CARD_DATA;
  } while(state&0x80000000);
  return data;
}

static void ready(uint32_t id,uint32_t address)
{
  do command(id,address); while(answer());
}

static uint32_t info(void) { command(0xb0,0);return answer(); }

// The card takes numbers of sectors if it has a program which can do that, otherwise bytes. Same as isSDHC in libior4: it is asked only once.
// B0 is the only command without a second try, and with a wrong answer all addresses are wrong. So bytes are used only after the same answer twice
static uint8_t mode; // 0 - not known, 1 - sectors, 2 - bytes
static bool known(void)
{
  uint32_t last=0,tries;
  for(tries=1000;!mode&&tries;--tries)
  {
    const uint32_t now=info();
    if(now==0xb56801f4) mode=1;
    else if(4==(now&7)&&now==last) mode=2;
    last=now;
  }
  return mode;
}
bool DLDI_Startup(void) { mode=0;return known(); }
bool DLDI_IsInserted(void) { return known(); }
bool DLDI_ClearStatus(void) { return true; }
bool DLDI_Shutdown(void) { return true; }

bool DLDI_ReadSectors(uint32_t sector,uint32_t count,void* buffer)
{
  uint8_t* p=(uint8_t*)buffer;
  if(!known()) return false;
  const uint32_t bits=mode==1?0:9;
  if(bits&&(sector>=0x800000||count>0x800000-sector)) return false; // addresses are bytes, 32 bits
  for(;count;--count,++sector)
  {
    uint32_t state;
    ready(0xb9,sector<<bits);
    command(0xba,sector<<bits);
    CARD_ROMCNT=0xa1000000|PORT;
    do
    {
      state=CARD_ROMCNT;
      if(state&0x800000)
      {
        const uint32_t data=CARD_DATA;
        if((uint32_t)p&3) {p[0]=data;p[1]=data>>8;p[2]=data>>16;p[3]=data>>24;}
        else *(uint32_t*)p=data;
        p+=4;
      }
    } while(state&0x80000000);
  }
  return true;
}

bool DLDI_WriteSectors(uint32_t sector,uint32_t count,const void* buffer)
{
  const uint8_t* p=(const uint8_t*)buffer;
  if(!known()) return false;
  const uint32_t bits=mode==1?0:9;
  if(bits&&(sector>=0x800000||count>0x800000-sector)) return false; // addresses are bytes, 32 bits
  for(;count;--count,++sector)
  {
    uint32_t state;
    command(0xbb,sector<<bits);
    CARD_ROMCNT=0xe1000000|PORT;
    do
    {
      state=CARD_ROMCNT;
      if(state&0x800000)
      {
        CARD_DATA=((uint32_t)p&3)?p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24:*(const uint32_t*)p;
        p+=4;
      }
    } while(state&0x80000000);
    ready(0xbc,sector<<bits);
  }
  return true;
}
