/*
    bank.c - saves of 4 Mbit on N-Card, runs on arm7 inside of a game

    The memory for saves has 2 Mbit, half of such a save. The other half is in the flash memory, in one of two places which are only
    for this ("banks", XMenu has registered them). A half in the flash memory is read there. For the first write to it the halves change
    places, if the data is different. The bank of the half in the save memory is always erased, so the menu can see which one it is, also after a power cut:

      save memory -> its bank, check, other bank -> save memory, check, erase the other bank

    Until the bank is erased its data counts, and there is no moment without a complete copy of both halves.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "bank.h"
#include <stddef.h>

#if !defined(KHALF) //smaller for tests
#define KHALF 0x40000
#endif

enum
{
  KHalf=KHALF,
  KNone=2
};

typedef struct // filled by the loader, same order there. Must stay in memory when the game restarts itself
{
  u32 bank[2];
  u32 pages;  //of a block
  u32 live;   //half in the save memory, or KNone
  u8* buffer; //KPage bytes
  u32 used;   //bit for each bank: it is not empty, erase it before its half is changed or written
} TState;

typedef struct
{
  u32 result;
  u32 unused[2];
  u32 source;
  u32 target;
  u32 size;
} TInfo;

typedef enum {ERead,EWrite,EVerify} TType;

static NOINLINE u32 nand(u32 aCommand)
{
  return word(0xd1610000|(aCommand<<8),0,0xa7000000);
}

static NOINLINE void address(u32 aType,u32 aValue,u32 aHigh,u32 aControl) //lowest byte first
{
  word(0xd1000000|(aType<<16)|((aValue&0xff)<<8)|((aValue>>8)&0xff),((aValue>>16)<<24)|((aValue>>24)<<16)|(aHigh<<8),aControl);
}

static NOINLINE void row(u32 anAddress,u32 aCount)
{
  address(0x55,((anAddress&~(KPage-1))<<5)|(aCount<<11),anAddress>>27,KAddress);
}

static NOINLINE void wait(void)
{
  while((word(0xc2000000,0,0xa7000000)&0x80808080)!=0x80808080);
}

static NOINLINE u32 status(void)
{
  nand(0x70);
  return (word(0xd0000000,0,0xa7000000)&0xc1)^0xc0;
}

//---- flash memory

static NOINLINE u32 parity(u32 aValue)
{
  aValue^=aValue>>16;
  aValue^=aValue>>8;
  aValue^=aValue>>4;
  return (0x6996>>(aValue&15))&1;
}

// The same code as nand_ecc.h of the driver, but small. For each bit of the place (0-8: byte, 9-11: bit in it) there are two bits:
// parity of all data where it is 1, and where it is 0
static NOINLINE u32 ecc(const u32* aData)
{
  u32 all,res=0,place=eccPart(aData,&all);
  place|=parity(all&0xff00ff00)|(parity(all&0xffff0000)<<1); //no table, the code has to work at each address
  place|=(parity(all&0xaaaaaaaa)<<9)|(parity(all&0xcccccccc)<<10)|(parity(all&0xf0f0f0f0)<<11);
  const u32 odd=parity(all);
  for(u32 ii=12;ii--;)
  {
    const u32 bit=(place>>ii)&1;
    res=(res<<2)|(bit<<1)|(bit^odd);
  }
  return res^0xffffff;
}

static void openPage(u32 anAddress,u32* aSpare)
{
  nand(0);
  row(anAddress,1);
  nand(0x30);
  wait();
  for(u32 ii=0;ii<16;++ii) aSpare[ii]=word(0xd0000000,0,0xa7000000);
}

// One wrong bit is repaired. Exactly one bit of each pair is different then
static u32 repair(u8* aData,u32 aDiff)
{
  const u32 diff=aDiff&0xffffff;
  if(!(diff&(diff-1))) return 0; //the same, or only the code itself is wrong
  const u32 mask=0x555555;
  if(((diff^(diff>>1))&mask)==mask)
  {
    u32 place=0;
    for(u32 ii=0;ii<12;++ii) place|=((diff>>(ii*2+1))&1)<<ii;
    // 0-7: place in the 256 bytes, 8: upper 256 bytes, 9-11: bit
    aData[place&0x1ff]^=1<<(place>>9);
    return 0;
  }
  return 1;
}

static NOINLINE u32 load(u32 anAddress,u8* aData,u32 aSize) //sectors of one page
{
  u32 res=1;
  for(u32 pass=0;res&&pass<4;++pass)
  {
    u32 spare[16];
    openPage(anAddress,spare);
    nand(5);
    address(0x52,anAddress&(KPage-512),0,KAddress);
    nand(0xe0);
    res=(spare[0]&0xffff)!=0xaa55; //erased
    for(u32 pos=0;pos<aSize;pos+=512) //the next sector follows in the page
    {
      u32* data=(u32*)(aData+pos);
      readSector(data);
      if(!res) res=repair((u8*)data,spare[((anAddress+pos)>>9&3)*4+2]^ecc(data));
    }
  }
  return res;
}

static NOINLINE u32 programPage(u32 anAddress,const u8* aData)
{
  u32 spare[16];
  for(u32 ii=0;ii<16;ii+=4)
  {
    const u32 code=ecc((const u32*)(aData+ii*128));
    const u32 top=ii?0xff000000:0; //the number of the logical block, always 0 here
    spare[ii]=0xffffffff;
    spare[ii+1]=spare[ii+2]=spare[ii+3]=code|top;
  }
  spare[0]=0xaa55aa55;
  nand(0x80);
  row(anAddress,0);
  for(u32 pos=0;pos<KPage;pos+=512) sendSector((const u32*)(aData+pos));
  for(u32 ii=0;ii<16;++ii) address(0x44,spare[ii],0,0xa7000000);
  nand(0x10);
  wait();
  return status();
}

static NOINLINE u32 empty(TState* aState,u32 aHalf)
{
  if(!((aState->used>>aHalf)&1)) return 0;
  u32 res=0;
  for(u32 pos=0;pos<KHalf;pos+=aState->pages*KPage)
  {
    nand(0x60);
    address(0x53,(aState->bank[aHalf]+pos)>>11,0,KAddress);
    nand(0xd0);
    wait();
    res|=status();
  }
  if(!res) aState->used&=~(1<<aHalf);
  return res;
}

static u32 sramDiffers(u32 aPos,const u8* aData,u32 aSize,u8* aBuffer)
{
  if(!((aPos|aSize)&255)&&!((u32)aData&3)) return sramRead(aPos,(u32*)aData,aSize,true);
  for(u32 last=~0;aSize;++aPos,--aSize)
  {
    if(aPos>>8!=last)
    {
      last=aPos>>8;
      sramRead(last<<8,(u32*)aBuffer,256,false);
    }
    if(aBuffer[aPos&255]!=*aData++) return 1;
  }
  return 0;
}

static NOINLINE u32 sramStore(u32 aPos,const u8* aData,u32 aSize,u8* aBuffer) //writes can fail, so check them. aBuffer: only for parts
{
  for(u32 pass=0;pass<4;++pass)
  {
    sramWrite(aPos,aData,aSize);
    if(!sramDiffers(aPos,aData,aSize,aBuffer)) return 0;
  }
  return 1;
}

//----

static u32 change(TState* aState,u32 aHalf) //the caller has to empty the bank of this half after it
{
  const u32 old=aState->live;
  if(old!=KNone)
  {
    if(empty(aState,old)) return 1;
    aState->used|=1<<old;
    for(u32 pos=0;pos<KHalf;pos+=KPage)
    {
      sramRead(pos,(u32*)aState->buffer,KPage,false);
      if(programPage(aState->bank[old]+pos,aState->buffer)) return 1;
    }
    for(u32 pos=0;pos<KHalf;pos+=KPage) //the data of the game is still in the save memory if this fails
    {
      if(load(aState->bank[old]+pos,aState->buffer,KPage)||sramRead(pos,(u32*)aState->buffer,KPage,true)) return 1;
    }
    aState->live=KNone;
  }
  for(u32 pos=0;pos<KHalf;pos+=KPage)
  {
    if(load(aState->bank[aHalf]+pos,aState->buffer,KPage)||sramStore(pos,aState->buffer,KPage,NULL)) return 1;
  }
  aState->used|=1<<aHalf;
  aState->live=aHalf;
  return 0;
}

static NOINLINE u8* fetch(TState* aState,u32 aPos,u32 aSize) //in one sector. The data in the buffer, or NULL
{
  const u32 half=aPos/KHalf,pos=aPos&(KHalf-1);
  if(half==aState->live)
  {
    const u32 first=pos&~255;
    sramRead(first,(u32*)(aState->buffer+(first&511)),((pos+aSize+255)&~255)-first,false);
  }
  else if(load(aState->bank[half]+(pos&~511),aState->buffer,512)) return NULL;
  return aState->buffer+(pos&511);
}

static u32 transfer(TState* aState,bool aRead,u8* aData,u32 aPos,u32 aSize) //read or compare
{
  while(aSize)
  {
    u32 part=512-(aPos&511);
    if(part>aSize) part=aSize;
    const u8* from=fetch(aState,aPos,part);
    if(!from) return 1;
    aPos+=part;aSize-=part;
    for(;part;--part,++aData,++from)
    {
      if(aRead) *aData=*from;
      else if(*aData!=*from) return 1;
    }
  }
  return 0;
}

static u32 store(TState* aState,const u8* aData,u32 aPos,u32 aSize) //in one half
{
  const u32 half=aPos/KHalf;
  if(half!=aState->live)
  {
    // Games often write a complete save again. The halves only have to change places if something in it is new
    if(!transfer(aState,false,(u8*)aData,aPos,aSize)) return 0;
    if(change(aState,half)) return 1;
  }
  return empty(aState,half)||sramStore(aPos&(KHalf-1),aData,aSize,aState->buffer);
}

static u32 run(TState* aState,TType aType,u8* aData,u32 aPos,u32 aSize)
{
  while(aSize)
  {
    aPos&=KHalf*2-1;
    u32 part=KHalf-(aPos&(KHalf-1));
    if(part>aSize) part=aSize;
    if(EWrite==aType?store(aState,aData,aPos,part):transfer(aState,ERead==aType,aData,aPos,part)) return 1;
    aData+=part;aPos+=part;aSize-=part;
  }
  return 0;
}

void bankMain(TState* aState,TInfo* anInfo,TType aType)
{
  if(!(EXMEM&0x800)) return; //the card belongs to arm9
  SPICNT=0xc0;
  BUSY=1;
  const bool read=ERead==aType;
  if(run(aState,aType,(u8*)(read?anInfo->target:anInfo->source),read?anInfo->source:anInfo->target,anInfo->size)) anInfo->result=1;
  BUSY=0;
}
