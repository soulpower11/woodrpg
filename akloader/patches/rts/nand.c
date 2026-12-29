/*
    nand.c - save states of N-Card in the flash memory

    The menu of Wood has made a file with whole blocks of the chip and gives their addresses (SRtsStates). Nothing else is ever written.
    Each page gets the number of its block in the file system, so for the file system the file is always complete. Blocks are written
    from start to end, one after another. Commands are the same as in patches/ncard/bank.c.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "nand.h"

#define FAST __attribute__((target("arm"),optimize("O2"),noinline))
#define BUFFER_PAGE ((u32*)(SPARE_D+0x1800)) // 2K, see imagesLoad()
#define SMALL __attribute__((noinline))

union UStates statesSector;
bool nandError;
u32 nandSum;
u8 nandOrder[RTS_STATES_BLOCKS];

static u32 opened,spare[16];  //page which is in the memory of the chip, 0 - other
static u32 putPlace,putAt,putBad;

void nandForget(void) {opened=0;}

static SMALL void start(u32 first,u32 second,u32 control) //8 bytes of a command, first one is the highest
{
  while(CARD_ROMCNT&0x80000000) ;
  CARD_CR1H=0x80;
  CARD_CMD=bswap(first);
  CARD_CMD2=bswap(second);
  CARD_ROMCNT=control;
}

static SMALL u32 word(u32 first,u32 second,u32 control)
{
  start(first,second,control);
  while(!(CARD_ROMCNT&0x800000)) ;
  return CARD_DATA;
}

static SMALL void nand(u32 command) {word(0xd1610000|(command<<8),0,0xa7000000);}

static SMALL void address(u32 type,u32 v,u32 high,u32 control) //lowest byte first
{
  word(0xd1000000|(type<<16)|((v&0xff)<<8)|((v>>8)&0xff),((v>>16)<<24)|((v>>24)<<16)|(high<<8),control);
}

static void row(u32 at,u32 count) {address(0x55,((at&~(NAND_PAGE-1))<<5)|(count<<11),at>>27,0xb7000001);}

static SMALL void wait(void) {while((word(0xc2000000,0,0xa7000000)&0x80808080)!=0x80808080) ;}

static SMALL bool good(void)
{
  wait();
  nand(0x70);
  return (word(0xd0000000,0,0xa7000000)&0xc1)==0xc0;
}

static void FAST receive(u32* p)
{
  start(0xd0000000,0,0xa1000000);
  for(u32 ii=128;ii;--ii)
  {
    while(!(CARD_ROMCNT&0x800000)) ;
    *p++=CARD_DATA;
  }
}

static void FAST send(const u32* p)
{
  u32 v=*p++;
  start(0xd3000000,v&0xff,0xe1000008);
  for(u32 ii=128;ii;--ii)
  {
    const u32 next=ii>1?*p++:0xff;
    while(!(CARD_ROMCNT&0x800000)) ;
    CARD_DATA=(v>>8)|(next<<24);
    v=next;
  }
}

u32 FAST sum(u32 v,const u32* p,u32 words) {while(words--) v=v*33+*p++;return v;}

static inline u32 parity(u32 v) {v^=v>>16;v^=v>>8;v^=v>>4;return (0x6996>>(v&15))&1;}

// The code of the file system for 512 bytes. For each bit of the place (0-8: byte, 9-11: bit in it) there are two bits: parity of all
// data where it is 1, and where it is 0
static u32 FAST ecc(const u32* p)
{
  u32 all=0,place=0,res=0;
  for(u32 ii=0;ii<512;ii+=4)
  {
    const u32 v=*p++;
    all^=v;
    if(parity(v)) place^=ii;
  }
  place|=parity(all&0xff00ff00)|(parity(all&0xffff0000)<<1);
  place|=(parity(all&0xaaaaaaaa)<<9)|(parity(all&0xcccccccc)<<10)|(parity(all&0xf0f0f0f0)<<11);
  const u32 odd=parity(all);
  for(u32 ii=12;ii--;)
  {
    const u32 bit=(place>>ii)&1;
    res=(res<<2)|(bit<<1)|(bit^odd);
  }
  return res^0xffffff;
}

static bool repair(u32* p,u32 diff) //one wrong bit. Exactly one bit of each pair is different then
{
  diff&=0xffffff;
  if(!(diff&(diff-1))) return true; //the same, or only the code itself is wrong
  if(((diff^(diff>>1))&0x555555)!=0x555555) return false;
  u32 place=0;
  for(u32 ii=0;ii<12;++ii) place|=((diff>>(ii*2+1))&1)<<ii;
  p[(place&0x1ff)>>2]^=1u<<((place>>9)+(place&3)*8);
  return true;
}

static void openPage(u32 at)
{
  nand(0);
  row(at,1);
  nand(0x30);
  wait();
  for(u32 ii=0;ii<16;++ii) spare[ii]=word(0xd0000000,0,0xa7000000);
  opened=at;
}

static SMALL void readPart(u32 at,u32* p) //a sector. An empty one gives ff and is an error
{
  const u32 page=at&~(NAND_PAGE-1),column=at&(NAND_PAGE-1);
  for(u32 pass=0;pass<5;++pass)
  {
    if(opened!=page) openPage(page);
    nand(5);
    address(0x52,column,0,0xb7000001);
    nand(0xe0);
    receive(p);
    if((spare[0]&0xffff)==0xaa55)
    {
      const u32* code=spare+(column>>7);
      if(repair(p,code[code[1]==code[3]?1:2]^ecc(p))) return; //three times the same
    }
    opened=0;
  }
  nandError=true;
}

static u32 blockAt(u32 place,u32 block) {return states.address[place][block]&~0xff;}

void nandRead(u32 sector,u32* p)
{
  const u32 place=(sector>>14)&1,at=(sector&0x3fff)<<9;
  u32 block=0,rest=at;
  while(rest>=states.block) {rest-=states.block;++block;}
  if(block>=states.count) {nandError=true;return;}
  readPart(blockAt(place,nandOrder[block])+rest,p);
}

static SMALL bool program(u32 at,const u32* p,u32 number) //p: 0 - only the number of the block
{
  opened=0;
  nand(0x80);
  row(at,p?0:1);
  for(u32 ii=0;p&&ii<4;++ii) send(p+ii*128);
  for(u32 ii=0;ii<4;++ii)
  {
    const u32 code=(p?ecc(p+ii*128):0xffffff)|((ii?0xff:number)<<24);
    address(0x44,ii?0xffffffff:0xaa55aa55,0,0xa7000000);
    for(u32 jj=0;jj<3;++jj) address(0x44,code,0,0xa7000000);
  }
  nand(0x10);
  return good();
}

bool nandErase(u32 place,u32 block)
{
  putBad=block;
  const u32 at=blockAt(place,block),number=states.address[place][block]&0xff;
  if(at<0x600000||(at&(states.block-1))) return false;
  // is it still this block of the file? An empty one was cut off in a write before
  openPage(at);
  if(spare[0]!=0xffffffff&&spare[1]>>24!=number&&spare[2]>>24!=number&&spare[3]>>24!=number) return false;
  opened=0;
  nand(0x60);
  address(0x53,at>>11,0,0xb7000001);
  nand(0xd0);
  return good();
}

bool nandClose(u32 place,u32 block) //pages between can stay empty, as in the driver
{
  const u32 at=blockAt(place,block),number=states.address[place][block]&0xff;
  return program(at,0,number)&&program(at+states.block-NAND_PAGE,0,number);
}

void nandStart(u32 place,u32 first) {putPlace=place;putAt=first<<9;}

static u32 putBlock(void)
{
  u32 block=0;
  for(u32 rest=putAt;rest>=states.block;rest-=states.block) ++block;
  return block;
}

u32 nandBad(void) {return putBad;}

bool nandPut(const u32* p)
{
  u32* to=BUFFER_PAGE+((putAt&(NAND_PAGE-1))>>2);
  for(u32 ii=0;ii<128;++ii) to[ii]=p?p[ii]:0;
  nandSum=sum(nandSum,to,128);
  if((putAt+512)&(NAND_PAGE-1)) {putAt+=512;return true;}
  const u32 block=putBlock(),page=putAt&~(NAND_PAGE-1)&(states.block-1);
  if(block>=states.count) return false;
  const u32 real=nandOrder[block];
  putBad=real;
  if(!page&&block&&!nandErase(putPlace,real)) return false; //the first one is erased before everything else
  if(!program(blockAt(putPlace,real)+page,BUFFER_PAGE,states.address[putPlace][real]&0xff)) return false;
  putAt+=512;
  return true;
}

static bool nandFill(void)
{
  while(putAt&(NAND_PAGE-1)) if(!nandPut(0)) return false;
  return true;
}

bool nandEnd(void)
{
  if(!nandFill()) return false;
  const u32 block=putBlock();
  if(!(putAt&(states.block-1))) return true;
  const u32 real=nandOrder[block];
  return program(blockAt(putPlace,real)+states.block-NAND_PAGE,0,states.address[putPlace][real]&0xff);
}

bool nandHeader(const u32* p)
{
  if(!nandFill()) return false;
  putAt=states.block-NAND_PAGE;
  return nandPut(p)&&nandFill();
}

//---- the save of the game: is it still the one from the time of the state

static SMALL void set(u32 v) //the same as in libioncard
{
  word(0xc1000000|v>>8,v<<24,0xaf000000);
  while(CARD_ROMCNT&0x80000000) ;
}

static void select(u32 chip) {set(chip==0?0x0b600000:chip==1?0x0b6b0000:0x0b740000);set(chip==0?0x0c000000:chip==1?0x0c200000:0x0c330000);}

static u32 FAST memorySum(void) //a byte is in 16 bits
{
  u32 res=1;
  for(u32 at=0x08000000;at<0x08080000;at+=512)
  {
    start(at>>8,at<<24,0xa9180000);
    for(u32 ii=128;ii;--ii)
    {
      while(!(CARD_ROMCNT&0x800000)) ;
      res=res*33+(CARD_DATA&0xff00ff);
    }
  }
  return res;
}

// 4 Mbit: one half is in the save memory, the other one in its place in the chip. See TState in ncard/bank.c: where the loader puts it
u32 saveMemorySum(const SConfig* c)
{
  if(!states.save) return 0;
  // it can be read only as a chip of 512 Kbit. Saves of 4 Mbit are always read in this way
  if(states.save>1) select(1);
  set(0x0d000000);
  const u32 half=memorySum();
  set(0x0d210000);
  if(states.save>1) select(states.save-2);
  if(!states.bank[0]) return half;
  const u32* s=(const u32*)0x23fc01c;
  if(s[0]!=states.bank[0]) s=(const u32*)((u32)c->changes+0x81c);
  if(s[0]!=states.bank[0]||s[1]!=states.bank[1]||s[3]>1) return 0;
  u32 other=1;
  const bool before=nandError;
  for(u32 at=0;at<0x40000;at+=512)
  {
    readPart(s[1-s[3]]+at,BUFFER_PAGE);
    for(u32 ii=0;ii<128;++ii)
    {
      const u32 v=BUFFER_PAGE[ii];
      other=other*33+((v&0xff)|((v&0xff00)<<8));
      other=other*33+(((v>>16)&0xff)|((v>>24)<<16));
    }
  }
  const bool bad=nandError;
  nandError=before;
  return bad?0:s[3]?other*33+half:half*33+other;
}
