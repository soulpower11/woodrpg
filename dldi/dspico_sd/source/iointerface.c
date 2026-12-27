/*
    iointerface.c - DSpico, driver for homebrew. The commands are in libiodspico/include/dspico.h

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include <stdbool.h>
#include <stdint.h>
#include "dspico.h"

bool DLDI_Startup(void) { dspStart(); return true; }
bool DLDI_IsInserted(void) { return true; }
bool DLDI_ClearStatus(void) { return true; }
bool DLDI_Shutdown(void) { return true; }

bool DLDI_ReadSectors(uint32_t sector,uint32_t count,void* buffer)
{
  dspRead(sector,count,(dsp8*)buffer);
  return true;
}

bool DLDI_WriteSectors(uint32_t sector,uint32_t count,const void* buffer)
{
  dspWrite(sector,count,(const dsp8*)buffer);
  return true;
}
