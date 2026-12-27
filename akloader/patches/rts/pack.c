/*
    pack.c - compressed data of save states

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

// Pieces of 8K, all in halfwords: they can be written to video memory directly. A word with 16 bits comes first, then what
// they are for: 0 - a halfword, 1 - copy: upper 12 bits distance-1, lower 4 bits length-2, 15 - the next halfword is added
#define SIZE (PACK_SECTORS*256)
#define FAST __attribute__((target("arm"),optimize("O2"),noinline))

#ifdef CARD_PACK
// returns count of halfwords, 0 - not smaller than 'limit'
u32 FAST pack(u16* out,const u16* p,u32 limit)
{
  u16* const hash=PACK_HASH;
  for(u32 ii=0;ii<512;++ii) ((u32*)hash)[ii]=0;
  u32 o=0,control=0,bits=0,flags=0,pos=0;
  while(pos<SIZE)
  {
    if(!bits) {control=o++;flags=0;}
    u32 length=0,from=0;
    if(pos+1<SIZE)
    {
      u16* h=hash+(((p[pos]|((u32)p[pos+1]<<16))*2654435761u)>>22);
      from=*h; //position+1
      *h=pos+1;
      if(from--&&p[from]==p[pos]&&p[from+1]==p[pos+1])
      {
        const u16 *a=p+from+2,*b=p+pos+2,*const end=p+SIZE;
        while(b<end&&*a==*b) {++a;++b;}
        length=b-p-pos;
      }
    }
    if(length)
    {
      const u32 place=(pos-from-1)<<4;
      if(length<17) out[o++]=place|(length-2);
      else {out[o++]=place|15;out[o++]=length-17;}
      flags|=1<<bits;
      pos+=length;
    }
    else out[o++]=p[pos++];
    bits=(bits+1)&15;
    if(!bits||pos>=SIZE) out[control]=flags;
    if(o>=limit) return 0;
  }
  return o;
}
#endif

static u32 from,left;
static const u16* in;
static u32 next(void)
{
  if(!left) {readSector(from++,(u32*)PACK_IN);in=PACK_IN;left=256;}
  --left;
  return *in++;
}

// sector - of the state file
void FAST unpack(u16* out,u32 sector)
{
  u32 pos=0,flags=0,bits=0;
  from=sector;left=0;
  while(pos<SIZE)
  {
    if(!bits) {flags=next();bits=16;}
    const u32 v=next();
    if(flags&1)
    {
      u32 length=(v&15)+2;
      const u32 distance=(v>>4)+1;
      if(length==17) length+=next();
      if(distance>pos||length>SIZE-pos) return; //damaged
      for(const u16* a=out+pos-distance;length;--length) out[pos++]=*a++;
    }
    else out[pos++]=v;
    flags>>=1;--bits;
  }
}
