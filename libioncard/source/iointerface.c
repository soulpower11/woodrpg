/*
    iointerface.c - N-Card and clones (DSLinker, Ultra N-Card, DS Fire Link, K6, NeoFlash MK5), see README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "../nrio/ftl/state.h"
#include "../nrio/ftl/ftl.h"
#include "../nrio/ftl/geometry.h"

bool startup(void)
{
  return nrio_ftl_init(0);
}

bool isInserted(void) { return true; }
bool clearStatus(void) { return true; }
bool shutdown(void) { return true; } //every write is finished when writeSectors() is back

bool readSectors(u32 sector,u32 numSecs,void* buffer)
{
  u32 offset,bytes;
  if(!nrio_byte_range(sector,numSecs,nrio_sector_capacity,&offset,&bytes)) return false;
  if((u32)buffer&3)
  {
    u8* to=(u8*)buffer;
    for(;numSecs;--numSecs,offset+=512)
    {
      nrio_ftl_read(offset,(u32)nrio_scratch,512);
      if(!nrio_sector_capacity) return false;
      for(u32 ii=0;ii<512;++ii) *to++=((u8*)nrio_scratch)[ii];
    }
    return true;
  }
  nrio_ftl_read(offset,(u32)buffer,bytes);
  return nrio_sector_capacity!=0; //0 after an error, no read or write is done from then on
}

bool writeSectors(u32 sector,u32 numSecs,void* buffer)
{
#if defined(NCARD_READONLY) //for first tests on a card: nothing is ever written
  // Not an error: the file system would try it again before each read, and no file could be opened after it
  (void)sector;(void)numSecs;(void)buffer;
  return true;
#else
  u32 offset,bytes;
  return nrio_byte_range(sector,numSecs,nrio_sector_capacity,&offset,&bytes)&&nrio_ftl_write(offset,buffer,bytes);
#endif
}

u32 isSDHC(void) { return 1; } //sector addressing
u32 ioVersion(void) { return 0; }
u32 ioSize(void) { return 1; }
int ioSD(void) { return 0; }
