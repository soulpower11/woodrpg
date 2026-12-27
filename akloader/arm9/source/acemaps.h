/*
    acemaps.h
    File maps and kernel loading for Ace3DS+, recovered from the official Wood 1.62 kernel for Ace3DS+

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __ACEMAPS_H__
#define __ACEMAPS_H__

#include <nds.h>

// Ace3DS+ has no map of the file in hardware, code in the game has to know where the file is.
// Each pair in iMap is {number of cluster in the file, cluster on the card}, {-1, 0} is at the end.
class CAceMap
{
  public:
    enum
    {
      KPairs=6,      //space in dma4.s, sd_save.s and save_nand.s
      KPairsReset=4  //space in bootloader.s
    };
  public:
    enum TPieces
    {
      EStop,     //too many pieces: show error, for files to write
      EContinue, //too many pieces: use the first ones, menu has warned already
      EFail      //too many pieces: return false
    };
    bool Build(const char* aPath,u32 aPairs=KPairs,TPieces aPieces=EStop);
    bool BuildKernel(void); //false: no kernel, or too many pieces
    u32 Sector(u32 anOffset) const;
    void Apply(u32* aStart,u32* aEnd) const; //replaces markers in the code
    void Read(u32 anOffset,void* aBuffer) const; //512 bytes, decrypted by the card
  private:
    u16 iMask;
    u16 iShift;
    u32 iBase;
    u32 iMap[KPairs*2];
#if defined(_STORAGE_r4ds)
    u32 iEntry;
#endif
};

#if defined(_KERNEL_ttmenu) //original DSTT, otherwise the same as r4i-sdhc.com
#define KERNEL_FILE "fat0:/ttmenu.dat"
#elif defined(_KERNEL_scfw) //SuperCard DSONE SDHC and DSONEi, same hardware too
#define KERNEL_FILE "fat0:/scfw.sc"
#elif defined(_KERNEL_edgei) //hardware of Acekard 2
#define KERNEL_FILE "fat0:/dsedgei.dat"
#elif defined(_KERNEL_acekard2)
#define KERNEL_FILE "fat0:/akmenu4.nds"
#elif defined(_KERNEL_gateway) //Gateway Blue, hardware of Ace3DS+
#define KERNEL_FILE "fat0:/_dsmenu.dat"
#elif defined(_STORAGE_dstt)
#define KERNEL_FILE "fat0:/r4.dat"
#elif defined(_STORAGE_ezp)
#define KERNEL_FILE "fat0:/ezds.dat"
#elif defined(_STORAGE_ncard)
#define KERNEL_FILE "fat0:/xmenu.dat"
#elif defined(_STORAGE_edge)
#define KERNEL_FILE "fat0:/wood.nds"
#elif defined(_STORAGE_dspico)
#define KERNEL_FILE "fat0:/_picoboot.nds"
#else
#define KERNEL_FILE "fat0:/_ds_menu.dat"
#if !defined(_STORAGE_r4ds) && !defined(_STORAGE_ak2) && !defined(_KERNEL_ex4ds)
#define KERNEL_FILE_2 "fat0:/_dsmenu.dat" //R4iLS starts this one, the other can be missing there
#define _MENU_NAME_2 "/_dsmenu.dat"
#elif defined(_KERNEL_ak2clone)
#define KERNEL_FILE_2 "fat0:/akmenu4.nds" //clones of Acekard 2 start one or the other
#define _MENU_NAME_2 "/akmenu4.nds"
#endif
#endif

extern CAceMap gAceMap;
u32 ioAceCardInfo(void);

#endif
