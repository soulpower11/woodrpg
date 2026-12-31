/*
    iointerface.c - DSTT with SDHC (r4i-sdhc.com and others)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds.h>
#include <ior4.h>
#include <common/scdssdhc/scdssdhc.h>

// used by the driver
void waitByLoop(u32 count)
{
  for(;count;--count) asm volatile("");
}

static bool failed=false; //a read did not work, also not after new starts of the card
bool ioFailed(void) { return failed; }

bool startup(void) { return SCDSSDHC_SDInitialize(); }
bool isInserted(void) { return true; }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; }

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  if(!numSecs||SCDSSDHC_SDReadMultiSector(sector,buffer,numSecs)) return true; //some cards fail if both kinds of reads are used
  failed=true;
  return false;
}

bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
  if(1==numSecs) SCDSSDHC_SDWriteSingleSector(sector,buffer);
  else if(numSecs) SCDSSDHC_SDWriteMultiSector(sector,buffer,numSecs);
  return true;
}

u32 isSDHC(void) { return 1; } //driver takes sectors for all sizes of card
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
