/*
    ncarddual.cpp - test for games of more than 256 MB on N-Card, only in the build "ncarddual"

    Looks for the code which reads the card in the game, writes the two tables, and then reads with the same code as in a game. The
    game does not start, and the save memory is only read.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#if defined(NCARD_DUALTEST)

#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <fcntl.h>
#include <unistd.h>
#include <ncard.h>
#include "ncardlauncher.h"
#include "msgbox.h"
#include "progresswnd.h"
#include "ncard_dual_bin.h"

static void hide(void)
{
  if(progressWnd().isVisible()) progressWnd().hide();
}

static void show(const std::string& aText)
{
  hide();
  akui::messageBox(NULL,"N-Card",aText,MB_OK);
}

//---- code of the game

// The usual compression for code in games, from the end to the start. aEnd: end of the packed data. 0: is not packed or wrong
static u32 unpack(u8* aData,u32 aEnd,u32 aMax)
{
  if(aEnd<8) return 0;
  u32 header,extra;
  memcpy(&header,aData+aEnd-8,4);
  memcpy(&extra,aData+aEnd-4,4);
  const u32 packed=header&0xffffff,skip=header>>24;
  if(!extra||packed>aEnd||skip>packed||aEnd+extra>aMax) return 0;
  const u32 stop=aEnd-packed;
  u32 from=aEnd-skip,to=aEnd+extra;
  while(from>stop)
  {
    u32 flags=aData[--from];
    for(u32 ii=0;ii<8&&from>stop;++ii,flags<<=1)
    {
      if(!(flags&0x80)) {if(to<=stop) return 0;aData[--to]=aData[--from];continue;}
      if(from<stop+2) return 0;
      const u32 high=aData[--from],low=aData[--from];
      const u32 back=(((high&15)<<8)|low)+3,count=(high>>4)+3;
      if(to<stop+count||to+back>aEnd+extra) return 0;
      for(u32 jj=0;jj<count;++jj) {--to;aData[to]=aData[to+back];}
    }
  }
  return aEnd+extra;
}

struct TFound
{
  u32 known,restart,other,places[8]; //other: reads the card in an own way
  int file[8];                       //overlay, or -1
  u32 inOverlay;                     //known functions there, they are not changed by the loader
};

static bool isKnown(const u32* aPtr)
{
  return (0xe59f3070==aPtr[0]&&0xe5932000==aPtr[1]&&0xe2122102==aPtr[2]&&0x1afffffc==aPtr[3])||
    (0xe59f3050==aPtr[0]&&0xe5932000==aPtr[1]&&0xe3120102==aPtr[2]&&0x1afffffc==aPtr[3])||
    (0xe92d4038==aPtr[0]&&0xe1a00c00==aPtr[1]&&0xe1802421==aPtr[2]&&0xe1a03c01==aPtr[3])||
    (0x0a0ab4f0==aPtr[0]&&0x1c160600==aPtr[1]&&0x20024306==aPtr[2]);
}

// The code for the restart has the address of these registers behind itself. aPos: first word of its known part, aRegister: has the address
static u32 restartConstant(const u32* aData,u32 aPos,u32 aRegister)
{
  for(u32 ii=1;ii<=64&&ii<=aPos;++ii)
  {
    const u32 value=aData[aPos-ii];
    if((value&0xfffff000)==(0xe59f0000|aRegister<<12)) return (value&3)?0:aPos-ii+2+(value&0xfff)/4; //ldr rx, [pc, #xxx]
  }
  return 0;
}

// Code which sends a command has the address of the command (40001a8) or the start of these registers near it
static void search(const u32* aData,u32 aSize,u32 aAddress,int aFile,TFound& aFound)
{
  u32 last=0,own=0; //end of the known function, constant of the restart
  for(u32 ii=0;ii+4<=aSize/4;++ii)
  {
    const u32 value=aData[ii];
    if(isKnown(aData+ii))
    {
      if(aFile<0) ++aFound.known; else ++aFound.inOverlay;
      last=ii+0x90/4;
      continue;
    }
    if((0xe5c8e000==value&&0xe59f807c==aData[ii+1]&&0xe5c8e000==aData[ii+2])||(0xe5c7500c==value&&0xe5c7500d==aData[ii+1]&&0xe5c7500e==aData[ii+2]))
    {
      if(aFile<0)
      {
        ++aFound.restart;
        own=restartConstant(aData,ii,0xe5c8e000==value?8:7);
      }
      continue;
    }
    const bool constant=value==0x040001a8||value==0x040001a1;
    const bool code=(value&0xfc100fff)==0xe40001a8; //str xx, [xx, #0x1a8]
    if((constant||code)&&ii>=last&&(!own||ii!=own))
    {
      if(aFound.other<8) {aFound.places[aFound.other]=aAddress+ii*4;aFound.file[aFound.other]=aFile;}
      ++aFound.other;
    }
  }
}

static bool load(int aFile,u32 anOffset,void* aData,u32 aSize)
{
  return lseek(aFile,anOffset,SEEK_SET)==(off_t)anOffset&&read(aFile,aData,aSize)==(ssize_t)aSize;
}

static std::string searchGame(int aFile,const u32* aHeader)
{
  TFound found;
  memset(&found,0,sizeof(found));
  u32 skipped=0;
  char text[128];
  {
    const u32 size=aHeader[11];
    const u32 room=(size>0x200000)?size:0x200000;
    u32 max=room;
    u8* data=NULL;
    while(!data&&max>=size&&max) {data=(u8*)malloc(max);if(!data) max-=0x40000;}
    if(!data) return "Code of the game: no memory. ";
    if(!load(aFile,aHeader[8],data,size)) {free(data);return "Code of the game: can not read. ";}
    u32 full=size;
    for(u32 ii=8;ii+8<=size;ii+=4)
    {
      const u32* ptr=(u32*)(data+ii);
      if(0xdec00621!=ptr[0]||0x2106c0de!=ptr[1]) continue;
      const u32 end=ptr[-2];
      if(!end) break;
      full=(end>aHeader[10]&&end-aHeader[10]<=size)?unpack(data,end-aHeader[10],max):0;
      break;
    }
    if(full) search((u32*)data,full,aHeader[10],-1,found); else ++skipped;
    free(data);
  }
  const u32 count=aHeader[21]/32;
  u32 (*table)[8]=(u32(*)[8])malloc(count*32+4);
  if(count&&(!table||!load(aFile,aHeader[20],table,count*32))) skipped+=count;
  else for(u32 ii=0;ii<count;++ii)
  {
    if(!(ii&15)) progressWnd().setPercent(ii*100/count);
    const u32* row=table[ii];
    u32 place[2];
    bool ok=load(aFile,aHeader[18]+row[6]*8,place,8)&&place[1]>place[0];
    const u32 size=place[1]-place[0],max=(row[2]>size)?row[2]:size;
    if(ok&&max<4) continue;
    u8* data=ok?(u8*)malloc(max):NULL;
    ok=data&&load(aFile,place[0],data,size);
    if(ok)
    {
      const u32 full=(row[7]&0x1000000)?unpack(data,(row[7]&0xffffff)<=size?(row[7]&0xffffff):0,max):size;
      if(full) search((u32*)data,full,row[1],ii,found); else ok=false;
    }
    free(data);
    if(!ok) ++skipped;
  }
  free(table);
  sprintf(text,"Read code: %lu known, %lu restart, %lu in overlays, %lu other. ",(unsigned long)found.known,(unsigned long)found.restart,(unsigned long)found.inOverlay,(unsigned long)found.other);
  std::string res=text;
  for(u32 ii=0;ii<found.other&&ii<8;++ii)
  {
    if(found.file[ii]<0) sprintf(text,"%lx ",(unsigned long)found.places[ii]);
    else sprintf(text,"%d:%lx ",found.file[ii],(unsigned long)found.places[ii]);
    res+=text;
  }
  sprintf(text,"Not checked: %lu of %lu. ",(unsigned long)skipped,(unsigned long)(count+1));
  return res+text;
}

//---- reads with the tables

typedef void (*TCommand)(u32 aCommand,u32 anAddress);

enum
{
  KSamples=96,
  KSampleSize=2048, //4 sectors
  KDmaSectors=8,
  KState=4,         //place of the state in ncard_dual.bin, in words
  KSavePart=4096,
  KSaveSecond=0x20000,
  KMaxBits=8        //single wrong bits are normal in flash memory
};

static const u32 fixedSamples[]={ //pairs of these are next to each other
  0x0ffff800,0x10000000,0x8000,0x0fff8000,0x0fffc000,0x10000800,0x10004000,0x10007800,0x10008000,0x1fff3800,0x1fff4000,0x1fff8000,0x1ffff800
};

static struct
{
  TCommand command;
  u32 control,reads,bad,bits,first;
} test;

static void compare(const u32* aData,const u32* aGood,u32 anAddress)
{
  u32 bits=0;
  for(u32 ii=0;ii<128;++ii) for(u32 value=aData[ii]^aGood[ii];value;value&=value-1) ++bits;
  ++test.reads;
  if(bits>KMaxBits)
  {
    if(!test.bad++) test.first=anAddress;
  }
  else test.bits+=bits;
}

static void readSector(u32 anAddress,u32* aData)
{
  test.command(0xb7,anAddress);
  REG_ROMCTRL=test.control;
  u32 pos=0;
  while(REG_ROMCTRL&0x80000000)
  {
    if(!(REG_ROMCTRL&0x800000)) continue;
    const u32 value=REG_CARD_DATA_RD;
    if(pos<128) aData[pos++]=value;
  }
}

// aOne: one dma for all sectors, as in newer games. Interrupts stay on
static void readDma(u32 anAddress,u32* aData,u32 aSectors,bool aOne)
{
  vu32* dma=(vu32*)0x40000bc; //channel 1
  DC_FlushRange(aData,aSectors*512);
  while(REG_ROMCTRL&0x80000000);
  for(u32 ii=0;ii<aSectors;++ii)
  {
    if(!ii||!aOne)
    {
      dma[2]=0;
      dma[0]=0x4100010;
      dma[1]=(u32)(aData+ii*128);
      dma[2]=0xaf000001;
    }
    test.command(0xb7,anAddress+ii*512);
    REG_ROMCTRL=test.control;
    while(REG_ROMCTRL&0x80000000);
  }
  dma[2]=0;
  DC_InvalidateRange(aData,aSectors*512);
}

static u8 spi(u8 aValue)
{
  REG_AUXSPIDATA=aValue;
  while(REG_AUXSPICNT&0x80);
  return REG_AUXSPIDATA;
}

// As a game reads its save
static void readSave(u32 anOffset,u8* aData,u32 aSize)
{
  while(REG_ROMCTRL&0x80000000);
  REG_AUXSPICNT=0xa040;
  spi(3);
  spi(anOffset>>16);
  spi(anOffset>>8);
  spi(anOffset);
  for(u32 ii=0;ii<aSize;++ii)
  {
    if(ii+1==aSize) REG_AUXSPICNT=0xa000;
    aData[ii]=spi(0);
  }
  REG_AUXSPICNT=0;
}

static bool sameSave(const u8* aGood,u8* aWork)
{
  readSave(0,aWork,KSavePart);
  bool res=!memcmp(aWork,aGood,KSavePart);
  readSave(KSaveSecond,aWork,KSavePart);
  return res&&!memcmp(aWork,aGood+KSaveSecond,KSavePart);
}

static std::string result(const char* aName)
{
  char text[96];
  sprintf(text,"%s: %lu reads, %lu wrong",aName,(unsigned long)test.reads,(unsigned long)test.bad);
  std::string res=text;
  if(test.bad) {sprintf(text," (%lx)",(unsigned long)test.first);res+=text;}
  test.reads=test.bad=0;
  return res+". ";
}

void NCardDual(const std::string& aRom,u32 aSize)
{
  if(aSize<=(u32)KNCardPart*KNCardParts)
  {
    show("This test needs a game of more than 256 MB.");
    return;
  }
  int f=open(aRom.c_str(),O_RDONLY);
  u32 header[128];
  if(f<0||!load(f,0,header,sizeof(header))) {if(f>=0) close(f);show("Can not read this game.");return;}
  progressWnd().setTipText("Looking for the code that reads the card");
  progressWnd().setPercent(0);
  progressWnd().show();
  char text[128];
  sprintf(text,"%.4s, %lu MB. ",(const char*)(header+3),(unsigned long)(aSize>>20));
  const std::string code=text+searchGame(f,header);
  // what the reads have to give, from the file
  static u32 places[KSamples];
  u8* good=(u8*)malloc(KSamples*KSampleSize);
  u8* save=(u8*)malloc(KNCardSave);
  u8* work=(u8*)memalign(32,KDmaSectors*512);
  u8* stub=(u8*)memalign(32,(ncard_dual_bin_size+31)&~31);
  bool ok=good&&save&&work&&stub;
  u32 seed=0x12345,count=0;
  for(u32 ii=0;ok&&count<KSamples;++ii)
  {
    u32 place;
    if(ii<sizeof(fixedSamples)/4) place=fixedSamples[ii];
    else
    {
      seed=seed*1664525+1013904223;
      place=(seed>>2)&0x0ffff800&~(KSampleSize-1);
      if(ii&1) place=0x10000000+place%(aSize-0x10000000);
      place&=~(KSampleSize-1);
      if(place<0x8000) place+=0x8000;
    }
    if(place+KSampleSize>aSize) continue;
    ok=load(f,place,good+count*KSampleSize,KSampleSize);
    places[count++]=place;
  }
  close(f);
  if(!ok) {show(code+"Can not read the game, or no memory.");free(good);free(save);free(work);free(stub);return;}
  hide();
  if(ID_YES!=akui::messageBox(NULL,"N-Card",code+"Write the two tables and test them? Do not turn off the power.",MB_YES|MB_NO)) {free(good);free(save);free(work);free(stub);return;}
  u32 slots[2];
  progressWnd().setTipText("Testing");
  progressWnd().setPercent(0);
  progressWnd().show();
  std::string res;
  if(!ncardReadSave(save)) res="The save memory can not be read.";
  else if(!NCardTables(aRom,slots)||!slots[1]) res="The tables could not be written.";
  else if(!ncardCheckTables(slots)) res="FAILED: the card does not show the right data with both tables. Turn off the power.";
  else if(!ncardActivate(slots[0],ENCard2M)) res="FAILED: no answer from the card. Turn off the power.";
  if(!res.empty())
  {
    show(res);
    if('F'==res[0]) while(true) swiWaitForVBlank(); //files can not be read in this mode
    free(good);free(save);free(work);free(stub);
    return;
  }
  memcpy(stub,ncard_dual_bin,ncard_dual_bin_size);
  vu32* state=(vu32*)stub+KState;
  state[0]=slots[0];
  state[1]=slots[1];
  state[2]=state[3]=0;
  DC_FlushRange(stub,ncard_dual_bin_size);
  IC_InvalidateRange(stub,ncard_dual_bin_size);
  memset(&test,0,sizeof(test));
  test.command=(TCommand)(stub+4); //func_6
  test.control=(KNCardTimingGame&~0x07000000)|0xa1000000; //as a game does it. The loader puts this value into the header, the card needs it
  u32 saves=sameSave(save,work)?0:1;
  const bool saveOk=!saves;
  u32 switches=0;
  // the other half each time
  for(u32 ii=0;ii<6000;++ii)
  {
    if(!(ii%300)) progressWnd().setPercent(ii/100);
    const u32 half=ii&1;
    u32 index;
    do
    {
      seed=seed*1664525+1013904223;
      index=(seed>>8)%count;
    }
    while(places[index]>>28!=half);
    seed=seed*1664525+1013904223;
    const u32 sector=(seed>>9)&3,active=state[2];
    readSector(places[index]+sector*512,(u32*)work);
    if(state[2]!=active) ++switches;
    compare((u32*)work,(u32*)(good+index*KSampleSize)+sector*128,places[index]+sector*512);
    if(299==ii%300&&saveOk&&!sameSave(save,work)) ++saves;
  }
  res=result("Switch");
  // one dma from one half to the other: the first two places
  for(u32 ii=0;ii<1000;++ii)
  {
    if(!(ii%100)) progressWnd().setPercent(60+ii/40);
    readDma(places[0],(u32*)work,KDmaSectors,ii&1);
    for(u32 jj=0;jj<KDmaSectors;++jj) compare((u32*)work+jj*128,(u32*)good+jj*128,places[0]+jj*512);
    if(state[2]!=1) ++test.bad; //has to be in the upper half now
  }
  res+=result("DMA");
  // all places, one sector at a time and all 4
  for(u32 ii=0;ii<count*8;++ii)
  {
    if(!(ii%64)) progressWnd().setPercent(85+ii*15/(count*8));
    const u32 index=(ii*37)%count;
    readDma(places[index],(u32*)work,4,ii&8);
    for(u32 jj=0;jj<4;++jj) compare((u32*)work+jj*128,(u32*)(good+index*KSampleSize)+jj*128,places[index]+jj*512);
  }
  res+=result("All places");
  if(saveOk&&!sameSave(save,work)) ++saves;
  // time of 200 changes, and of 200 reads without one
  u32 times[2];
  for(u32 pass=0;pass<2;++pass)
  {
    cpuStartTiming(0);
    for(u32 ii=0;ii<200;++ii) readSector(pass?0x8000:0x8000+((ii&1)<<28),(u32*)work);
    times[pass]=timerTicks2usec(cpuEndTiming())/200;
  }
  sprintf(text,"%lu switches, %lu us each, repeated %lu, single bits %lu. Save memory: ",(unsigned long)switches,(unsigned long)(times[0]-times[1]),(unsigned long)state[3],(unsigned long)test.bits);
  res+=text;
  res+=!saveOk?"other data than expected":saves?"CHANGED":"ok";
  show("Test 5b. "+res+". Please take a photo, then turn off the power.");
  while(true) swiWaitForVBlank();
}

#endif
