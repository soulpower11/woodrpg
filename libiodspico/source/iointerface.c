/*
    iointerface.c - DSpico, memory card for the menu and the loader

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds.h>
#include <ior4.h>
#include "dspico.h"

bool startup(void) { dspStart(); return true; }
bool isInserted(void) { return true; }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; }

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  dspRead(sector,numSecs,(dsp8*)buffer);
  return true;
}

bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
  dspWrite(sector,numSecs,(const dsp8*)buffer);
  return true;
}

u32 isSDHC(void) { return 1; } //sector addressing
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
