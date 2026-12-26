/*
    check.cpp
    Runs the patcher of the loader on a game and looks if all parts have their place in memory.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#define protected public
#define private public
#include "patches.h"
#undef protected
#undef private
#include "acemaps.h"
#include "loader.h"
#include "reset.h"
#include "encryption.h"
#include "../../patches/rts/rts.h"
#include "rts_stub_bin.h"
#include "dma4_bin.h"
#include <string.h>
#include <fcntl.h>

extern "C"
{
  __attribute__((import_name("romSize"))) u32 romSize(void);
  __attribute__((import_name("romRead"))) u32 romRead(u32 aPos,void* aTarget,u32 aSize);

  // libc
  void* memcpy(void* a,const void* b,size_t n) {u8* d=(u8*)a;const u8* s=(const u8*)b;while(n--) *d++=*s++;return a;}
  void* memmove(void* a,const void* b,size_t n) {u8* d=(u8*)a;const u8* s=(const u8*)b;if(d<s) while(n--) *d++=*s++;else while(n--) d[n]=s[n];return a;}
  void* memset(void* a,int v,size_t n) {u8* d=(u8*)a;while(n--) *d++=v;return a;}
  int memcmp(const void* a,const void* b,size_t n) {const u8* x=(const u8*)a;const u8* y=(const u8*)b;for(;n--;++x,++y) if(*x!=*y) return *x-*y;return 0;}
  size_t strlen(const char* a) {size_t n=0;while(a[n]) ++n;return n;}
  int strcmp(const char* a,const char* b) {while(*a&&*a==*b) {++a;++b;} return (u8)*a-(u8)*b;}
  char* strcpy(char* a,const char* b) {char* r=a;while((*a++=*b++)) ;return r;}
  char* strcat(char* a,const char* b) {strcpy(a+strlen(a),b);return a;}
  char* strncat(char* a,const char* b,size_t n) {char* d=a+strlen(a);while(n--&&*b) *d++=*b++;*d=0;return a;}
  char* strrchr(const char* a,int c) {const char* r=NULL;for(;*a;++a) if(*a==c) r=a;return (char*)r;}
  char* strstr(const char* a,const char* b) {size_t n=strlen(b);for(;*a;++a) if(0==memcmp(a,b,n)) return (char*)a;return NULL;}

  // files: the game, and a file for save states which is always good
  enum {KGame=3,KStates=4};
  static u32 gPos[8];
  int open(const char* aName,int,...)
  {
    const int fd=strstr(aName,".rts")?KStates:(strstr(aName,".nds")?KGame:-1);
    if(fd>0) gPos[fd]=0;
    return fd;
  }
  int close(int) {return 0;}
  off_t lseek(int aFile,off_t aPos,int aFrom) {if(aFile<0) return -1;return gPos[aFile]=(SEEK_END==aFrom?romSize():0)+aPos;}
  ssize_t read(int aFile,void* aTarget,size_t aSize)
  {
    if(KStates==aFile) {const u32 h[4]={RTS_MAGIC,RTS_VERSION,0,0};if(aSize>16) aSize=16;memcpy(aTarget,h,aSize);return aSize;}
    if(KGame!=aFile) return -1;
    const u32 res=romRead(gPos[aFile],aTarget,aSize);
    gPos[aFile]+=res;
    return res;
  }
  int fstat(int,struct stat* aStat) {aStat->st_size=romSize();return 0;}

  void zeroMemoryITCM(void* a,u32 n) {memset(a,0,n);}
  void copyMemoryITCM(void* s,void* d,u32 n) {memcpy(d,s,n);}
  void fillMemoryITCM(void* a,u32 n,u32 v) {for(u32 ii=0;ii<n/4;++ii) ((u32*)a)[ii]=v;}
  u32 swiCRC16(u16 crc,void* data,u32 size)
  {
    const u8* p=(const u8*)data;u32 c=crc;
    while(size--) {c^=*p++;for(int ii=0;ii<8;++ii) c=(c&1)?(c>>1)^0xa001:c>>1;}
    return c;
  }
}
extern "C" u32 size_mask(u32 aSize) {u32 r=1;while(r<aSize) r<<=1;return r-1;} //as in rpgmaps: next power of two
u32 ioAceCardInfo(void) {return 0;}
bool copy_data_itcm=false;u32 data_destination_itcm=0,data_size_itcm=0,boot_stub_size=0;

static u32 gMessage=0;
void showMsg(u32,u16 aColor) {gMessage=aColor;}
void showMsgandWait(u32,u16 aColor) {gMessage=aColor;}

// place of files on the card does not matter here
CAceMap gAceMap;
bool CAceMap::Build(const char*,u32,TPieces) {return true;}
u32 CAceMap::Sector(u32 anOffset) const {return 1000+(anOffset>>9);}
void CAceMap::Apply(u32*,u32*) const {}
void CAceMap::Read(u32,void*) const {}

// output: JSON
static char gOut[16384];static u32 gLen=0;
static void Text(const char* a) {while(*a&&gLen<sizeof(gOut)-1) gOut[gLen++]=*a++;gOut[gLen]=0;}
static void Num(const char* aName,u32 aValue)
{
  char b[12];int n=11;b[n]=0;do {b[--n]='0'+aValue%10;aValue/=10;} while(aValue);
  if('{'!=gOut[gLen-1]) Text(",");
  Text("\"");Text(aName);Text("\":");Text(b+n);
}

static bool InGame(u32 a) {const u32 s=__NDSHeader->arm9destination;return a>=s&&a<s+__NDSHeader->arm9binarySize;}

// Command 0xd6 "is the card ready": the game sends it only if bit 29 of the card id is set, as on Ace3DS+
static u32 AsksReady(u32 aStart,u32 aEnd)
{
  for(u32 a=aStart;a<aEnd;a+=4)
  {
    const u32 v=*(u32*)a;
    if((v&0xffff0fff)==0xe3a000d6) //mov rX, #0xd6
    {
      for(u32 b=a-64;b<a+64;b+=4) if((*(u32*)b&0xfff0ffff)==0xe3100202) return a; //tst rX, #0x20000000
    }
  }
  for(u32 a=aStart;a<aEnd;a+=2)
  {
    if((*(u16*)a&0xf8ff)!=0x20d6) continue; //movs rX, #0xd6
    for(u32 b=a-64;b<a+64;b+=2)
    {
      const u32 v=*(u16*)b;
      if((v&0xf8ff)==0x2002&&((*(u16*)(b+2)&0xffc0)==0x0700||(*(u16*)(b+4)&0xffc0)==0x0700)) return a; //movs rX, #2|lsls rX, #28
    }
  }
  return 0;
}

extern "C" const char* check(u32 aFlags,u32 aCardId)
{
  gLen=0;gMessage=0;
  // the menu checks these
  static char name[]="fat0:/games/game.nds",save[]="fat0:/games/game.nds.sav";
  u32 origin,changed,mask;bool rsa=false;
  vu32* id=(vu32*)0x27ffc00;
  id[0]=id[1]=aCardId;
  Text("{");
  if(!loadFile(name,origin,changed,mask,rsa)) {Text("\"error\":\"file\"}");return gOut;}
  const tNDSHeader& h=*__NDSHeader;
  u32 params[3]={aFlags|PATCH_DMA|PATCH_SD_SAVE|(10<<PATCH_SAVE_SHIFT),0,0}; //512K save
  Num("unit",h.unitCode);
  Num("arm9",h.arm9destination);Num("arm9size",h.arm9binarySize);
  Num("arm7",h.arm7destination);Num("arm7size",h.arm7binarySize);
  Num("encrypted",0x4000==h.arm9romOffset&&swiCRC16(0xffff,(void*)h.arm9destination,0x4000)==h.secureCRC16&&*(u32*)h.arm9destination!=0xe7ffdeff);
  CPatcher* p;
  static u64 memory[(sizeof(CDsPatcher)+sizeof(CDsiPatcher))/8+1];
  u32 entry7;
  if(0==h.unitCode)
  {
    CDsPatcher t(name,save,params,origin,mask);entry7=t.iPatchArm7Entry;t.Patch();memcpy(memory,&t,sizeof(t));
  }
  else if(2==h.unitCode)
  {
    CDsiPatcher t(name,save,params,mask);entry7=t.iPatchArm7Entry;t.Patch();memcpy(memory,&t,sizeof(t));
    Num("layout",t.Type());
  }
  else {Text(",\"error\":\"unit\"}");return gOut;}
  p=(CPatcher*)memory;
  Num("message",gMessage);
  Num("n7",p->iPatchSize[0]);Num("n9",p->CountRepatch9());Num("own9",p->iPatchSize[1]);
  Num("max7",CPatcher::KPatchInfoSize7);Num("max9",CPatcher::KPatchInfoSize9);
  Num("entry7",entry7);Num("end7",p->iPatchArm7Entry);
  Num("dma4",p->iPatchDMA4Entry);Num("dma4end",p->iPatchDMA4Ptr+(p->iUsePatchData?4+p->CountRepatch9()*8:0));Num("dma4size",dma4_bin_size);
  Num("data9",p->iUsePatchData);
  Num("list",p->iRtsPatches);
  Num("cheats",p->iRtsCheats);Num("cheatsEnd",p->iRtsCheatsEnd);
  Num("hookISR",p->iVBlank);Num("hookId",p->iSoftResetHandler);Num("hookReset",p->iSoftResetHook);
  const u32 at=p->iRtsHook?*p->iRtsHook:0;
  Num("hook",(u32)p->iRtsHook);
  Num("states",at==CPatcher::KMemRts||at==CPatcher::KMemRtsLow||at==CPatcher::KMemRtsITCM?at:0);
  Num("itcm",p->EndITCM());
  Num("statesSize",rts_stub_bin_size);
  Num("save",p->iSDSaveStart);
  Num("id",id[0]);
  const u32 end=h.arm9destination+(p->UncompressedSize()?p->UncompressedSize():h.arm9binarySize);
  Num("arm9end",end);
  Num("ready",AsksReady(h.arm9destination,end));
  // which reads of the card were found
  u32 reads=0;
  for(u32 ii=0;ii<p->iPatchSize[1];++ii)
  {
    const u32 v=p->iPatchData9[ii].iValue;
    if(v>=p->iPatchDMA4Entry&&v<p->iPatchDMA4Entry+dma4_bin_size) ++reads;
  }
  Num("reads",reads);
  Text("}");
  return gOut;
}
