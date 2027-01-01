/*
    iointerface.c - EZ-Flash Parallel, driver for homebrew. The commands are in libioezp/include/ezp.h

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <stdbool.h>
#include <stdint.h>
#include "ezp.h"

bool DLDI_Startup(void) { return true; }
bool DLDI_IsInserted(void) { return true; }
bool DLDI_ClearStatus(void) { return true; }
bool DLDI_Shutdown(void) { return true; }

bool DLDI_ReadSectors(uint32_t sector,uint32_t count,void* buffer)
{
  ezpReadAhead(sector,count,(ezp8*)buffer);
  return true;
}

bool DLDI_WriteSectors(uint32_t sector,uint32_t count,const void* buffer)
{
  return ezpWrite(sector,count,(const ezp8*)buffer);
}
