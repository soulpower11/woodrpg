/*
    iointerface.c - Acekard 2, R4iTT and other cards with the same hardware (BL2CK OS)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds.h>
#include <ior4.h>
#include <common/rpg/iorpg.h>

// used by the driver
void waitByLoop(u32 count)
{
  for(;count;--count) asm volatile("");
}

// Wrong commands can write to the start chip of a card. So nothing is sent to one with an other id
bool isInserted(void) { return 0xfc2==ioRPG_CardReadChipID(); }
bool startup(void) { return isInserted()&&ioRPG_SDInitialize(); }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; }

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  if(1==numSecs) ioRPG_SDReadSingleSector(sector,buffer);
  else if(numSecs) ioRPG_SDReadMultiSector(sector,numSecs,buffer);
  return true;
}

// Writes of many sectors break the file system on r4dspro.com
bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
#ifdef _KERNEL_r4dspro
  for(u8* from=(u8*)buffer;numSecs;--numSecs,++sector,from+=512) ioRPG_SDWriteSingleSector(sector,from);
#else
  if(1==numSecs) ioRPG_SDWriteSingleSector(sector,buffer);
  else if(numSecs) ioRPG_SDWriteMultiSector(sector,numSecs,buffer);
#endif
  return true;
}

u32 isSDHC(void) { return 1; } //driver takes sectors for all sizes of card
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
