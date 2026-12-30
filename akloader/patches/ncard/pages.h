/*
    pages.h - saves of 8 and 16 Mbit on N-Card: what is in the save memory, see pages.c

    Header of 512 bytes, then 4 bytes for each page of the save, then the pages themselves. The last 256 bytes stay free.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __PAGES_H__
#define __PAGES_H__

#define PAGES_MAGIC "WOOD N-CARD PAGE" // 16 bytes, then u16: count of pages in the save / 256, crc of the name. Then the name of the save file with a 0
#define PAGES_PAGE   256
#define PAGES_INDEX  512
#define PAGES_NAME   20
#define PAGES_END    (0x40000-256)
#define PAGES_DATA(count) (PAGES_INDEX+(count)*4)
#define PAGES_PLACES(count) ((PAGES_END-PAGES_DATA(count))/PAGES_PAGE)
#define PAGES_MAX    8192 // 16 Mbit

// Entry: number of the place in the lower half, the same number with all bits changed in the upper half. Everything else: this page did
// not change. A power cut while it is written can not give a wrong place
#define PAGES_ENTRY(place) ((place)|(~(place)<<16))
#define PAGES_VALID(entry,places) ((((entry)^((entry)>>16))&0xffff)==0xffff&&((entry)&0xffff)<(places))

#endif
