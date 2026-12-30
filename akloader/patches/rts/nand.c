/*
    nand.c - settings of the in-game menu in the flash memory of N-Card

    The menu of Wood has made a file with a whole block of the chip and gives its address (SRtsInfo). Nothing else is ever written, and only
    when a setting is changed. Pages get the number of the block in the file system, so the file system still knows it. If the power goes off
    here, Wood makes this block again. Commands are the same as in patches/ncard/bank.c.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

#define FAST __attribute__((target("arm"),optimize("O2"),noinline))
#define SMALL __attribute__((noinline))
enum {PAGE=2048};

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

static void row(u32 at,u32 count) {address(0x55,((at&~(PAGE-1))<<5)|(count<<11),at>>27,0xb7000001);}

static SMALL void wait(void) {while((word(0xc2000000,0,0xa7000000)&0x80808080)!=0x80808080) ;}

static SMALL bool good(void)
{
  wait();
  nand(0x70);
  return (word(0xd0000000,0,0xa7000000)&0xc1)==0xc0;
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

static SMALL bool program(u32 at,const u32* p,u32 number) //p: 0 - only the number of the block
{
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

static bool ours(u32 at,u32 number) //is it still this block of the file
{
  u32 spare[4];
  nand(0);
  row(at,1);
  nand(0x30);
  wait();
  for(u32 ii=0;ii<4;++ii) spare[ii]=word(0xd0000000,0,0xa7000000);
  return (spare[0]&0xffff)==0xaa55&&(spare[1]>>24==number||spare[2]>>24==number)&&spare[1]>>24==spare[3]>>24;
}

bool settingsWrite(void)
{
  const u32 at=info.settingsCard&~0xff,number=info.settingsCard&0xff,block=info.saves;
  if(at<0x600000||!block||(at&(block-1))||!ours(at,number)||!ours(at+block-PAGE,number)) return false;
  u32* page=WORK;
  for(u32 ii=0;ii<PAGE/4;++ii) page[ii]=ii<128?settingsSector.sector[ii]:0;
  nand(0x60);
  address(0x53,at>>11,0,0xb7000001);
  nand(0xd0);
  if(!good()) return false;
  // pages between can stay empty, as in the driver
  return program(at,page,number)&&program(at+block-PAGE,0,number)&&ours(at,number);
}
