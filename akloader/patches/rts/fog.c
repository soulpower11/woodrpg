/*
    fog.c - fog of 3d. Its registers can not be read, so polygons at many depths are drawn and captured.
    Black and white ones at the same depth show the density and the color.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

#define GX(a) R32(0x4000000+(a))
#define PIXEL(y,x) (((volatile u16*)0x6800000)[(y)*256+(x)])

static void load(const s32* diagonal)
{
  for(u32 ii=0;ii<4;++ii) for(u32 jj=0;jj<4;++jj) GX(0x458)=ii==jj?diagonal[ii]:0;
}

static void vertex(s32 x,s32 y,s32 z) {GX(0x48c)=(x&0xffff)|(y<<16);GX(0x48c)=z&0xffff;}

static void show(void)
{
  GX(0x540)=0;
  waitFrames(2);
  R32(0x4000064)=0x80000000|(3<<20)|(1<<24); //3d only
  for(u32 ii=0;ii<4&&(R32(0x4000064)&0x80000000);++ii) waitFrames(1);
}

// 128 columns of 2 pixels: white above, black below
static void draw(u32 first,u32 step)
{
  for(u32 half=0;half<2;++half)
  {
    GX(0x480)=half?0:0x7fff;
    GX(0x500)=1; //quads
    for(u32 ii=0;ii<128;++ii)
    {
      u32 depth=first+ii*step;
      if(depth>0x7fff) depth=0x7fff;
      const s32 z=depth-0x3fff,x=(ii*64)-4096,y=half?0:4096;
      vertex(x,y,z);vertex(x,y-4096,z);vertex(x+64,y-4096,z);vertex(x+64,y,z);
    }
    GX(0x504)=0;
  }
  show();
}

static u32 part(u32 color,u32 ii) {return (color>>(ii*5))&31;}

// 0-128
static u32 density(u32 column)
{
  const u32 white=PIXEL(48,column*2+1),black=PIXEL(144,column*2+1);
  u32 sum=0;
  for(u32 ii=0;ii<3;++ii) sum+=part(white,ii)-part(black,ii);
  if(sum>93) sum=93;
  return 128-((sum*0x2c0c+0x1000)>>13); //128/93
}

void fogMeasure(struct SFog* f)
{
  static const s32 projection[4]={0x4000,0x4000,0x1000,0x4000},one[4]={0x1000,0x1000,0x1000,0x1000};
  const u32 disp=R32(0x4000000),capture=R32(0x4000064);
  const u16 control=R16(0x4000060);
  const u32 step=0x400>>((control>>8)&15);
  R32(0x4000000)=(disp&0xf0000)|0x108;
  R16(0x4000060)=control&0xf00;
  GX(0x440)=0;load(projection);
  GX(0x440)=2;load(one);
  GX(0x580)=0xbfff0000;
  show(); //nothing: color of the background
  const u32 clear=PIXEL(96,128);
  R16(0x4000060)=(control&0xf00)|0x80;
  show();
  f->clear=(clear&0x7fff)|((clear&0x8000)?0x1f0000:0)|(PIXEL(96,128)!=clear?0x8000:0)|0x3f000000;
  GX(0x4a4)=0x1f80c0; //both sides, fog, not transparent
  GX(0x4a8)=0;
  // where the density starts to change
  u32 start=0;
  for(u32 unit=256;unit;unit=unit==256?2:0)
  {
    draw(start,unit);
    const u32 white=PIXEL(48,1),black=PIXEL(144,1);
    u32 ii=1;
    while(ii<128&&PIXEL(48,ii*2+1)==white&&PIXEL(144,ii*2+1)==black) ++ii;
    start+=(ii-1)*unit;
  }
  f->offset=start>step?start-step:0;
  // the table: density at 32 depths
  draw(f->offset+step,step);
  u32 best=0;
  for(u32 ii=0;ii<8;++ii) f->table[ii]=0;
  for(u32 ii=0;ii<32;++ii)
  {
    const u32 d=density(ii);
    f->table[ii>>2]|=(d>127?127:d)<<((ii&3)*8);
    if(d>density(best)) best=ii;
  }
  f->color=0x1f0000;
  const u32 most=density(best),black=PIXEL(144,best*2+1);
  for(u32 ii=0;ii<3;++ii)
  {
    u32 v=0;
    while(v<31&&((v*most+64)>>7)<part(black,ii)) ++v;
    f->color|=v<<(ii*5);
  }
  f->there=1;
  GX(0x540)=0;
  waitFrames(1);
  R16(0x4000060)=control;
  R32(0x4000000)=disp;
  R32(0x4000064)=capture&0x7fffffff;
}
