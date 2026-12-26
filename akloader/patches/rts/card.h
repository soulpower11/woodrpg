/*
    card.h - registers of the card, for save states. Each card has a file with the same functions:
    cardReadOpen, cardReadData, cardReadNext, cardReadStop, cardWriteOpen, cardWriteData, cardWriteStop.
    Sectors are of the card, "next" is the neighbour of the one before.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __CARD_H__
#define __CARD_H__
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;
#define R8(a) (*(volatile u8*)(a))
#define R16(a) (*(volatile u16*)(a))
#define R32(a) (*(volatile u32*)(a))
#define CARD_CR1H   R8(0x40001a1)
#define CARD_ROMCNT R32(0x40001a4)
#define CARD_CMD    R32(0x40001a8)
#define CARD_CMD2   R32(0x40001ac)
#define CARD_DATA   R32(0x4100010)

static inline u32 bswap(u32 v) {v=((v&0xff00ff)<<8)|((v>>8)&0xff00ff);return (v<<16)|(v>>16);}
#endif
