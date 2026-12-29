/*
    engine9.c - save states, side of arm9

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"
#include "../../share/gxsync.h"
u32 getDtcm(void);
#ifdef CARD_READONLY
#include "nand.h"
#endif

SShare shareData __attribute__((aligned(32)));
UHeader headers[RTS_SLOTS],now;
u32 slots;
union UTheme themeSector;
union UInfo infoSector;
#ifndef CARD_READONLY
union USettings settingsSector;
#endif
#ifdef CARD_READONLY
static u32 firstSector;             //of the file, in the table of the game
#else
static union {SRtsFile file;u32 sector[128];} index9;
#define INDEX index9.file
static union {SRtsSaveMap map;u32 sector[128];} saveMap;
#endif
static u32 shift,left,next;         //transfer of several sectors: next one of the card, 1 read 2 write
static union {u32 bitmap[3*128];u16 piece[768];} table; //of the slot. piece: sector+1 of its data, 0 - empty
#define bitmap table.bitmap
static bool packed;                 //data of the slot is compressed, see pack.c
static u32 unpacked;                //the one which is in PACK_OUT
#ifdef CARD_READONLY
u32 slotSector;
bool saveHide;
static u32 statePlace;                     //which of the two places has the state in the slot
static bool stateThere[2],failed;   //failed: a write to the chip
static u32 progressFrom;
#else
static u32 slotSector;
#endif
static u32 palette[512],oam[512];   //of the game
static u32 saved;                   //banks of video memory which are in the file now
#define BUFFER WORK
#define BUFFER_SIZE (PACK_SECTORS*512) //pieces of compressed data fit into it exactly

#define STATE R32(0x27fff6c)

static u32 mapSector(const SRtsRun* run,u32 runs,u32 sector)
{
  while(--runs&&sector<run[runs].file) ;
  return run[runs].card+sector-run[runs].file;
}
#ifdef CARD_READONLY
static u32 cardSector(u32 sector) {return firstSector+sector;}
#else
static u32 cardSector(u32 sector) {return mapSector(INDEX.run,INDEX.runs,sector);}
#endif

void flush(void)
{
  if(left==1) cardReadStop();
  else if(left==2) cardWriteStop();
  left=0;
}

void readCard(u32 sector,u32* p)
{
  if(left==1&&next==sector) cardReadNext(sector<<shift);
  else {flush();cardReadOpen(sector<<shift);left=1;}
  cardReadData(p);
  next=sector+1;
}

void writeCard(u32 sector,const u32* p)
{
  if(left!=2||next!=sector) {flush();cardWriteOpen(sector<<shift);left=2;}
  cardWriteData(sector<<shift,p);
  next=sector+1;
}

#ifdef CARD_READONLY
void readSector(u32 sector,u32* p)
{
  if(sector>=NAND_STATE) {nandRead(sector,p);return;}
  nandForget();
  readCard(cardSector(sector),p);
}
#else
void readSector(u32 sector,u32* p) {readCard(cardSector(sector),p);}
#endif
#ifndef CARD_SLOW
#define CARD_SLOW true //for every memory card
#endif
#ifdef CARD_COMPARE
// A read before the write. After a sector which is different the next ones are most likely different too: they are not read
static u32 changed,compare[128];
void writeSector(u32 sector,const u32* p)
{
  sector=cardSector(sector);
  if(!CARD_SLOW) ;
  else if(changed) --changed;
  else
  {
    readCard(sector,compare);
    u32 ii=0;
    while(ii<128&&compare[ii]==p[ii]) ++ii;
    if(ii==128) return;
    changed=3;
  }
  writeCard(sector,p);
}
// Sectors that belong together, up to 16. R4 SDHC and N5 (addresses are sectors) write fast as long as nothing is read between: what is the
// same at the start is left out, the rest is written in one go. After a different piece the next ones are most likely different too
static u32 trust,trusted;
static void writeSectors(u32 sector,const u32* p,u32 count)
{
  u32 ii=0;
  if(shift||!CARD_SLOW) {for(;ii<count;++ii) writeSector(sector+ii,p+ii*128);return;}
  sector=cardSector(sector);
  if(trust) --trust;
  else
  {
    for(;ii<count;++ii)
    {
      readCard(sector+ii,compare);
      u32 jj=0;
      while(jj<128&&compare[jj]==p[ii*128+jj]) ++jj;
      if(jj<128) break;
    }
    trusted=ii?0:trusted?3:1;
    trust=trusted;
  }
  for(;ii<count;++ii) writeCard(sector+ii,p+ii*128);
}
#else
void writeSector(u32 sector,const u32* p) {writeCard(cardSector(sector),p);}
#endif

#ifndef CARD_READONLY
static void copySectors(u32 to,u32 from,u32 count)
{
  while(count)
  {
    u32 part=BUFFER_SIZE/512;
    if(part>count) part=count;
    for(u32 ii=0;ii<part;++ii) readSector(from+ii,BUFFER+ii*128);
#ifdef CARD_COMPARE
    writeSectors(to,BUFFER,part);
#else
    for(u32 ii=0;ii<part;++ii) writeSector(to+ii,BUFFER+ii*128);
#endif
    to+=part;from+=part;count-=part;
  }
}
#endif

static void clear(u32* p,u32 count) {while(count--) *p++=0;}
static void copy(u32* to,const u32* from,u32 count) {while(count--) *to++=*from++;}

#define SLOT(s) (slotSector+(s))
#ifdef CARD_READONLY
#define DATA(s) SLOT(s)
#else
#define DATA(s) (slotSector+RTS_S_DATA+(s))
#endif

// Pieces of 16 sectors. They start at 8, so that every kind of memory has its own
#define PIECE(data) (((data)+PACK_SECTORS/2)/PACK_SECTORS)
#define PIECE_RAW 0x8000

static bool empty(const u32* p,u32 words)
{
  while(words&&!*p) {++p;--words;}
  return !words;
}

#ifdef CARD_PACK
static u32 packEnd; //place of the next piece in the slot

// Four pieces follow each other, the next ones start at their own place again: a change does not move everything after it, and
// what is the same as last time is not written again. The place is at the start of a block of 4 sectors of the card
#ifdef CARD_READONLY
// They follow each other without space
static void savePiece(u32 ii,const u32* p)
{
  if(failed||empty(p,PACK_SECTORS*128)) return;
  u32 count=(pack(PACK_OUT,(const u16*)p,(PACK_SECTORS-1)*256)+255)>>8;
  table.piece[ii]=packEnd+1;
  if(count) p=(const u32*)PACK_OUT; else {count=PACK_SECTORS;table.piece[ii]|=PIECE_RAW;}
  for(packEnd+=count;count&&!failed;--count,p+=128) failed=!nandPut(p);
}
#else
static void savePiece(u32 ii,const u32* p)
{
  if(!(ii&3)) packEnd=ii/4<RTS_D_COUNT/64?ii*PACK_SECTORS+8-RTS_S_DATA:RTS_S_LAST-RTS_S_DATA;
  if(empty(p,PACK_SECTORS*128)) return;
  u32 count=(pack(PACK_OUT,(const u16*)p,(PACK_SECTORS-1)*256)+255)>>8;
  table.piece[ii]=packEnd+1;
  if(count) p=(const u32*)PACK_OUT; else {count=PACK_SECTORS;table.piece[ii]|=PIECE_RAW;}
#ifdef CARD_COMPARE
  writeSectors(DATA(packEnd),p,count);
  packEnd+=count;
#else
  for(;count;--count,p+=128) writeSector(DATA(packEnd++),p);
#endif
}
#endif

static void save(u32 data,const u32* p,u32 sectors)
{
  if(CARD_SLOW) while(sectors)
  {
    const u32 ii=PIECE(data),at=(data+PACK_SECTORS/2)%PACK_SECTORS;
    if(!at&&sectors>=PACK_SECTORS) {savePiece(ii,p);data+=PACK_SECTORS;p+=PACK_SECTORS*128;sectors-=PACK_SECTORS;continue;}
    // only palette and sprites, they are the second half of the first one
    if(at==PACK_SECTORS/2) clear((u32*)PACK_IN,PACK_SECTORS/2*128);
    copy((u32*)PACK_IN+at*128,p,128);
    if(at==PACK_SECTORS-1) savePiece(ii,(const u32*)PACK_IN);
    ++data;p+=128;--sectors;
  }
  if(CARD_SLOW) return;
#else
static void save(u32 data,const u32* p,u32 sectors)
{
#endif
  for(;sectors;--sectors,++data,p+=128)
  {
    if(empty(p,128)) continue;
    bitmap[data>>5]|=1u<<(data&31);
    writeSector(DATA(data),p);
  }
}

static void load(u32 data,u32* p,u32 sectors)
{
  while(sectors)
  {
    u32 count=1;
    if(packed)
    {
      const u32 v=table.piece[PIECE(data)],at=(data+PACK_SECTORS/2)%PACK_SECTORS;
      count=PACK_SECTORS-at;
      if(count>sectors) count=sectors;
      const u32 first=DATA((v&~PIECE_RAW)-1);
      if(!v) clear(p,count*128);
      else if(v&PIECE_RAW) for(u32 ii=0;ii<count;++ii) readSector(first+at+ii,p+ii*128);
      else if(count==PACK_SECTORS) unpack((u16*)p,first);
      else
      {
        if(unpacked!=v) unpack(PACK_OUT,first);
        unpacked=v;
        copy(p,(const u32*)PACK_OUT+at*128,count*128);
      }
    }
    else if(bitmap[data>>5]&(1u<<(data&31))) readSector(DATA(data),p);
    else clear(p,128);
    data+=count;p+=count*128;sectors-=count;
  }
}

void __attribute__((target("arm"),noinline)) arm7(u32 cmd,u32 from,u32 to,u32 size)
{
  share.from=from;share.to=to;share.size=size;
  asm volatile("mcr p15,0,%0,c7,c10,4"::"r"(0)); //all writes are done
  share.cmd=cmd;
  // arm7 has to wait while arm9 reads main memory, and it is needed there for the sound
  while(share.cmd) if(cmd==CMD_SOUND_MEASURE) for(u32 ii=0;ii<500;++ii) asm volatile("");
  asm volatile("mcr p15,0,%0,c7,c6,0"::"r"(0)); //forget old data
}

enum {IO_PLAIN,IO_TIMER,IO_DMA,IO_SYNC,IO_FIFO,IO_CAPTURE,IO_LAST,IO_3D,IO_GX};
static const u16 ioRegs[]= //offset|size of 4 bytes, how to load
{
  0x0000|1,IO_LAST, 0x0004,IO_PLAIN, 0x0008,0, 0x000a,0, 0x000c,0, 0x000e,0, 0x0048,0, 0x004a,0, 0x0050,0, 0x0060,IO_3D,
  0x0064|1,IO_CAPTURE, 0x006c,IO_LAST,
  0x00b0|1,0, 0x00b4|1,0, 0x00b8|1,IO_DMA, 0x00bc|1,0, 0x00c0|1,0, 0x00c4|1,IO_DMA,
  0x00c8|1,0, 0x00cc|1,0, 0x00d0|1,IO_DMA, 0x00d4|1,0, 0x00d8|1,0, 0x00dc|1,IO_DMA,
  0x00e0|1,0, 0x00e4|1,0, 0x00e8|1,0, 0x00ec|1,0,
  0x0100,IO_TIMER, 0x0102,IO_TIMER, 0x0104,IO_TIMER, 0x0106,IO_TIMER, 0x0108,IO_TIMER, 0x010a,IO_TIMER, 0x010c,IO_TIMER, 0x010e,IO_TIMER,
  0x0132,0, 0x0180,IO_SYNC, 0x0184,IO_FIFO, 0x0210|1,0,
  0x0280,0, 0x0290|1,0, 0x0294|1,0, 0x0298|1,0, 0x029c|1,0, 0x02b0,0, 0x02b8|1,0, 0x02bc|1,0,
  0x0304,IO_LAST, 0x0600|1,IO_GX,
  0x1000|1,IO_LAST, 0x1008,0, 0x100a,0, 0x100c,0, 0x100e,0, 0x1048,0, 0x104a,0, 0x1050,0, 0x106c,IO_LAST
};
#define IO_COUNT (sizeof(ioRegs)/4)
#define IO_COUNT_CAPTURE 10 //place of 0x4000064

static u32 ioRead(u32 ii) {const u32 a=0x4000000|(ioRegs[ii*2]&~1);return (ioRegs[ii*2]&1)?R32(a):R16(a);}
static void ioWrite(u32 ii,u32 v)
{
  const u32 a=0x4000000|(ioRegs[ii*2]&~1);
  if(ioRegs[ii*2]&1) R32(a)=v; else R16(a)=v;
}

static void ioLoad(const u32* io,bool last)
{
  for(u32 ii=0;ii<IO_COUNT;++ii)
  {
    const u32 type=ioRegs[ii*2+1];
    u32 v=io[ii];
    if((type==IO_LAST)!=last||type==IO_TIMER) continue;
    if(type==IO_DMA||type==IO_CAPTURE) v&=0x7fffffff;
    else if(type==IO_SYNC) v&=0x4f00;
    else if(type==IO_FIFO) v=(v&0x8404)|8;
    else if(type==IO_3D) v&=~0x3000;
    else if(type==IO_GX) v&=0xc0000000;
    ioWrite(ii,v);
  }
}

static void timersLoad(const u32* io)
{
  R32(0x4000214)=0x78;
  for(u32 ii=0;ii<IO_COUNT;++ii)
  {
    if(ioRegs[ii*2+1]!=IO_TIMER) continue;
    const u32 a=0x4000000|ioRegs[ii*2];
    R16(a+2)=0;
    R16(a)=io[ii];
    R16(a+2)=io[ii+1];
    R16(a)=0; //value of the sdk, it can not be read
    ++ii;
  }
}

// VRAM banks, control registers and place when used by cpu
static const u8 vramReg[9]={0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x48,0x49};
static const u8 vramSectors[9]={0,0,0,0,128,32,32,64,32}; //0 - 256
#define VRAM(ii) R8(0x4000200+vramReg[ii])

static bool vramOfArm7(u32 ii,u32 cnt) {return (ii==2||ii==3)&&(cnt&0x87)==0x82;}

#ifdef CARD_READONLY
// The game has code there, the stub brings it back. Two banks at the same time
static u32* bankStore(u32 bank) {return (u32*)(RTS_X+RTS_X_SIZE+(bank&1)*0x20000);}
#endif

static void vramAll(bool isSave,u32 banks)
{
  u32 data=RTS_D_VRAM,address=0x6800000;
  for(u32 ii=0;ii<9;++ii)
  {
    const u32 sectors=vramSectors[ii]?vramSectors[ii]:256;
#ifdef CARD_READONLY
    if(saved&(1<<ii)) {if(isSave) save(data,bankStore(ii),sectors); else load(data,bankStore(ii),sectors);}
#else
    if(saved&(1<<ii)) //the menu uses it, content of the game is in the file
    {
      for(u32 part=0;part<sectors;part+=BUFFER_SIZE/512)
      {
        const u32 file=RTS_VRAM_SECTOR+ii*256+part;
        u32 count=sectors-part;
        if(count>BUFFER_SIZE/512) count=BUFFER_SIZE/512;
        if(isSave)
        {
          for(u32 jj=0;jj<count;++jj) readSector(file+jj,BUFFER+jj*128);
          save(data+part,BUFFER,count);
        }
        else
        {
          load(data+part,BUFFER,count);
          for(u32 jj=0;jj<count;++jj) writeSector(file+jj,BUFFER+jj*128);
        }
      }
    }
#endif
    else if(banks&(1<<ii))
    {
      const u8 cnt=VRAM(ii);
      VRAM(ii)=0x80;
      if(isSave) save(data,(const u32*)address,sectors); else load(data,(u32*)address,sectors);
      VRAM(ii)=cnt;
    }
    data+=sectors;address+=sectors*512;
  }
}

#ifdef CARD_READONLY
static void vramToFile(u32 bank)
{
  VRAM(bank)=0x80;
  if(saved&(1<<bank)) return;
  copy(bankStore(bank),(const u32*)(0x6800000+bank*0x20000),0x8000);
  saved|=1<<bank;
}

static void vramFromFile(u32 bank)
{
  VRAM(bank)=0x80;
  copy((u32*)(0x6800000+bank*0x20000),bankStore(bank),0x8000);
  VRAM(bank)=share.regs9.vram[bank];
  saved&=~(1<<bank);
}
#else
static void vramToFile(u32 bank)
{
  if(saved&(1<<bank)) return;
  VRAM(bank)=0x80;
  for(u32 ii=0;ii<256;++ii) writeSector(RTS_VRAM_SECTOR+bank*256+ii,(const u32*)(0x6800000+bank*0x20000+ii*512));
  saved|=1<<bank;
}

static void vramFromFile(u32 bank)
{
  VRAM(bank)=0x80;
  for(u32 ii=0;ii<256;++ii) readSector(RTS_VRAM_SECTOR+bank*256+ii,(u32*)(0x6800000+bank*0x20000+ii*512));
  VRAM(bank)=share.regs9.vram[bank];
  saved&=~(1<<bank);
}
#endif

// Bank for a picture of the main screen, which does not change this picture. Something is missing in it when the
// main screen needs all four: sprites if possible.
static u32 pictureBank(void)
{
  const SRegs9* r=&share.regs9;
  const u32 disp=R32(0x4000000);
  u32 other=3;
  for(s32 ii=3;ii>=0;--ii)
  {
    const u32 cnt=r->vram[ii],mst=cnt&7;
    if(!(cnt&0x80)||(ii>=2&&(mst==4||mst==2))) return ii; //not used, sub engine, arm7
    if(mst==2) other=ii;
    if(mst==0&&(((disp>>16)&3)!=2||((disp>>18)&3)!=(u32)ii)) return ii;
  }
  return other;
}

static void thumb(const u16* p,u16* t)
{
#ifdef CARD_READONLY
  enum {STEP=0x649}; //176/28 in 8.8
#else
  enum {STEP=0x6db}; //192/28
#endif
  u32 yy=0;
  for(u32 y=0;y<RTS_THUMB_H;++y,yy+=STEP)
  {
    u32 xx=0;
    for(u32 x=0;x<RTS_THUMB_W;++x,xx+=0x6bc) //256/38
    {
      u32 r=0,g=0,b=0;
      for(u32 dy=0;dy<4;++dy) for(u32 dx=0;dx<4;++dx)
      {
        const u32 c=p[((yy>>8)+dy)*256+(xx>>8)+dx];
        r+=c&31;g+=(c>>5)&31;b+=(c>>10)&31;
      }
      *t++=0x8000|(r>>4)|((g>>4)<<5)|((b>>4)<<10);
    }
  }
}

// Picture of the game for the slot, the game still has its registers and video memory
static void takePicture(void)
{
  const u32 bank=pictureBank();
  now.h.picture=0;
  vramToFile(bank);
  waitFrames(1);
  R32(0x4000064)=0x80300000|(bank<<16);
  u32 frames=0;
  while((R32(0x4000064)&0x80000000)&&frames<4) {waitFrames(1);++frames;}
  const bool ok=!(R32(0x4000064)&0x80000000);
  R32(0x4000064)=0;
#ifdef CARD_READONLY
  // It goes to bank D and stays there for the upper screen, nothing is written
  R32(0x4000000)=0;R32(0x4001000)=0;
  if(bank<3)
  {
    const u32* p=(const u32*)(0x6800000+bank*0x20000);
    u32* const d=(u32*)0x6860000;
    VRAM(3)=0x80;
    if(bank==1) copy(bankStore(0),d,0x8000); //the other one is in use
    else vramToFile(3);
    copy(d,p,0x6000);
    if(bank<2) vramFromFile(bank);
    if(bank==1) {copy(bankStore(1),bankStore(0),0x8000);saved|=8;}
  }
  now.h.picture=ok;
#else
  if(ok)
  {
    const u16* p=(const u16*)(0x6800000+bank*0x20000);
    for(u32 ii=0;ii<RTS_PICTURE_SECTORS;++ii) writeSector(RTS_NOW_SECTOR+ii,(const u32*)p+ii*128);
    thumb(p,(u16*)BUFFER);
    for(u32 ii=0;ii<RTS_THUMB_SECTORS;++ii) writeSector(RTS_NOW_SECTOR+RTS_PICTURE_SECTORS+ii,BUFFER+ii*128);
    now.h.picture=1;
  }
  flush();
  if(bank<2) vramFromFile(bank); //C and D are for the menu now
#endif
}

void waitFrames(u32 count)
{
  while(count--)
  {
    while(R16(0x4000006)==192) ;
    while(R16(0x4000006)!=192) ;
  }
}

void waitKeys(void)
{
  u32 count=0;
  while(count<3) {waitFrames(1);if((R16(0x4000130)&0x3ff)==0x3ff) ++count; else count=0;}
}

#define RAM 0x2000000
#define HANDLER    0x23fff60 // state of the handler of arm7, 0x27fff60

static u32 keepStart,keepSize; // code of the loader and cheats stay as they are
static bool keepReset;         // code of reset is at 0x2000000, but nothing else of the loader

#define PROGRESS_ALL 104 // CARD_READONLY: 32 of it are to check a state
static void ram(bool isSave)
{
  // the engine is in the memory of the game, its content is in the file already
  for(u32 a=RAM;a<RAM+0x400000;a+=512)
  {
#ifdef CARD_READONLY
    if(!(a&0xffff)) progress(progressFrom+((a-RAM)>>16)+8,PROGRESS_ALL);
    const u32 data=RTS_D_RAM+((a-RAM)>>9);
    if(isSave&&failed) return;
    // code of the game, it never changes. The stub brings it back in the end
    if(a==RTS_X) {a+=RTS_X_ALL-512;continue;}
#else
    if(!(a&0xffff)) progress(((a-RAM)>>16)+8,72);
    const u32 data=RTS_D_RAM+((a-RAM)>>9);
    if(a>=RTS_X&&a<RTS_X+RTS_X_SIZE)
    {
      flush();
      const u32 count=BUFFER_SIZE>>9;
      u32 sectors=(RTS_X+RTS_X_SIZE-a)>>9;
      if(sectors>count) sectors=count;
      // while loading the stub takes it from the same place, so the new content goes there
      const u32 swap=RTS_SWAP_SECTOR+((a-RTS_X)>>9);
      if(isSave)
      {
        for(u32 ii=0;ii<sectors;++ii) readSector(swap+ii,BUFFER+ii*128);
        save(data,BUFFER,sectors);
      }
      else
      {
        load(data,BUFFER,sectors);
        for(u32 ii=0;ii<sectors;++ii) writeSector(swap+ii,BUFFER+ii*128);
      }
      a+=(sectors-1)*512;
    }
    else
#endif
    if(!(a&(PACK_SECTORS*512-1))&&(isSave||((a+PACK_SECTORS*512<=keepStart||a>=keepStart+keepSize)&&a!=RAM&&a+PACK_SECTORS*512<=HANDLER)))
    {
      if(isSave) save(data,(const u32*)a,PACK_SECTORS); else load(data,(u32*)a,PACK_SECTORS);
      a+=(PACK_SECTORS-1)*512;
    }
    else if((a-keepStart<keepSize&&a+511-keepStart<keepSize)||(keepReset&&a<RAM+0x400)) continue;
    else if(a+511-keepStart<keepSize||a-keepStart<keepSize)
    {
      load(data,BUFFER,1);
      for(u32 ii=0;ii<128;++ii) if(a+ii*4-keepStart>=keepSize) R32(a+ii*4)=BUFFER[ii];
    }
    else if(a==(HANDLER&~511))
    {
      load(data,BUFFER,1);
      const u32 before=(HANDLER&511)/4;
      copy((u32*)a,BUFFER,before);
      copy((u32*)a+before+8,BUFFER+before+8,120-before);
    }
    else load(data,(u32*)a,1);
  }
}

static void wram7(bool isSave)
{
  for(u32 pos=0;pos<0x18000;pos+=BUFFER_SIZE)
  {
    const u32 size=0x18000-pos<BUFFER_SIZE?0x18000-pos:BUFFER_SIZE;
    if(isSave)
    {
      arm7(CMD_COPY,0x37f8000+pos,(u32)BUFFER,size);
      save(RTS_D_WRAM7+(pos>>9),BUFFER,size>>9);
    }
    else
    {
      load(RTS_D_WRAM7+(pos>>9),BUFFER,size>>9);
      arm7(CMD_COPY,(u32)BUFFER,0x37f8000+pos,size);
    }
  }
}

// Memory of arm7 has addresses of the loader (cheats use its interrupts). They depend on settings and card, so the ones
// of this start stay: every place where now or in the state is such an address
static struct {u32 address,value;} hooks[16];
static u32 hookCount;

static void hooksKeep(void)
{
  hookCount=0;
  const u32 part=PACK_SECTORS/2*512;
  u32* state=WORK+part/4;
  for(u32 pos=0;pos<0x17000;pos+=part) //stacks are after it
  {
    arm7(CMD_COPY,0x37f8000+pos,(u32)WORK,part);
    load(RTS_D_WRAM7+(pos>>9),state,part>>9);
    for(u32 ii=0;ii<part/4&&pos+ii*4<0x17000;++ii)
    {
      if(WORK[ii]==state[ii]||(WORK[ii]-keepStart>=keepSize&&state[ii]-keepStart>=keepSize)||hookCount==16) continue;
      hooks[hookCount].address=0x37f8000+pos+ii*4;
      hooks[hookCount++].value=WORK[ii];
    }
  }
  flush();
}

static void hooksApply(void)
{
  for(u32 ii=0;ii<hookCount;++ii)
  {
    WORK[0]=hooks[ii].value;
    arm7(CMD_COPY,(u32)WORK,hooks[ii].address,4);
  }
}

#ifdef CARD_READONLY
enum {STATE_VERSION=1000}; //data is always compressed
static u32 headerSum(UHeader* h)
{
  const u32 v=h->h.headerSum;
  h->h.headerSum=0;
  const u32 res=sum(1,h->sector,128);
  h->h.headerSum=v;
  return res;
}

bool headerValid(const UHeader* h,const SConfig* c)
{
  return h->h.magic==RTS_MAGIC&&h->h.version==STATE_VERSION&&h->h.id==states.id&&h->h.game==now.h.game&&h->h.crc==now.h.crc&&h->h.dtcm==now.h.dtcm&&h->h.stub==(u32)c&&
    h->h.end<=states.count*(states.block>>9)&&h->h.headerSum==headerSum((UHeader*)h);
}

// The newest one of both places is in the slot. Its picture and data are read with its order of blocks
static u32 stateSerial;
static void stateFind(const SConfig* c)
{
  u32 best=0;
  stateSerial=0;
  statePlace=1;
  clear(headers[0].sector,128);
  if(states.magic!=RTS_MAGIC) return;
  for(u32 place=0;place<2;++place)
  {
    UHeader* h=(UHeader*)driver;
    if(!stateThere[place]) continue;
    nandOrder[0]=0;
    nandRead(NAND_AT(place,(states.block-NAND_PAGE)>>9),h->sector);
    nandError=false;
    if(!headerValid(h,c)) {stateThere[place]=false;continue;}
    if(h->h.serial>best) {best=h->h.serial;statePlace=place;copy(headers[0].sector,h->sector,128);}
  }
  stateSerial=best;
  slotSector=NAND_AT(statePlace,0);
  for(u32 ii=0;ii<RTS_STATES_BLOCKS;++ii) nandOrder[ii]=headers[0].h.order[ii];
}

// Reads the data again, and the first block up to 'last'
static bool dataCheck(u32 end,u32 last,u32 want,u32 from)
{
  const u32 first=states.block>>9,step=(end-first)>>5;
  u32 v=1,left=step;
  nandError=false;
  for(u32 ii=first;ii<end+last&&!nandError;++ii)
  {
    readSector(SLOT(ii<end?ii:ii-end),WORK);
    v=sum(v,WORK,128);
    if(!--left) {left=step;progress(++from,PROGRESS_ALL);}
  }
  return !nandError&&v==want;
}
#else
bool headerValid(const UHeader* h,const SConfig* c)
{
  return h->h.magic==RTS_MAGIC&&(h->h.version==RTS_VERSION||h->h.version==RTS_VERSION_PACKED)&&h->h.game==now.h.game&&h->h.crc==now.h.crc&&
    h->h.dtcm==now.h.dtcm&&h->h.sectors==now.h.sectors&&h->h.stub==(u32)c&&
    (h->h.card==CARD_ID||(c->patches&&h->h.patches));
}
#endif

// The game stops being visible: menu on the lower screen, picture on the upper one
static void screensStart(void)
{
  R32(0x4000000)=0;R32(0x4001000)=0;
  vramToFile(2);vramToFile(3);
  flush();
#ifdef CARD_READONLY
  for(u32 ii=0;ii<0x20000/4;++ii) {((u32*)0x6840000)[ii]=0;if(ii>=0x6000||!now.h.picture) ((u32*)0x6860000)[ii]=0;} //the picture stays
#else
  for(u32 ii=0;ii<0x20000/4;++ii) {((u32*)0x6840000)[ii]=0;((u32*)0x6860000)[ii]=0;}
#endif
  VRAM(2)=0x80;
  VRAM(8)=0x80; //can be at the same place as D, both would be changed
  VRAM(3)=0x84; //sprites of sub engine
  R16(0x4000304)=0x203|(R16(0x4000304)&0x0c); //main engine on the lower screen
  R16(0x400006c)=0;R16(0x400106c)=0;
  R16(0x4001050)=0;
  u16* o=(u16*)0x7000400;
  for(u32 ii=0;ii<128;++ii)
  {
    const u32 x=(ii&3)*64,y=(ii>>2)*64;
    o[ii*4]=ii<12?(0x0c00|y):0x200;
    o[ii*4+1]=ii<12?(0xc000|x):0;
    o[ii*4+2]=ii<12?(0xf000|(y/8*32+x/8)):0;
  }
  R16(0x5000400)=0;
  uiStart();
  waitFrames(1);
  R32(0x4000000)=0x20000|(2<<18);
  R32(0x4001000)=0x11020;
}

// Back to the picture of the game (or of the loaded state). all - registers too
static void screensEnd(bool all)
{
  const SRegs9* r=&share.regs9;
  R32(0x4000000)=0;R32(0x4001000)=0;
  vramFromFile(2);vramFromFile(3);
  VRAM(8)=r->vram[8];
  flush();
  copy((u32*)0x5000000,palette,512);
  copy((u32*)0x7000000,oam,512);
  if(all)
  {
    for(u32 ii=0;ii<9;++ii) if(r->banks&(1<<ii)) VRAM(ii)=r->vram[ii];
    ioLoad(r->io,false);
    waitFrames(1);
    ioLoad(r->io,true);
  }
  else
  {
    waitFrames(1);
    for(u32 ii=0;ii<IO_COUNT;++ii) if(ioRegs[ii*2+1]==IO_LAST||(ioRegs[ii*2]&~1)==0x1050) ioWrite(ii,r->io[ii]);
    ioWrite(IO_COUNT_CAPTURE,r->io[IO_COUNT_CAPTURE]&0x7fffffff);
  }
}

// ---- matrices of 3d. Games set the camera once, so it has to be right after a load. It is read with a trick:
// the result of both matrices can be read, one of them is 1 at that time.

typedef struct {u32 position[16],vector[9];} SMatrix;
typedef struct {u32 status,projection[16];SMatrix now,stack[31];} SMatrices;
#define MATRICES ((SMatrices*)WORK)
#define MATRICES_SECTORS 7
#define GX(a) R32(0x4000000+(a))
enum {GX_MODE=0x440,GX_PUSH=0x444,GX_POP=0x448,GX_STORE=0x44c,GX_RESTORE=0x450,GX_IDENTITY=0x454,GX_LOAD44=0x458,GX_LOAD43=0x45c,GX_VIEWPORT=0x580,GX_STATUS=0x600};

static void gxWait(void) {for(u32 ii=0;ii<0x100000&&(GX(GX_STATUS)&0x8000000);++ii) ;}

static void matrixRead(SMatrix* m)
{
  gxWait();
  copy(m->position,(const u32*)0x4000640,16);
  copy(m->vector,(const u32*)0x4000680,9);
}

static void matrixWrite(const SMatrix* m) //both matrices are changed in mode 2, one in mode 1
{
  GX(GX_MODE)=2;
  for(u32 ii=0;ii<9;++ii) GX(GX_LOAD43)=m->vector[ii];
  for(u32 ii=0;ii<3;++ii) GX(GX_LOAD43)=0;
  GX(GX_MODE)=1;
  for(u32 ii=0;ii<16;++ii) GX(GX_LOAD44)=m->position[ii];
  GX(GX_MODE)=2;
}

// 3d of the game that is there now ends
static u32 __attribute__((noinline)) gxList(u32 canSwap) {return gxSyncList(canSwap);}
enum {GX_EMPTY=0x40}; //in the list: there were no polygons in memory
static void __attribute__((noinline)) gxListStart(u32 list)
{
  // Zelda Spirit Tracks waits until there are no vertices in memory before it draws the next picture. The ones of gxSyncList have to
  // go then. A strip starts with a complete polygon, this has to go as well
  for(u32 ii=0;ii<2;++ii)
  {
    if(ii!=((list>>1)&1)) gxSyncListStart(list);
    else if(list&GX_EMPTY) {GX(0x540)=0;waitFrames(1);gxWait();}
  }
}
static void __attribute__((noinline)) gxEnd(void) {gxSync();gxList(1);}

static bool matricesSave(void)
{
  SMatrices* m=MATRICES;
  if(!(R16(0x4000304)&8)) return false;
  gxWait();
  m->status=GX(GX_STATUS);
  if(m->status&0x2000) return false; //place for the projection is not free
  const u32 none=GX(0x604)?0:GX_EMPTY;
  GX(GX_MODE)=0;
  GX(GX_PUSH)=0;
  GX(GX_IDENTITY)=0;
  matrixRead(&m->now);
  GX(GX_MODE)=2;
  for(u32 ii=0;ii<31;++ii) {GX(GX_RESTORE)=ii;matrixRead(m->stack+ii);}
  GX(GX_MODE)=1;
  GX(GX_IDENTITY)=0;
  now.h.list=gxList(0)|none;
  GX(GX_MODE)=0;
  GX(GX_POP)=1;
  gxWait();
  copy(m->projection,(const u32*)0x4000640,16);
  matrixWrite(&m->now);
  gxWait();
  return true;
}

static void matricesLoad(u32 list)
{
  const SMatrices* m=MATRICES;
  if(!(R16(0x4000304)&8)) return;
  gxWait();
  GX(GX_STATUS)|=0x8000;
  const u32 level=(GX(GX_STATUS)>>8)&31;
  GX(GX_MODE)=3;
  GX(GX_IDENTITY)=0;
  GX(GX_MODE)=0;
  for(u32 ii=0;ii<16;++ii) GX(GX_LOAD44)=m->projection[ii];
  for(u32 ii=0;ii<31;++ii) {matrixWrite(m->stack+ii);GX(GX_STORE)=ii;}
  if(level!=((m->status>>8)&31)) GX(GX_POP)=(level-((m->status>>8)&31))&0x3f;
  matrixWrite(&m->now);
  GX(GX_VIEWPORT)=0xbfff0000; //can not be read, nearly always the whole screen
  gxWait();
  gxListStart(list);
}

#ifndef CARD_READONLY
// ---- the save file is a part of a state: games write only changed blocks of it and know what was there

enum {SAVE_SUM=1u<<31}; //to: only the sum
static u32 saveCopy(u32 to,u32 from) //sectors of the state file, 0 - the save file itself. Returns the sum
{
  u32 sum=0;
  const u32 all=saveMap.map.sectors;
  for(u32 pos=0;pos<all;)
  {
    u32 part=BUFFER_SIZE/512;
    if(part>all-pos) part=all-pos;
    for(u32 ii=0;ii<part;++ii)
    {
      u32* p=BUFFER+ii*128;
      if(from) readSector(from+pos+ii,p); else readCard(mapSector(saveMap.map.run,saveMap.map.runs,pos+ii),p);
      for(u32 jj=0;jj<128;++jj) sum=sum*33+p[jj];
    }
#ifdef CARD_COMPARE
    if(to&&to!=SAVE_SUM) writeSectors(to+pos,BUFFER,part);
    else
#endif
    if(to!=SAVE_SUM) for(u32 ii=0;ii<part;++ii)
    {
      if(to) writeSector(to+pos+ii,BUFFER+ii*128); else writeCard(mapSector(saveMap.map.run,saveMap.map.runs,pos+ii),BUFFER+ii*128);
    }
    pos+=part;
  }
  return sum;
}

static u32 savePlace(u32 slot) {return RTS_SAVE_DATA+(1+slot)*saveMap.map.sectors;}

static void saveRestore(u32 slot)
{
  const SHeader* h=&headers[slot].h;
  if(!saveMap.map.sectors||h->saveSectors!=saveMap.map.sectors) return;
  if(saveCopy(SAVE_SUM,savePlace(slot))!=h->saveSum) return; //other size of the save file meanwhile
  const u32 before=saveCopy(SAVE_SUM,0);
  if(before==h->saveSum) return;
  union {SRtsBackup b;u32 sector[128];}* u=(void*)BUFFER;
  readSector(RTS_BACKUP_SECTOR,u->sector);
  const bool known=u->b.magic==RTS_MAGIC&&u->b.loaded==before; //from the last load, the backup has more value
  u32 pending=known?u->b.pending:1;
  if(!known) saveCopy(RTS_SAVE_DATA,0);
  clear(u->sector,128);
  u->b.magic=RTS_MAGIC;u->b.sectors=saveMap.map.sectors;u->b.pending=pending;u->b.loaded=h->saveSum;
  writeSector(RTS_BACKUP_SECTOR,u->sector);
  flush();
  saveCopy(0,savePlace(slot));
  flush();
}

#endif
static void __attribute__((target("arm"),optimize("O2"),noinline)) soundFill(u32 wide,u32 from,u32 to)
{
  const u32 size=8<<wide;
  for(u32 a=from;a<to;a+=size)
  {
    if(a==RTS_X) a+=RTS_X_ALL;
    const u32 group=((a-RAM)>>wide)>>3;
    u32* p=(u32*)a;
    if(wide) for(u32 ii=0;ii<8;ii+=2) *p++=((soundPart(group,ii)<<8)&0xffff)|(soundPart(group,ii+1)<<24);
    else for(u32 ii=0;ii<8;ii+=4)
      *p++=(soundPart(group,ii)&0xff)|((soundPart(group,ii+1)&0xff)<<8)|((soundPart(group,ii+2)&0xff)<<16)|(soundPart(group,ii+3)<<24);
  }
}

// Captures of a game with an echo: where it has their addresses, see captureAlarm. arm7 is far too slow for this
const u32* scan(u32 value,const u32* from,const u32* to);
static u32 echoFind(void)
{
  arm7(CMD_ECHO,0,0,0);
  const u32 left=share.from,right=share.to;
  if(!left||!right) return 0;
  for(const u32* p=(const u32*)RAM;p<(const u32*)(RAM+0x3f0000);)
  {
    p=scan(left,p,(const u32*)(RAM+0x3f0000));
    for(const u32* m=p-8;m<p;++m)
      if(m[0]==left&&m[1]==right&&echoParts(m)&&(u32)m-RTS_X>=RTS_X_ALL) return (u32)m;
  }
  return 0;
}

// Sounds without end. The rest of the state is on the card, so memory can be used to find what they play. True: they stopped
static bool soundSave(u32 slot)
{
  arm7(CMD_SOUND_FIND,echoFind(),0,0);
  const u32 channels=share.size;
  if(!channels) return false;
  progressStart("Saving music","Saving slot %, do not power off",slot);
  for(u32 wide=0;wide<2;++wide)
  {
    u32 from=RAM+0x4000,to=RAM+0x3fc000;
    for(u32 ch=0;ch<16;++ch)
    {
      if(!(channels&(1<<ch))||((share.regs7.sound[ch]>>29)&1)!=wide) continue;
      // the sound can be in the memory for the capture, so there are two places for it
      for(u32 place=0x2300000;place>=0x2100000;place-=0x200000)
      {
        const u32 loops=share.regs7.loops;
        soundFill(wide,from,to);
        arm7(CMD_SOUND_MEASURE,ch,place,0);
        from=place;to=place+SOUND_SIZE;
        if(share.regs7.loops!=loops) break;
      }
    }
  }
  ram(false);
  return true;
}

#ifdef CARD_READONLY
static bool putAll(const u32* p,u32 sectors)
{
  for(;sectors&&!failed;--sectors) {failed=!nandPut(p);if(p) p+=128;}
  return !failed;
}

// The picture is on the upper screen since the start of the menu. If a state was shown there the game is shown again for a moment
void pictureAgain(void)
{
  screensEnd(false);
  takePicture();
  screensStart();
  menuDraw();
}

// Everything the game has, up to the end of its memory. Not changed until here, so it can be done again
static bool dataSave(u32 place)
{
  failed=!nandErase(place,0);
  if(failed) return false;
  clear(bitmap,3*128);
  nandSum=1;packed=true;unpacked=0;
  packEnd=states.block>>9;
  nandStart(place,packEnd);
  putAll((const u32*)TOP,RTS_S_LINES);
  packEnd+=RTS_S_LINES;
  save(RTS_D_PALETTE,palette,4);
  save(RTS_D_OAM,oam,4);
  save(RTS_D_ITCM,(const u32*)0x1ff8000,64);
  save(RTS_D_DTCM,(const u32*)(getDtcm()&~0xfff),32);
  progress(2,PROGRESS_ALL);
  vramAll(true,share.regs9.banks);
  progress(6,PROGRESS_ALL);
  wram7(true);
  ram(true);
  packEnd=(packEnd+3)&~3;
  return !failed&&nandEnd();
}

static void bankReload(u32 bank) //from the state
{
  VRAM(bank)=0x80;
  load(RTS_D_VRAM+(bank?1184:0),(u32*)(bank?0x6894000:0x6800000),bank?32:256); //A or G
  VRAM(bank)=share.regs9.vram[bank];
}

// The new state goes to the place without the newest one, and is valid with the last page. So it does no harm if this ends at any time.
// First all data, then it is checked. After that video memory and the memory for sounds can be used to find the rest
static bool slotSave(SConfig* c,bool* sound)
{
  SRegs9* r=&share.regs9;
  const u32 place=1-statePlace;
  u32 bad=0;
  if(!now.h.picture) pictureAgain();
  slotSector=NAND_AT(place,0);
  stateThere[place]=false;
  progressFrom=0;
  for(u32 ii=0;ii<RTS_STATES_BLOCKS;++ii) nandOrder[ii]=ii;
  while(progressStart("Saving","Saving slot %, do not power off",0),!dataSave(place))
  {
    // a block can wear out. The others are used from now on
    if(++bad>3||!nandBad()) return false;
    u32 ii=0;
    while(ii<RTS_STATES_BLOCKS-1&&nandOrder[ii]!=nandBad()) ++ii;
    for(;ii<RTS_STATES_BLOCKS-1;++ii) nandOrder[ii]=nandOrder[ii+1];
  }
  if(!dataCheck(packEnd,0,nandSum,72)) return false;
  flush();
  // registers that can not be read. Banks A and G are free for a moment
  for(u32 ii=0;ii<7;++ii) if(ii!=2&&ii!=3) VRAM(ii)=0x80;
  VRAM(6)=0x81;
  measure(&now.h.m);
  now.h.scrolls=2;
  for(u32 ii=0;ii<7;++ii) if(ii!=2&&ii!=3) VRAM(ii)=r->vram[ii];
  bankReload(0);bankReload(6);
  arm7(CMD_REGS_SAVE,0,0,0);
  now.h.gx=matricesSave();
  now.h.saveSum=saveMemorySum(c); //uses the buffer of nandPut()
  nandStart(place,0);
  putAll(WORK,MATRICES_SECTORS);
  now.h.fog.there=0;
  if(now.h.gx&&(R16(0x4000060)&0x80))
  {
    VRAM(0)=0x80;
    fogMeasure(&now.h.fog);
    const SMatrices* m=MATRICES;
    GX(GX_MODE)=0;
    for(u32 ii=0;ii<16;++ii) GX(GX_LOAD44)=m->projection[ii];
    matrixWrite(&m->now);
    gxWait();
    bankReload(0);
  }
  if(now.h.gx) gxListStart(now.h.list);
  now.h.patches=0;
  putAll(bitmap,3);
  const u32* p=(const u32*)c->patches;
  const u32 sectors=p?(1+p[0]*2+127)>>7:0;
  if(sectors<=RTS_PATCHES) now.h.patches=sectors;
  putAll(p,now.h.patches);
  putAll(0,RTS_PATCHES-now.h.patches);
  thumb((const u16*)TOP,(u16*)WORK);
  putAll(WORK,RTS_THUMB_SECTORS);
  *sound=soundSave(0);
  putAll(share.sector9,1);putAll(share.sector7,1);
  now.h.version=STATE_VERSION;now.h.id=states.id;now.h.hide=saveHide;now.h.serial=stateSerial+1;now.h.end=packEnd;now.h.sum=nandSum;
  for(u32 ii=0;ii<RTS_STATES_BLOCKS;++ii) now.h.order[ii]=nandOrder[ii];
  now.h.headerSum=headerSum(&now);
  return !failed&&!nandError&&nandHeader(now.sector);
}

bool stateDelete(const SConfig* c) //both, the older one first: it must not come back
{
  bool res=true;
  for(u32 ii=0;ii<2;++ii)
  {
    const u32 place=ii?statePlace:1-statePlace;
    if(!nandErase(place,0)||!nandClose(place,0)) res=false;
    stateThere[place]=false;
  }
  if(!res) stateThere[0]=stateThere[1]=true;
  stateFind(c);
  return res;
}
#else
static bool slotSave(u32 slot,SConfig* c) //true: sounds have to be started again
{
  SRegs9* r=&share.regs9;
  slotSector=RTS_SLOT_SECTOR+slot*RTS_SLOT_SECTORS;
  progressStart("Saving","Saving slot %, do not power off",slot);
  // banks of main engine are free for a moment, G is kept in the file
  flush();
  for(u32 ii=0;ii<7;++ii) if(ii!=2&&ii!=3) VRAM(ii)=0x80;
  for(u32 ii=0;ii<32;++ii) writeSector(RTS_VRAM_SECTOR+256+ii,(const u32*)0x6894000+ii*128); //place of bank B
  vramToFile(0);
  VRAM(6)=0x81;
  measure(&now.h.m);
  now.h.scrolls=2;
  VRAM(6)=0x80;
  for(u32 ii=0;ii<32;++ii) readSector(RTS_VRAM_SECTOR+256+ii,(u32*)0x6894000+ii*128);
  vramFromFile(0);
  flush();
  for(u32 ii=0;ii<7;++ii) if(ii!=2&&ii!=3) VRAM(ii)=r->vram[ii];
  clear(bitmap,3*128);clear(headers[slot].sector,128);
#ifdef CARD_PACK
  packEnd=0;packed=CARD_SLOW;unpacked=0;
  now.h.version=packed?RTS_VERSION_PACKED:RTS_VERSION;
#else
  packed=false;
#endif
  writeSector(SLOT(RTS_S_HEADER),headers[slot].sector); //not valid until the end
  save(RTS_D_PALETTE,palette,4);
  save(RTS_D_OAM,oam,4);
  save(RTS_D_ITCM,(const u32*)0x1ff8000,64);
  save(RTS_D_DTCM,(const u32*)(getDtcm()&~0xfff),32);
  progress(2,72);
  vramAll(true,r->banks);
  progress(6,72);
  wram7(true);
  ram(true);
  arm7(CMD_REGS_SAVE,0,0,0);
  now.h.gx=matricesSave();
  if(now.h.gx) for(u32 ii=0;ii<MATRICES_SECTORS;++ii) writeSector(SLOT(RTS_S_GX+ii),WORK+ii*128);
  now.h.fog.there=0;
  if(now.h.gx&&(R16(0x4000060)&0x80))
  {
    // polygons are lost, games with fog draw them all the time
    flush();
    vramToFile(0);
    fogMeasure(&now.h.fog);
    const SMatrices* m=MATRICES;
    GX(GX_MODE)=0;
    for(u32 ii=0;ii<16;++ii) GX(GX_LOAD44)=m->projection[ii];
    matrixWrite(&m->now);
    gxWait();
    vramFromFile(0);
  }
  if(now.h.gx) gxListStart(now.h.list);
  now.h.saveSectors=saveMap.map.sectors;
  if(now.h.saveSectors) now.h.saveSum=saveCopy(savePlace(slot),0);
  now.h.patches=0;
  if(c->patches)
  {
    const u32* p=(const u32*)c->patches;
    const u32 sectors=(1+p[0]*2+127)>>7;
    if(sectors<=RTS_PATCHES)
    {
      for(u32 ii=0;ii<sectors;++ii) writeSector(SLOT(RTS_S_PATCHES+ii),p+ii*128);
      now.h.patches=sectors;
    }
  }
  const bool sound=soundSave(slot);
  if(now.h.picture) copySectors(SLOT(RTS_S_PICTURE),RTS_NOW_SECTOR,RTS_PICTURE_SECTORS+RTS_THUMB_SECTORS);
  for(u32 ii=0;ii<3;++ii) writeSector(SLOT(RTS_S_BITMAP+ii),bitmap+ii*128);
  writeSector(SLOT(RTS_S_REGS9),share.sector9);
  writeSector(SLOT(RTS_S_REGS7),share.sector7);
  copy(headers[slot].sector,now.sector,128);
  writeSector(SLOT(RTS_S_HEADER),headers[slot].sector);
  flush();
  c->slot=slot;
  return sound;
}

#endif

static void slotLoad(u32 slot,SConfig* c)
{
  SRegs9* r=&share.regs9;
#ifndef CARD_READONLY
  slotSector=RTS_SLOT_SECTOR+slot*RTS_SLOT_SECTORS;
  progressStart("Loading","Loading slot %",slot);
  saveRestore(slot);
#endif
  const u32 banks=r->banks;
  for(u32 ii=0;ii<3;++ii) readSector(SLOT(RTS_S_BITMAP+ii),bitmap+ii*128);
#ifdef CARD_READONLY
  packed=true;
#else
  packed=headers[slot].h.version==RTS_VERSION_PACKED;
#endif
  unpacked=0;
  readSector(SLOT(RTS_S_REGS9),share.sector9);
  readSector(SLOT(RTS_S_REGS7),share.sector7);
  for(u32 ii=0x40000b8;ii<0x40000e8;ii+=12) R32(ii)=0;
  if(R16(0x4000304)&8)
  {
    R32(0x4000600)=0x20008000; //drops commands of 3d
    for(u32 ii=0;ii<0x100000&&(R32(0x4000600)&0x8000000);++ii) ;
    gxEnd();
    R32(0x4000540)=0; //polygons of the picture the game was drawing
    gxWait();
  }
  sessionKeep(c);
  hooksKeep();
  ram(false);
  load(RTS_D_ITCM,(u32*)0x1ff8000,(u32)c<0x2000000?56:(c->back<0x2000000?62:64)); //the loader is after it
  load(RTS_D_DTCM,(u32*)(getDtcm()&~0xfff),32);
  wram7(false);
  hooksApply();
  vramAll(false,banks&r->banks);
  load(RTS_D_OAM,oam,4);
  load(RTS_D_PALETTE,palette,4);
  sessionApply(c,keepStart,keepSize,SLOT(RTS_S_PATCHES),headers[slot].h.patches,headers[slot].h.card,headers[slot].h.chip);
  cheatsUndo(false);
  if(headers[slot].h.gx) for(u32 ii=0;ii<MATRICES_SECTORS;++ii) readSector(SLOT(RTS_S_GX+ii),WORK+ii*128); //used in the end
  flush();
  c->slot=slot;
}

// Time since arm7 has stopped, in 64 cycles. The stub has kept the timer of the sdk of this moment, it ends each 125 ms. This is always
// at the start of a vblank, so the line tells how often it has ended: 65536 is a half of a picture more than 7 pictures
#define CLOCK R16(0x4000100)
static u32 stopped(u32 from)
{
  const u32 time=(CLOCK-from)&0xffff,line=R16(0x4000006);
  u32 best=~0u,all=0;
  for(u32 ii=0;ii<8;++ii)
  {
    u32 v=60*560190+(line+72)*2130-(time+(ii<<16))*64;
    while(v>=560190) v-=560190;
    if(v<best) {best=v;all=time+(ii<<16);}
  }
  return all;
}

void main9(u32 action,SConfig* c,u32* frame)
{
  const u32 held=c->held,wait=stopped(held);
  c->held=0; //is a part of the state
  shift=c->shift;left=0;saved=0;
#if defined(CARD_SHIFT)&&!defined(CARD_READONLY)
  cardShift=shift;shift=CARD_SHIFT(shift);
#endif
  // most of DSi enhanced games start at 0x2004000, the loader is before them
  keepReset=false;
  if((u32)c<0x2000000) //most of the loader is in itcm, the rest is at the part of the stub for arm7
  {
    if((u32)c+c->arm7<0x23ff000) {keepStart=0x23fe000;keepSize=0x1000;} else {keepStart=0x23ff100;keepSize=0x980;}
    keepReset=c->back>=0x2000000;
  }
  else if((u32)c<0x2004000) {keepStart=0x2000000;keepSize=0x4000;} else {keepStart=0x23fc000;keepSize=0x3000;}
  // the code of reset is in itcm if the game uses the start of this memory, see SoftResetTarget in the loader
  if((u32)c>=0x2000000&&c->back<0x2000000) {keepStart+=0x800;keepSize-=0x800;}
#ifdef CARD_READONLY
  firstSector=c->start;
#else
  INDEX.runs=1;INDEX.run[0].file=0;INDEX.run[0].card=c->start;
  readSector(0,index9.sector);
#endif
  readSector(RTS_THEME_SECTOR,themeSector.sector);
  readSector(RTS_INFO_SECTOR,infoSector.sector);
#ifdef CARD_READONLY
  readSector(RTS_STATES_SECTOR,statesSector.sector);
#else
  readCard(info.settingsCard,settingsSector.sector);
  if(info.saves) readSector(RTS_SAVE_SECTOR,saveMap.sector); else saveMap.map.sectors=0;
#endif
  flush();

  // arm7 waits in its handler. The offset is from the place where its code adds it to pc
  share.cmd=CMD_NONE;share.ready=0;
  share.back=(u32)c+c->arm7back;
  STATE=(u32)c+c->arm7-(R32(0x27fff70)+6);
  while(!share.ready) ;

  SRegs9* r=&share.regs9;
  r->fifoCount=fifoTake(r->fifo);
  for(u32 ii=0;ii<23;++ii) r->cpu[ii]=banks9[ii];
  for(u32 ii=0;ii<IO_COUNT;++ii) r->io[ii]=ioRead(ii);
  r->banks=0;
  for(u32 ii=0;ii<9;++ii) {r->vram[ii]=VRAM(ii);if(!vramOfArm7(ii,VRAM(ii))) r->banks|=1<<ii;}
  R16(0x4000304)|=0x203; //palette and oam are there only with power
  copy(palette,(const u32*)0x5000000,512);
  copy(oam,(const u32*)0x7000000,512);
  clear(now.sector,128);
  arm7(CMD_CLOCK,0,0,0);
  now.h.magic=RTS_MAGIC;now.h.version=RTS_VERSION;now.h.game=R32(0x27ffe0c);now.h.crc=R16(0x27fff5e);
  now.h.dtcm=getDtcm();now.h.sectors=RTS_D_COUNT;now.h.stub=(u32)c;now.h.card=CARD_ID;now.h.chip=chipId();
  now.h.date=share.date;now.h.time=share.time;
#ifdef CARD_READONLY
  bool loaded=false,sound=false;
  slots=1;c->slot=0;
  const u32 selected=0;
  failed=false;progressFrom=0;
  stateThere[0]=stateThere[1]=true;
  stateFind(c);
  saveHide=headers[0].h.hide;
  if(!headerValid(headers,c)) takePicture(); //else the state is on the upper screen
  screensStart();
  u32 what;
  while((what=menu(c))==MENU_LOAD)
  {
    progressStart("Loading","Loading slot %",0);
    if(dataCheck(headers[0].h.end,RTS_S_END,headers[0].h.sum,0))
    {
      progressFrom=PROGRESS_ALL-72;
      slotLoad(0,c);
      loaded=true;
      progressEnd("Loaded","Slot % is loaded",0);
      break;
    }
    // the other place can have the one before it
    stateThere[statePlace]=false;
    stateFind(c);
    message("Load",headerValid(headers,c)?"Damaged. The one before is shown.":"The state is damaged.");
    waitFrames(120);
    if(!headerValid(headers,c)) pictureAgain();
  }
  if(what==MENU_SAVE)
  {
    if(slotSave(c,&sound)) progressEnd("Saved","Slot % is saved",0);
    else {message("Save","The slot could not be saved.");waitFrames(120);}
  }
#else
  slots=INDEX.slots;
  for(u32 ii=0;ii<RTS_SLOTS;++ii)
  {
    if(ii<slots) readSector(RTS_SLOT_SECTOR+ii*RTS_SLOT_SECTORS,headers[ii].sector);
    else clear(headers[ii].sector,128);
  }
  if(c->slot>=slots) c->slot=0;
  const u32 selected=c->slot;
  if(action!=ACTION_MENU&&slots>RTS_QUICK_SLOT) c->slot=RTS_QUICK_SLOT;
  takePicture();
  screensStart();

  if(action!=ACTION_MENU) quickStart(c,action==ACTION_SAVE);
  u32 what=action==ACTION_SAVE?MENU_SAVE:action==ACTION_LOAD?MENU_LOAD:menu(c);
  bool loaded=false,sound=false;
  if(what==MENU_LOAD)
  {
    if(headerValid(&headers[c->slot],c)) {slotLoad(c->slot,c);loaded=true;progressEnd("Loaded","Slot % is loaded",c->slot);}
    else {message("Load","This slot is empty.");waitFrames(60);}
  }
  else if(what==MENU_SAVE||what==MENU_SAVE_EXIT)
  {
    sound=slotSave(c->slot,c);
    progressEnd("Saved","Slot % is saved",c->slot);
  }
#endif
  waitKeys();
  if(loaded)
  {
    for(u32 ii=0;ii<23;++ii) banks9[ii]=r->cpu[ii];
    arm7(CMD_REGS_LOAD,0,0,0);
  }
  if(loaded&&headers[c->slot].h.scrolls)
  {
    const struct SMeasure* m=&headers[c->slot].h.m;
    for(u32 ii=0;ii<4;++ii) R32(0x4000010+ii*4)=m->scroll[ii];
    if(headers[c->slot].h.scrolls>1)
    {
      for(u32 ii=0;ii<4;++ii) R16(0x4000040+ii*2)=m->windows[ii];
      R16(0x4000054)=m->fade;R16(0x4000052)=m->alpha;R16(0x4001052)=m->alphaSub;
    }
  }
  if(loaded&&headers[c->slot].h.fog.there)
  {
    const struct SFog* f=&headers[c->slot].h.fog;
    R32(0x4000358)=f->color;R32(0x400035c)=f->offset;R32(0x4000350)=f->clear;
    for(u32 ii=0;ii<8;++ii) R32(0x4000360+ii*4)=f->table[ii];
  }
  else if(loaded) for(u32 ii=0;ii<8;++ii) R32(0x4000360+ii*4)=0; //state of an older build: no fog is better than fog of other place
  screensEnd(loaded);
  if(loaded&&headers[c->slot].h.gx) matricesLoad(headers[c->slot].h.list);
  if(action!=ACTION_MENU) c->slot=selected; //the row in the menu stays
  if(loaded) timersLoad(r->io);
  if(what==MENU_EXIT||what==MENU_SAVE_EXIT||isRestart(what))
  {
    if(isRestart(what))
    {
#ifdef CARD_READONLY
      const u32 v=what==MENU_RESTART?RTS_MAGIC:RTS_TURN_ON;
      R32(RTS_RESTART)=v;R32(RTS_RESTART+4)=~v; //without cache there
#else
      settings.restart=1;
      writeCard(info.settingsCard,settingsSector.sector);
      flush();
#endif
    }
    if(R16(0x4000304)&8) {gxEnd();R32(0x4000540)=0;waitFrames(2);} //reset starts only without polygons
    frame[0]=c->keyReset; //the code after the stub takes it for the keys
  }
  keysApply(c);
  share.from=echoFind();
  share.size=loaded?RESUME_LOADED:sound?RESUME_SOUND:0; //sound of the state
  share.to=(R16(0x4000102)&0x83)==0x81?wait:0; //see alarmsMove
  share.time=(CLOCK-held)&0xffff;
  share.cmd=CMD_RESUME;
  while(share.ready) ;
  fifoGive(share.regs7.fifo,share.regs7.fifoCount);
  while(STATE!=(u32)-20) ;
  // wait until arm7 is in its handler, memory of the engine changes now
  R16(0x27fff60)=0xffff;
  while(R16(0x27fff60)==0xffff) ;
}
