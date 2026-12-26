/*
    measure.c - registers of main engine that can not be read: scroll of the backgrounds, windows, fade.
    A pattern is drawn and captured, its picture shows the values. This is not possible for sub engine.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

#define VRAM_BG 0x6000000
#define TILE 256 //first tile after the map
#define MAP(y,x) R16(VRAM_BG+((((y)>>5)*2+((x)>>5))*1024+((y)&31)*32+((x)&31))*2)
#define PIXEL(y,x) (((volatile u16*)0x6800000)[(y)*256+(x)]&31)
#define BGCNT(ii) R16(0x4000008+(ii)*2)

static void capture(u32 disp)
{
  R32(0x4000000)=disp;
  waitFrames(1);
  R32(0x4000064)=0x80000000|(3<<20); //256x192 to bank A
  for(u32 ii=0;ii<4&&(R32(0x4000064)&0x80000000);++ii) waitFrames(1);
}

// first and end of the lit part, it can go over the border
static void edges(const u8* lit,u32 size,u32* first,u32* end)
{
  u32 ii=0;
  *first=*end=255; //nothing
  if(lit[0]&&lit[size-1])
  {
    while(ii<size&&lit[ii]) ++ii;
    if(ii==size) *first=0; else {for(*first=ii;!lit[*first];++*first) ;}
    *end=ii;
    return;
  }
  while(ii<size&&!lit[ii]) ++ii;
  if(ii==size) return;
  *first=ii;
  while(ii<size&&lit[ii]) ++ii;
  *end=ii;
}

void measure(struct SMeasure* m)
{
  u8 *const rows=(u8*)driver,*const columns=rows+192;
  u16 cnt[4];
  const u32 disp=R32(0x4000000),windows=R32(0x4000048),blend=R16(0x4000050),capt=R32(0x4000064),show=disp&0xf0000;
  m->alpha=R16(0x4000052);m->alphaSub=R16(0x4001052);
  // lines each 128 pixels in both directions, colors 1-4 and 5-8
  for(u32 ii=0;ii<0x4000;ii+=4) R32(VRAM_BG+ii)=0;
  for(u32 ii=1;ii<=4;++ii)
  {
    for(u32 yy=0;yy<8;++yy) R32(VRAM_BG+(TILE+ii)*32+yy*4)=ii;
    R32(VRAM_BG+(TILE+4+ii)*32)=(4+ii)*0x11111111;
  }
  for(u32 y=0;y<64;++y) for(u32 x=0;x<64;++x) MAP(y,x)=!(x&15)?TILE+1+(x>>4):!(y&15)?TILE+5+(y>>4):TILE;
  for(u32 ii=0;ii<9;++ii) R16(0x5000000+ii*2)=ii;
  R16(0x4000050)=0;
  for(u32 bg=0;bg<4;++bg)
  {
    cnt[bg]=BGCNT(bg);
    BGCNT(bg)=0xc000; //512x512
    capture(show|(0x100<<bg));
    u32 h=0,v=0;
    for(u32 ii=0;ii<128;++ii)
    {
      const u32 c=PIXEL(0,ii);
      if(c-1<4) h=((c-1)*128-ii)&511;
      u32 r=PIXEL(ii,0);
      if(r-5>=4) r=PIXEL(ii,64); //other line is there
      if(r-5<4) v=((r-5)*128-ii)&511;
    }
    m->scroll[bg]=h|(v<<16);
    if(bg) BGCNT(bg)=cnt[bg];
  }
  // everything in one color: only a window is visible
  for(u32 yy=0;yy<8;++yy) R32(VRAM_BG+TILE*32+yy*4)=0x99999999;
  for(u32 ii=0;ii<4096;++ii) R16(VRAM_BG+ii*2)=TILE;
  R16(0x5000012)=31;
  R32(0x4000048)=0x0101;
  for(u32 ii=0;ii<2;++ii)
  {
    capture(show|0x100|(0x2000<<ii));
    u32 a,b;
    for(u32 x=0;x<256;++x) columns[x]=0;
    for(u32 y=0;y<192;++y)
    {
      rows[y]=0;
      for(u32 x=0;x<256;++x) if(PIXEL(y,x)) rows[y]=columns[x]=1;
    }
    edges(columns,256,&a,&b);
    m->windows[ii]=(a<<8)|(b&255);
    edges(rows,192,&a,&b);
    m->windows[ii+2]=(a<<8)|b;
  }
  R16(0x4000050)=0xc1; //darker
  capture(show|0x100);
  m->fade=((31-PIXEL(0,0))*33+32)>>6;
  BGCNT(0)=cnt[0];
  R32(0x4000000)=disp;
  R32(0x4000048)=windows;
  R16(0x4000050)=blend;
  R32(0x4000064)=capt&0x7fffffff;
}
