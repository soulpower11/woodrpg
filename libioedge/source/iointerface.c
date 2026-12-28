/*
    iointerface.c - EDGE, memory card for the menu and the loader

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds.h>
#include <ior4.h>
#include "edge.h"

bool startup(void) { return edgStart()!=0; }
bool isInserted(void) { return true; }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; }

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  return edgRead(sector,numSecs,(edg8*)buffer)!=0;
}

bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
  return edgWrite(sector,numSecs,(const edg8*)buffer)!=0;
}

u32 isSDHC(void) { return !edgBytes; }
u32 edgeAddress(void) { return edgRca; } //upper half, for the code in games
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
