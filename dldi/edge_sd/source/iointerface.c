/*
    iointerface.c - EDGE, driver for homebrew. The commands are in libioedge/include/edge.h

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <stdbool.h>
#include <stdint.h>
#include "edge.h"

bool DLDI_Startup(void) { return edgStart()!=0; }
bool DLDI_IsInserted(void) { return true; }
bool DLDI_ClearStatus(void) { return true; }
bool DLDI_Shutdown(void) { return true; }

bool DLDI_ReadSectors(uint32_t sector,uint32_t count,void* buffer)
{
  return edgRead(sector,count,(edg8*)buffer)!=0;
}

bool DLDI_WriteSectors(uint32_t sector,uint32_t count,const void* buffer)
{
  return edgWrite(sector,count,(const edg8*)buffer)!=0;
}
