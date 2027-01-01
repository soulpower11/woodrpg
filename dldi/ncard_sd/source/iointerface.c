/*
    iointerface.c - N-Card, driver for homebrew. The code is in libioncard

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <nds/ndstypes.h>
bool startup(void);
bool readSectors(u32 sector,u32 numSecs,void* buffer);
bool writeSectors(u32 sector,u32 numSecs,void* buffer);

bool DLDI_Startup(void) { return startup(); }
bool DLDI_IsInserted(void) { return true; }
bool DLDI_ClearStatus(void) { return true; }
bool DLDI_Shutdown(void) { return true; }
bool DLDI_ReadSectors(u32 sector,u32 count,void* buffer) { return readSectors(sector,count,buffer); }
bool DLDI_WriteSectors(u32 sector,u32 count,const void* buffer) { return writeSectors(sector,count,(void*)buffer); }
