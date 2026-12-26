/*
    iointerface.c - Ace3DS+ / R4iLS

    Based on libior4. Differences from the original R4: sectors are addressed
    directly instead of by byte, and the write status command carries a checksum.
    Command details follow the zlib licensed Ace3DS+ DLDI driver,
    Copyright (C) 2023 lifehackerhansol (https://github.com/DS-Homebrew/DLDI).

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds.h>
#include <nds/card.h>
#include <ior4.h>

#ifdef __BLOCKSDS__
#define CARD_DATA_RD REG_CARD_DATA_RD
#endif

#define CTRL_READ_4B    0xa7586000
#define CTRL_READ_512B  0xa1586000
#define CTRL_WRITE_512B 0xe1586000

static void aceCommand(u8* command,u8 id,u32 sector)
{
  command[7]=id;
  command[6]=(sector>>24)&0xff;
  command[5]=(sector>>16)&0xff;
  command[4]=(sector>>8)&0xff;
  command[3]=sector&0xff;
  command[2]=0;
  command[1]=0;
  command[0]=0;
}

static void aceWaitReady(u8* command)
{
  u32 data;
  do
  {
    data=0xffffffff;
    cardWriteCommand(command);
    REG_ROMCTRL=CTRL_READ_4B;
    do
    {
      if(REG_ROMCTRL&CARD_DATA_READY) data=CARD_DATA_RD;
    } while(REG_ROMCTRL&CARD_BUSY);
  } while(data);
}

static void aceReadSector(u32 sector,u8* destination)
{
  u8 command[8];
  u8* target=destination+512;
  aceCommand(command,0xb9,sector);
  aceWaitReady(command);
  aceCommand(command,0xba,0);
  cardWriteCommand(command);
  REG_ROMCTRL=CTRL_READ_512B;
  do
  {
    if(REG_ROMCTRL&CARD_DATA_READY)
    {
      u32 data=CARD_DATA_RD;
      if(destination<target)
      {
        if((u32)destination&3)
        {
          destination[0]=data;
          destination[1]=data>>8;
          destination[2]=data>>16;
          destination[3]=data>>24;
        }
        else *(u32*)destination=data;
        destination+=4;
      }
    }
  } while(REG_ROMCTRL&CARD_BUSY);
}

static void aceWriteSector(u32 sector,const u8* source)
{
  u8 command[8];
  const u8* target=source+512;
  u32 data=0;
  aceCommand(command,0xbb,sector);
  cardWriteCommand(command);
  REG_ROMCTRL=CTRL_WRITE_512B;
  do
  {
    if(REG_ROMCTRL&CARD_DATA_READY)
    {
      if(source<target)
      {
        data=source[0]|(source[1]<<8)|(source[2]<<16)|(source[3]<<24);
        source+=4;
      }
      CARD_DATA_RD=data;
    }
  } while(REG_ROMCTRL&CARD_BUSY);
  aceCommand(command,0xbc,sector);
  command[0]=command[7]^command[6]^command[5]^command[4]^command[3];
  aceWaitReady(command);
}

bool startup(void) { return true; }
bool isInserted(void) { return true; }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; }

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  u8* ptr=(u8*)buffer;
  for(;numSecs;--numSecs,++sector,ptr+=512) aceReadSector(sector,ptr);
  return true;
}

bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
  const u8* ptr=(const u8*)buffer;
  for(;numSecs;--numSecs,++sector,ptr+=512) aceWriteSector(sector,ptr);
  return true;
}

u32 isSDHC(void) { return 1; } //sector addressing
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
