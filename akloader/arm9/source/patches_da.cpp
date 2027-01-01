/*
    patches_da.cpp
    Copyright (C) 2008 somebody
    Copyright (C) 2009 yellow wood goblin

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "patches.h"
#include "wordfilter.h"
#if defined(_STORAGE_rpg)
#include <iorpg.h>
#elif defined(_STORAGE_r4)
#include <ior4.h>
#elif defined(_STORAGE_ak2i)
#include <ioak2i.h>
#elif defined(_STORAGE_r4idsn)
#include <ior4idsn.h>
#endif
#include <string.h>
#include "dma4_bin.h"
#if defined(_STORAGE_ace3dsp)
#include "acemaps.h"
#endif
#include "sw_cw_ja_bin.h"
#if defined(_STORAGE_ncard)
#include "ncard_dual_bin.h"
#include "dbgtool.h"
#endif

// how the game reads the card: 0xa1000000|high|low. High and low are operands of arm instruction "orr"
#if defined(_STORAGE_dstt)
enum {KGameRomCtrl=0xa1180000,KOrrHigh=0x818,KOrrLow=0}; //data is not encrypted
#elif defined(_STORAGE_dspico)
enum {KGameRomCtrl=0xa1446000,KOrrHigh=0x844,KOrrLow=0xa06};
#elif defined(CARD_PLAIN)
enum {KGameRomCtrl=0xa1184000,KOrrHigh=0x818,KOrrLow=0xa04}; //r4-dsl.net: the same, not encrypted
#elif defined(_STORAGE_r4ds)
// the time of the menu before the data, 0x18: with 1 the hardware A of R4 SDHC is too late with its data, and games stay white
enum {KGameRomCtrl=0xa1586000,KOrrHigh=0x858,KOrrLow=0xa06};
#else
enum {KGameRomCtrl=0xa1416000,KOrrHigh=0x841,KOrrLow=0xa06};
#endif

#if defined(_STORAGE_ezp)
// EZ-Flash Parallel: one request for up to 4 sectors, see patches/include/ezp/multi.s. There are only a few kinds of code for the
// reads in all versions of the sdk. A game with other code reads one sector each time, as on the other cards
enum TMulti {EMultiCpu,EMultiDma,EMultiCpuTwl,EMultiDmaTwl,EMultiCpuThumb,EMultiDmaThumb};
static struct {u32 iCall;TMulti iType;u32 iAfter,iOriginal,iStart;u8 iBase,iOffset,iTarget;} multiCalls[3]; //iBase, iTarget: registers
static u32 multiCount;

static u32 MultiStart(void)
{
  const u32* ii=(const u32*)dma4_bin;
  while(0xEFC0DEE1!=*ii) ++ii;
  return (u32)ii-(u32)dma4_bin;
}

// The start code of a game moves parts of the program: itcm, dtcm, and in some games (Animal Crossing) more of main memory.
// Jumps need the address where the code is later. From the table of its start code, see EndITCM
static u32 RunAddress(u32 anAddress,u32 aStart,u32 anEnd)
{
  for(const u32* ii=(const u32*)(aStart+7*4);ii<(const u32*)(anEnd-4);++ii)
  {
    if(ii[0]!=0xdec00621||ii[1]!=0x2106c0de) continue;
    if(ii[-7]<aStart||ii[-6]>anEnd||ii[-7]>ii[-6]) break;
    const u32 words=((ii[-1]>>24)>=5)?4:3;
    u32 from=ii[-5];
    for(const u32* jj=(const u32*)ii[-7];jj+words<=(const u32*)ii[-6];jj+=words)
    {
      if(anAddress>=from&&anAddress<from+jj[1]) return anAddress-from+jj[0];
      from+=jj[1];
    }
    break;
  }
  return anAddress;
}

static u32 ArmTarget(u32 anAddress)
{
  return anAddress+8+(s32(*(u32*)anAddress<<8)>>6);
}

static bool IsThumbBL(u32 anAddress)
{
  return (*(u16*)anAddress&0xf800)==0xf000&&(*(u16*)(anAddress+2)&0xf800)==0xf800;
}

static u32 ThumbTarget(u32 anAddress)
{
  return anAddress+4+(s32(*(u16*)anAddress<<21)>>9)+((*(u16*)(anAddress+2)&0x7ff)<<1);
}

u32 CPatcher::FindMulti(void)
{
  const u32 start=__NDSHeader->arm9destination,end=start+UncompressedSize();
  u32 cpu=0;
  multiCount=0;
  // the loop for the processor, and the function it calls for each sector. Each kind of code has a word which is rare
  static const TWordMask cpuWords[]={{0xe38004b7,0xffffffff},{0xe0096000,0xffffffff},{0x07802002,0xffffffff},{0x20020000,0xffff0000}};
  const CWordFilter cpuFilter(cpuWords,sizeof(cpuWords)/sizeof(cpuWords[0]));
  const u32* const last=(const u32*)(end-4);
  for(const u32* word=cpuFilter.Find((const u32*)start,last);word<last&&!cpu;word=cpuFilter.Find(word+1,last))
  {
    u32 ii=(u32)word; //address of the call
    if(0xe38004b7==*word) ii+=8;
    else if(0xe0096000==*word) ii+=68;
    else if(0x07802002==*word) ii-=4;
    else if(0x2002==(*word>>16)) ii-=2;
    else continue;
    if(ii<start+32||ii+128>=end) continue;
    const u32* code=(const u32*)ii;
    if(!(ii&3)&&(code[0]>>24)==0xeb)
    {
      //lsr r0, rX, #8|orr r0, r0, #0xb7000000|lsl r1, rX, #24|bl xxx
      if((code[-3]&0xfffffff0)==0xe1a00420&&code[-2]==0xe38004b7&&(code[-1]&0xfffffff0)==0xe1a01c00)
      {
        for(u32 jj=12;jj<20;++jj)
        {
          //bne xxx|ldr r0, [rB, #target]|cmp rT, r0
          if((code[jj]&0xffffff00)!=0x1affff00||(code[jj+1]&0xfff0f000)!=0xe5900000||(code[jj+2]&0xfff0ffff)!=0xe1500000) continue;
          const u32 offset=(code[jj+1]&0xfff)-4,base=(code[jj+1]>>16)&15;
          if(offset>0x80) break;
          // the code before it reads the same numbers
          if((code[-6]&0xffff0fff)!=(0xe5900000|(base<<16)|(offset+8))&&(code[-8]&0xffff0fff)!=(0xe5900000|(base<<16)|(offset+8))) break;
          cpu=ArmTarget(ii);
          multiCalls[0]={ii,EMultiCpu,ii+jj*4+4,cpu,0,u8(base),u8(offset),u8((code[jj+2]>>16)&15)};
          break;
        }
      }
      //mov r0, r6|bl xxx|mov r3, #0 ... bne xxx ... add r10, r10, r7|add r9, r9, r7|sub r8, r8, r7|cmp r8, #0
      else if(code[-1]==0xe1a00006&&code[1]==0xe3a03000&&code[10]==0x1afffff6&&code[-18]==0xe2600000&&code[-17]==0xe0096000
        &&code[23]==0xe08aa007&&code[24]==0xe0899007&&code[25]==0xe0488007&&code[26]==0xe3580000)
      {
        cpu=ArmTarget(ii);
        multiCalls[0]={ii,EMultiCpuTwl,ii+44,cpu,0,0,0,0};
      }
    }
    if(cpu) continue;
    //ldr r0, [sp, #8]|bl xxx|mov r0, #2|lsl r0, r0, #30 ... bne xxx ... ldr r0, [sp]|sub r5, r5, r7|add r0, r0, r7
    const u16* thumb=(const u16*)ii;
    if(thumb[-1]!=0x9802||thumb[2]!=0x2002||thumb[3]!=0x0780||!IsThumbBL(ii)) continue;
    if(thumb[21]!=0xd1ef||thumb[40]!=0x9800||thumb[41]!=0x1bed||thumb[42]!=0x19c0||thumb[43]!=0x9000) continue;
    cpu=ThumbTarget(ii);
    multiCalls[0]={ii,EMultiCpuThumb,ii+44,cpu,0,0,0,0};
  }
  if(!cpu) return 0;
  multiCount=1;
  // the same function is called before each transfer with dma
  const TMulti type=multiCalls[0].iType;
  static const TWordMask dmaCalls[]={{0xe1a00421,0xffffffff}},dmaCallsTwl[]={{0xe590000c,0xfff0ffff}},dmaCallsThumb[]={{0xf00068c0,0xf800ffc7},{0x68c00000,0xffc70000}};
  const CWordFilter dmaFilter((EMultiCpuThumb==type)?dmaCallsThumb:(EMultiCpuTwl==type)?dmaCallsTwl:dmaCalls,(EMultiCpuThumb==type)?2:1);
  for(const u32* word=dmaFilter.Find((const u32*)start,last);word<last&&multiCount<3;word=dmaFilter.Find(word+1,last))
  {
    u32 ii=(u32)word+4; //address of the call
    if(EMultiCpuThumb==type) {if(0xf00068c0==(*word&0xf800ffc7)) ii-=2;}
    else if(EMultiCpu==type) ii+=8;
    if(ii<start+32||ii+32>=end) continue;
    if(EMultiCpuThumb==type)
    {
      //ldr r0, [rB, #12]|bl xxx|pop
      const u16* thumb=(const u16*)ii;
      if(!IsThumbBL(ii)||ThumbTarget(ii)!=cpu||(thumb[-1]&0xffc7)!=0x68c0||(thumb[2]&0xff00)!=0xbd00) continue;
      multiCalls[multiCount++]={ii,EMultiDmaThumb,0,cpu,0,u8((thumb[-1]>>3)&7),12,0};
      continue;
    }
    const u32* code=(const u32*)ii;
    if((code[0]>>24)!=0xeb||ArmTarget(ii)!=cpu) continue;
    if(EMultiCpuTwl==type)
    {
      if((code[-1]&0xfff0ffff)!=0xe590000c||(code[1]&0xffff0000)!=0xe8bd0000) continue;
      multiCalls[multiCount++]={ii,EMultiDmaTwl,0,cpu,0,u8((code[-1]>>16)&15),12,0};
    }
    else
    {
      //ldr r1, [rB, #offset]|lsr r0, r1, #8|orr r0, r0, #0xb7000000|lsl r1, r1, #24|bl xxx ... str rX, [rY]|pop
      if((code[-4]&0xfff0ffff)!=(0xe5901000|multiCalls[0].iOffset)||code[-3]!=0xe1a00421) continue;
      for(u32 jj=2;jj<6;++jj)
      {
        if((code[jj]&0xfff00fff)!=0xe5800000||(code[jj+1]&0xffff0000)!=0xe8bd0000) continue;
        multiCalls[multiCount++]={ii,EMultiDma,0,cpu,ii+jj*4,u8((code[-4]>>16)&15),multiCalls[0].iOffset,0};
        break;
      }
    }
  }
  return multiCount;
}

// Makes the code between the game and multi.s. r0-r3, r12 and lr are free there, as in every function which the game calls
void CPatcher::PatchMulti(u32 aTable)
{
  enum {EFunc2,ECount,ERead,ECountDma,EReadDma,ECode};
  const u32* table=(const u32*)aTable;
  u32* code=(u32*)(aTable+table[ECode]);
  const u32* end=(const u32*)(iPatchDMA4Entry+dma4_bin_size);
#define MULTI_CALL(a) *code=GenerateArmBL((u32)code,aTable+table[a],true),++code
#define MULTI_JUMP(a) *code++=0xe51ff004,*code++=(a) //ldr pc, [pc, #-4]
  const u32 start=__NDSHeader->arm9destination,move=RunAddress(multiCalls[0].iCall,start,start+UncompressedSize())-multiCalls[0].iCall;
  for(u32 ii=0;ii<multiCount;++ii)
  {
    const u32 call=multiCalls[ii].iCall+move;
    const u32 base=multiCalls[ii].iBase<<16,offset=multiCalls[ii].iOffset,target=multiCalls[ii].iTarget,entry=(u32)code;
    const bool thumb=multiCalls[ii].iType>=EMultiCpuThumb;
    u32* branch=NULL;
    if(code+30>end) return;
    if(thumb&&!GenerateThumbBL(call,entry)) return; //too far away
    switch(multiCalls[ii].iType)
    {
      case EMultiCpu:
        *code++=0xe5902000|base|(offset+4);       //ldr r2, [rB, #offset+4]
        *code++=0xe1520000|target;            //cmp r2, rT
        branch=code++;                        //bne original
        *code++=0xe5900000|base|offset;       //ldr r0, [rB, #offset]
        *code++=0xe5902000|base|(offset+8);       //ldr r2, [rB, #offset+8]
        MULTI_CALL(ECount);
        *code++=0xe1a01000|target;            //mov r1, rT
        *code++=0xe2432001;                   //sub r2, r3, #1
        *code++=0xe0800482|(target<<16)|(target<<12); //add rT, rT, r2, lsl #9
        break;
      case EMultiCpuTwl:
        *code++=0xe155000a;                   //cmp r5, r10
        branch=code++;                        //bne original
        *code++=0xe1a00009;                   //mov r0, r9
        *code++=0xe1a02008;                   //mov r2, r8
        MULTI_CALL(ECount);
        *code++=0xe1a07483;                   //mov r7, r3, lsl #9
        *code++=0xe1a01005;                   //mov r1, r5
        break;
      case EMultiCpuThumb:
        *code++=0xe59d2000;                   //ldr r2, [sp]
        *code++=0xe1540002;                   //cmp r4, r2
        branch=code++;                        //bne original
        *code++=0xe59d0004;                   //ldr r0, [sp, #4]
        *code++=0xe1a02005;                   //mov r2, r5
        MULTI_CALL(ECount);
        *code++=0xe1a07483;                   //mov r7, r3, lsl #9
        *code++=0xe1a01004;                   //mov r1, r4
        break;
      default:
        *code++=0xe52de004;                   //push {lr}
        *code++=0xe5900000|base|offset;       //ldr r0, [rB, #offset]
        *code++=0xe5902000|base|(offset+8);       //ldr r2, [rB, #offset+8]
        MULTI_CALL(ECountDma);
        *code++=(EMultiDma==multiCalls[ii].iType)?0xe3a01000:(0xe5901000|base|(offset+4)); //mov r1, #0 or ldr r1, [rB, #offset+4]
        *code++=0xe2432001;                   //sub r2, r3, #1
        break;
    }
    if(!branch||EMultiCpu==multiCalls[ii].iType)
    {
      // the numbers of the game are those of the last sector then
      for(u32 jj=0;jj<12;jj+=4)
      {
        *code++=0xe590c000|base|(offset+jj);  //ldr r12, [rB, #offset]
        *code++=(8==jj)?0xe04cc482:0xe08cc482; //add or sub r12, r12, r2, lsl #9
        *code++=0xe580c000|base|(offset+jj);  //str r12, [rB, #offset]
      }
    }
    if(branch)
    {
      MULTI_CALL(ERead);
      MULTI_JUMP((multiCalls[ii].iAfter+move)|(thumb?1:0));
      *branch=0x1a000000|(((u32)code-(u32)branch-8)>>2);
      MULTI_JUMP((multiCalls[ii].iOriginal+move)|(thumb?1:0));
    }
    else
    {
      MULTI_CALL(EReadDma);
      *code++=0xe49df004;                     //pop {pc}
    }
    if(multiCalls[ii].iStart) PatchMem(KArm9,s32(multiCalls[ii].iStart),0xe1a00000); //the transfer has been started
    if(thumb)
    {
      const u32 blx=GenerateThumbBL(call,entry+(call&2)); //it counts from a multiple of 4
      PatchMem(KArm9,-s32(multiCalls[ii].iCall),blx&0xffff);
      PatchMem(KArm9,-s32(multiCalls[ii].iCall+2),(blx>>16)&0xeffe);
    }
    else PatchMem(KArm9,s32(multiCalls[ii].iCall),GenerateArmBL(call,entry,true));
  }
#undef MULTI_CALL
#undef MULTI_JUMP
}
#endif

void CPatcher::InitDMA4(void)
{
  u32 clusterSize,clusterShift=0,sdhc=isSDHC()?0:9,clusterMask;
  ELM_ClusterSizeFromDisk(ioSD(),&clusterSize);
  clusterMask=(clusterSize>>9)-1;
  while(clusterSize>512)
  {
    clusterSize>>=1;
    clusterShift++;
  }
#if defined(_STORAGE_ezp)
  NeedUncompressed();
  const u32 multi=FindMulti(),dma4_bin_size=multi?::dma4_bin_size:MultiStart(); //the last part only if it can be used
#endif
  memcpy((void*)iPatchDMA4Entry,dma4_bin,dma4_bin_size);
  iPatchDMA4Ptr=iPatchDMA4Entry+dma4_bin_size;
#if defined(_STORAGE_ace3dsp)
  gAceMap.Build(FileName(),CAceMap::KPairs,CAceMap::EContinue);
  gAceMap.Apply((u32*)iPatchDMA4Entry,(u32*)iPatchDMA4Ptr);
#endif
  NeedUncompressed();
  for(u32* ii=(u32*)iPatchDMA4Entry;ii<(u32*)(iPatchDMA4Entry+dma4_bin_size);ii++)
  {
    if(0xEFC0DEF2==*ii)
    {
      iDmaFuncs.iFunc2=ii+1;
    }
    else if(0xEFC0DEF3==*ii)
    {
      iDmaFuncs.iFunc3=ii+1;
    }
    else if(0xEFC0DEF4==*ii)
    {
      iDmaFuncs.iFunc4=ii+1;
    }
    else if(0xEFC0DEF6==*ii)
    {
      iDmaFuncs.iFunc6=ii+1;
    }
    else if(0xEFC0DEC1==*ii)
    {
      if(*ii==*(ii+1))
      {
        *ii=FixedAddr();
        *(ii+1)=FixedData();
      }
    }
    else if(0xEFC0DEC2==*ii)
    {
      *ii=iSizeMask;
    }
    else if(0xEFC0DEC3==*ii)
    {
      *ii=0xffffffff;
      iDmaFuncs.iLastAddr=ii;
    }
    else if(0xEFC0DE91==*ii)
    {
      *ii=sdhc;
    }
    else if(0xEFC0DE92==*ii)
    {
      *ii=clusterShift;
    }
    else if(0xEFC0DE93==*ii)
    {
      *ii=clusterMask;
    }
    else if(0xEFC0DE94==*ii)
    {
      *ii=ioSize()-1;
    }
    else if(0xEFC0DE95==*ii)
    {
      *ii=0xfc2;
      iDmaFuncs.iCardId=ii;
    }
  }
#if defined(_STORAGE_ezp)
  if(multi) PatchMulti(iPatchDMA4Entry+MultiStart()+4);
#endif
  iDmaFuncs.iFunc5=PatchRepatch9();
}

// The function returns the id from memory, and the driver starts a new read: games ask for the id after each one. Without the
// flag the driver puts the next part 512 bytes too far when it goes to the same place, see SetupDma in dma4.s
#if defined(_STORAGE_r4)
#define CardIdAddress() 0x027ffc00
#else
#define CardIdAddress() ((u32)iDmaFuncs.iCardId)
#endif
void CPatcher::PatchCardId(s32 aMemory)
{
#if defined(_STORAGE_r4) || defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn)
  PatchMem(KArm9,aMemory,0xe59f0014);    //ldr r0, flag
  PatchMem(KArm9,aMemory+4,0xe3e01000);  //mov r1, #0xffffffff
  PatchMem(KArm9,aMemory+8,0xe5801000);  //str r1, [r0]
  PatchMem(KArm9,aMemory+12,0xe59f0004); //ldr r0, address
  PatchMem(KArm9,aMemory+16,0xe5900000); //ldr r0, [r0]
  PatchMem(KArm9,aMemory+20,0xe12fff1e); //bx lr
  PatchMem(KArm9,aMemory+24,CardIdAddress()); //address: .word xxx
  PatchMem(KArm9,aMemory+28,(u32)iDmaFuncs.iLastAddr); //flag: .word xxx
#endif
}

#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn) || defined(_STORAGE_ace3dsp)
void CPatcher::PatchCardIdThumb(s32 aMemory)
{
  PatchMem(KArm9,aMemory,0x21004804);    //ldr r0, flag|mov r1, #0
  PatchMem(KArm9,aMemory+4,0x60013901);  //sub r1, #1|str r1, [r0]
  PatchMem(KArm9,aMemory+8,0x68004801);  //ldr r0, address|ldr r0, [r0]
  PatchMem(KArm9,aMemory+12,0x46c04770); //bx lr|nop
  PatchMem(KArm9,aMemory+16,CardIdAddress()); //address: .word xxx
  PatchMem(KArm9,aMemory+20,(u32)iDmaFuncs.iLastAddr); //flag: .word xxx
}
#endif

// Games up to SDK 4 decide for each read if they use DMA. With this they never do, and read with the processor.
// Newer ones do not have this place, the menu does not offer it there
static void DmaOff(u32* aStart,u32* aEnd)
{
  for(u32* ii=aStart+8;ii<aEnd-1;++ii)
  {
    if((ii[0]&0xfff00fff)!=0xe3c00407||(ii[1]&0xfff00fff)!=0xe38004a1) continue; //bic rX, #0x7000000|orr rX, #0xa1000000
    for(s32 jj=-1;jj>=-8;--jj)
    {
      if((ii[jj]&0xffff0fff)==0x13a00001) //movne rY, #1
      {
        ii[jj]=0xe3a00000|(ii[jj]&0xf000); //mov rY, #0
        break;
      }
    }
  }
}

// First words of all places below: a new one has to be added here too
static const TWordMask dmaWords[]=
{
  {0x06002001,0xffffffff},{0x0a0ab4f0,0xffffffff},{0x0e2b431d,0xffffffff},{0x202eb508,0xffffffff},
  {0x20b8b508,0xffffffff},{0x2202b418,0xffffffff},{0x40014800,0xffffff00},{0x40014804,0xffffffff},
  {0x431d061b,0xffffffff},{0x48006e01,0xff00ffff},{0x48056801,0xffffffff},{0x72cb7288,0xffffffff},
  {0xb081b410,0xffffffff},{0xb081b500,0xffffffff},{0xe1810000,0xffffffff},{0xe1a01425,0xffffffff},
  {0xe3a01000,0xffffffff},{0xe5900000,0xffffffff},{0xe5900060,0xffffffff},{0xe5911000,0xffffffff},
  {0xe59f3050,0xffffffff},{0xe59f3070,0xffffffff},{0xe5c7500c,0xffffffff},{0xe5c8e000,0xffffffff},
  {0xe89b07ff,0xffffffff},{0xe92d4000,0xffffffff},{0xe92d4008,0xffffffff},{0xe92d4010,0xffffffff},
  {0xe92d4038,0xffffffff},{0xee060f12,0xffffffff},
};

void CDsPatcher::PatchDMA4(void)
{
  InitDMA4();
  if(IsNoDMA()) DmaOff((u32*)__NDSHeader->arm9destination,(u32*)(__NDSHeader->arm9destination+UncompressedSize()));
  const CWordFilter filter(dmaWords,sizeof(dmaWords)/sizeof(dmaWords[0]));
  const u32* const end=(const u32*)(__NDSHeader->arm9destination+UncompressedSize());
  for(u32* ii=(u32*)filter.Find((const u32*)__NDSHeader->arm9destination,end);ii<end;ii=(u32*)filter.Find(ii+1,end))
  {
    //12 0F 06 EE 1E FF 2F E1
    if(*ii==0xee060f12) //mcr p15, 0, r0, c6, c2
    {
      if(*(ii+1)==0xe12fff1e) //bx lr
      {
        PatchMPU2(s32(ii));
      }
    }
    //70 30 9F E5 00 20 93 E5 02 21 12 E2 FC FF FF 1A
    else if(*ii==0xe59f3070) //ldr r3, =0x40001a4
    {
      if(*(ii+1)==0xe5932000&&*(ii+2)==0xe2122102&&*(ii+3)==0x1afffffc) //xxx: ldr r2, [r3]|ands r2, r2, #0x80000000|bne xxx
      {
        PatchMem(KArm9,s32(ii),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
    }
    //50 30 9F E5 00 20 93 E5 02 01 12 E3 FC FF FF 1A
    else if(*ii==0xe59f3050) //ldr r3, =0x40001a4
    {
      if(*(ii+1)==0xe5932000&&*(ii+2)==0xe3120102&&*(ii+3)==0x1afffffc) //xxx: ldr r2, [r3]|tst r2, #0x80000000|bne xxx
      {
        PatchMem(KArm9,s32(ii),0xe51ff004);//ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
    }
    else if(GameCodeAll()==0x445041) //Pokemon Dash
    {
      //25 14 A0 E1 B7 C4 81 E3 05 5C A0 E1
      if(*ii==0xe1a01425&&*(ii+1)==0xe381c4b7&&*(ii+2)==0xe1a05c05&&*(ii+28)==0xe5c25000) //mov r1, r5,lsr#8|orr r12, r1, #0xb7000000|mov r5, r5, lsl#24|strb r5, [r2]
      {
        PatchMem(KArm9,s32(ii+1),0xe1a05000); //mov r5, r0
        PatchMem(KArm9,s32(ii+2),0xe1a00001); //mov r0, r1
        PatchMem(KArm9,s32(ii+3),0xe28fe004); //adr lr, [pc, #4]
        PatchMem(KArm9,s32(ii+4),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+5),(u32)iDmaFuncs.iFunc2);
        PatchMem(KArm9,s32(ii+6),0xe1a00005); //mov r0, r5
        PatchMem(KArm9,s32(ii+7),0xe28ff048); //adr pc, xxx
        PatchMem(KArm9,s32(ii+28),0xe1a00000); //nop
      }
    }
    //00 E0 C8 E5 7C 80 9F E5 00 E0 C8 E5
    else if(*ii==0xe5c8e000) //strb lr, [r8]
    {
      if(*(ii+1)==0xe59f807c&&*(ii+2)==0xe5c8e000) //ldr r8, =xxx|strb lr, [r8]
      {
        PatchMem(KArm9,s32(ii),0xe28fe004);//adr lr, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc4);
      }
    }
    //0C 50 C7 E5 0D 50 C7 E5 0E 50 C7 E5 03 30 87 E5
    else if(*ii==0xe5c7500c) //strb r5, [r7,#0xc]
    {
      if(*(ii+1)==0xe5c7500d&&*(ii+2)==0xe5c7500e&&*(ii+3)==0xe5873003) //strb r5, [r7,#0xd]|strb r5, [r7,#0xe]|str r3, [r7,#3]
      {
        PatchMem(KArm9,s32(ii),0xe28f5004);//adr r5, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc3);
      }
    }
    //FF 07 9B E8 00 B0 A0 E3 1C FF 2F E1
    else if(*ii==0xe89b07ff) //ldmia r11, {r0-r10}
    {
      if(*(ii+1)==0xe3a0b000&&*(ii+2)==0xe12fff1c) //mov r11, #0|bx r12
      {
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc5);
        iUsePatchData=true;
      }
    }
    else if(*ii==0xe5900000) //ldr r0, [r0]
    {
      //00 00 90 E5 60 00 90 E5 07 04 C0 E3 A1 04 80 E3 04 00 8A E5
      //latency 1
      if(*(ii+1)==0xe5900060&&*(ii+2)==0xe3c00407&&*(ii+3)==0xe38004a1&&*(ii+4)==0xe58a0004) //ldr r0, [r0,#0x60]|bic r0, r0, #0x7000000|orr r0, r0, #0xa1000000|str r0, [r10,#4]
      {
        PatchMem(KArm9,s32(ii+1),0xe3a004a1); //mov r0, #0xa1000000
        PatchMem(KArm9,s32(ii+2),0xe3800000|KOrrHigh); //orr r0, #0x00410000
        PatchMem(KArm9,s32(ii+3),0xe3800000|KOrrLow); //orr r0, #0x00006000
      }
      //00 00 90 E5 07 04 C0 E3 A1 04 80 E3 04 00 8A E5
      //latency 3
      else if(*(ii+1)==0xe3c00407&&*(ii+2)==0xe38004a1&&*(ii+3)==0xe58a0004) //bic r0, r0, #0x7000000|orr r0, r0, #0xa1000000|str r0, [r10,#4]
      {
        PatchMem(KArm9,s32(ii+0),0xe3a004a1); //mov r0, #0xa1000000
        PatchMem(KArm9,s32(ii+1),0xe3800000|KOrrHigh); //orr r0, #0x00410000
        PatchMem(KArm9,s32(ii+2),0xe3800000|KOrrLow); //orr r0, #0x00006000
      }
      //00 00 90 E5 00 00 54 13 07 04 C0 E3 01 50 A0 13 A1 04 80 E3
      //latency 9
      else if(((*(ii+1))&0xfff0ffff)==0x13500000&&*(ii+2)==0xe3c00407&&((*(ii+3))&0xffff0fff)==0x13a00001&&*(ii+4)==0xe38004a1) //cmpne r4, #0|bic r0, r0, #0x7000000|movne r5, #1|orr r0, r0, #0xa1000000
      {
        PatchMem(KArm9,s32(ii+0),0xe3a004a1); //mov r0, #0xa1000000
        PatchMem(KArm9,s32(ii+2),0xe3800000|KOrrHigh); //orr r0, #0x00410000
        PatchMem(KArm9,s32(ii+4),0xe3800000|KOrrLow); //orr r0, #0x00006000
      }
    }
    else if(((*ii)&0xff00ffff)==0x48006e01) //ldr r1, [r0,#0x60]|ldr r0, =0xf8ffffff
    {
      //01 6E 20 48 01 40 A1 20 00 06 01 43 00 98 41 60
      //latency 2
      if(*(ii+1)==0x20a14001&&*(ii+2)==0x43010600&&*(ii+3)==0x60419800) //ands r1, r0|movs r0, #0xa1|lsls r0, r0, #0x18|orrs r1, r0|ldr r0, [sp]|str r1, [r0,#4]
      {
        //Infinite Space
        if(0x00433643!=GameCodeAll())
        {
          PatchMem(KArm9,s32(ii+1),0xe0014900); //ldr r1, data|b xxx
          PatchMem(KArm9,s32(ii+2),KGameRomCtrl); //data: .word 0xa1416000|xxx:
        }
      }
      //01 6E 21 48 01 40 21 48 01 43 00 98
      //latency 11
      else if(((*(ii+1))&0xff00ffff)==0x48004001&&*(ii+2)==0x98004301) //ands r1, r0|ldr r0, =0xa1000000|orrs r1, r0|ldr r0, [sp]
      {
        PatchMem(KArm9,s32(ii+0),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+1),KGameRomCtrl); //data: .word 0xa1416000|xxx:
        PatchMem(KArm9,s32(ii+2),0x980046c0);
      }
    }
    //60 00 90 E5 01 60 A0 13 07 04 C0 E3 A1 04 80 E3 00 00 56 E3 04 00 8B E5
    //latency 4
    else if(*ii==0xe5900060) //ldr r0, [r0,#0x60]
    {
      if(((*(ii+1))&0xffff0fff)==0x13a00001&&*(ii+2)==0xe3c00407&&*(ii+3)==0xe38004a1&&((*(ii+4))&0xfff0ffff)==0xe3500000&&((*(ii+5))&0xfff0ffff)==0xe5800004&&0x4c4f43!=GameCodeAll()) //movne rX, #1|bic r0, r0, #0x7000000|orr r0, r0, #0xa1000000|cmp rX, #0|str r0, [rY,#4]
      {
        PatchMem(KArm9,s32(ii+0),0xe3a004a1); //mov r0, #0xa1000000
        PatchMem(KArm9,s32(ii+2),0xe3800000|KOrrHigh); //orr r0, #0x00410000
        PatchMem(KArm9,s32(ii+3),0xe3800000|KOrrLow); //orr r0, #0x00006000
      }
    }
    //00 10 91 E5 07 14 C1 E3 A1 14 81 E3 00 10 80 E5
    //latency 5
    else if(*ii==0xe5911000) //ldr r1, [r1]
    {
      if(*(ii+1)==0xe3c11407&&*(ii+2)==0xe38114a1&&*(ii+3)==0xe5801000&&0x4e3342!=GameCodeAll()) //bic r1, r1, #0x7000000|orr r1, r1, #0xa1000000|str r1, [r0]
      {
        PatchMem(KArm9,s32(ii+0),0xe3a014a1); //mov r1, #0xa1000000
        PatchMem(KArm9,s32(ii+1),0xe3811000|KOrrHigh); //orr r1, #0x00410000
        PatchMem(KArm9,s32(ii+2),0xe3811000|KOrrLow); //orr r1, #0x00006000
      }
    }
    //04 48 01 40 A1 20 00 06 01 43 03 48
    //latency 6
    else if(*ii==0x40014804) //ldr r0, =0xf8ffffff|ands r1, r0
    {
      if(*(ii+1)==0x060020a1&&*(ii+2)==0x48034301) //movs r0, #0xa1|lsls r0, r0, #0x18|orrs r1, r0|ldr r0, =0x40001a4
      {
        PatchMem(KArm9,s32(ii+0),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+1),KGameRomCtrl); //data: .word 0xa1416000|xxx:
        PatchMem(KArm9,s32(ii+2),0x480346c0);
      }
    }
    //01 68 05 48 01 40 A1 20 00 06 01 43
    //latency 7
    //World of Zoo (Europe) (En,Fr,De,Es,It,Nl,Sv,Da)
    else if(*ii==0x48056801) //ldr r1, [r0]|ldr r0, =0xf8ffffff
    {
      if(*(ii+1)==0x20a14001&&*(ii+2)==0x43010600) //ands r1, r0|movs r0, #0xa1|lsls r0, r0, #0x18|orrs r1, r0
      {
        PatchMem(KArm9,s32(ii+1),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+2),KGameRomCtrl); //data: .word 0xa1416000|xxx:
      }
    }
    else if(((*ii)&0xffffff00)==0x40014800) //ldr r0, =0xf8ffffff|ands r1, r0
    {
      //1C 48 01 40 1C 48 01 43 00 98 41 60
      //latency 8
      if(((*(ii+1))&0xffffff00)==0x43014800&&*(ii+2)==0x60419800) //ldr r0, =0xa1000000|orrs r1, r0|ldr r0, [sp]|str r1, [r0,#4]
      {
        PatchMem(KArm9,s32(ii+0),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+1),KGameRomCtrl); //data: .word 0xa1416000|xxx:
      }
      //1F 48 01 40 A1 20 00 06 01 43 00 98
      //latency 12
      //Nacho Libre (USA) || Dead'n'Furious (Europe) (En,Fr,De,Es,It)
      else if(*(ii+1)==0x060020a1&&*(ii+2)==0x98004301) //movs r0, #0xa1|lsls r0, r0, #0x18|orrs r1, r0|ldr r0, [sp]
      {
        PatchMem(KArm9,s32(ii+0),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+1),KGameRomCtrl); //data: .word 0xa1416000|xxx:
        PatchMem(KArm9,s32(ii+2),0x980046c0);
      }
    }
    //01 20 00 06 0a 1c 02 43 c1 01 11 43 40 01 01 43
    //latency 10
    //Think - Training fuer den Kopf - Kids (Europe) (En,De) || Tropix (USA)
    else if(*ii==0x06002001) //mov r0, #1|lsl r0, #0x18
    {
      if(*(ii+1)==0x43021c0a&&*(ii+2)==0x431101c1&&*(ii+3)==0x43010140) //mov r2,r1|orr r2, r0|lsl r1, r0, #7|orr r1, r2|lsl r0, #5|orr r1, r0
      {
        PatchMem(KArm9,s32(ii+2),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+3),KGameRomCtrl); //data: .word 0xa1416000|xxx:
      }
    }
    //10 B4 81 B0 10 4B 11 4A
    else if(*ii==0xb081b410) //push {r4}|sub sp, sp, #4
    {
      if(*(ii+1)==0x4a114b10) //ldr r3, =0x40001a4|ldr r2, =0x80000000
      {
        PatchMem(KArm9,s32(ii),0x47104a00); //ldr r2, [pc]|bx r2
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
    }
    //18 B4 02 22 0B 4C 92 07
    else if(*ii==0x2202b418)
    {
      if(*(ii+1)==0x07924c0b) //
      {
        PatchMem(KArm9,s32(ii),0x47104a00); //ldr r2, [pc]|bx r2
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
    }
    else if(GameCode()==0x50394943||GameCode()==0x45585443) //Think - Training fuer den Kopf - Kids (Europe) (En,De) || Tropix (USA)
    {
      //88 72 CB 72 1B 06 18 0C 08 73 18 0A 48 73 8B 73
      if(*ii==0x72cb7288) //strb r0, [r1,#0xa]|strb r3, [r1,#0xb]
      {
        if(*(ii+1)==0x0c18061b&&*(ii+2)==0x0a187308&&*(ii+3)==0x738b7348) //lsl r3, r3, #0x18|lsr r0, r3, #0x10|strb r0, [r1,#0xc]|lsr r0, r3, #8|strb r0, [r1,#0xd]|strb r3, [r1,#0xe]
        {
          PatchMem(KArm9,s32(ii),0x3001A003); //adr r0, back|add r0, #1
          PatchMem(KArm9,s32(ii+1),0x1c184686); //mov lr, r0|mov r0, r3
          PatchMem(KArm9,s32(ii+2),0x47184b00); //ldr r3, call|bx r3
          PatchMem(KArm9,s32(ii+3),(u32)iDmaFuncs.iFunc4);
        }
      }
      //1D 43 2B 0E C3 71 2B 0C 03 72 2B 0A 43 72 13 06
      else if(*ii==0x0e2b431d) //orr r5, r3|lsr r3, r5, #0x18
      {
        if(*(ii+1)==0x0c2b71c3&&*(ii+2)==0x0a2b7203&&*(ii+3)==0x06137243) //strb r3, [r0,#7]|lsr r3, r5, #0x10|strb r3, [r0,#8]|lsr r3, r5, #8|strb r3, [r0,#9]|lsl r3, r2, #0x18
        {
          PatchMem(KArm9,s32(ii),0x3001a004); //adr r0, back|add r0, #1
          PatchMem(KArm9,s32(ii+1),0x1c284686); //mov lr, r0|mov r0, r5
          PatchMem(KArm9,s32(ii+2),0x1c0e4b01); //ldr r3, call|mov r6, r1
          PatchMem(KArm9,s32(ii+3),0x46c04718); //bx r3|nop
          PatchMem(KArm9,s32(ii+4),(u32)iDmaFuncs.iFunc2);
          PatchMem(KArm9,s32(ii+5),0xe0031c31); //mov r1, r6|b exit
        }
      }
      //1B 06 1D 43 2B 0E C3 71 2B 0C 03 72 2B 0A 43 72
      else if(*ii==0x431d061b) //lsl r3, r3, #0x18|orr r5, r3
      {
        if(*(ii+1)==0x71c30e2b&&*(ii+2)==0x72030c2b&&*(ii+3)==0x72430a2b) //lsr r3, r5, #0x18|strb r3, [r0,#7]|lsr r3, r5, #0x10|strb r3, [r0,#8]|lsr r3, r5, #8|strb r3, [r0,#9]
        {
          PatchMem(KArm9,s32(ii),0x3001a004); //adr r0, back|add r0, #1
          PatchMem(KArm9,s32(ii+1),0x1c284686); //mov lr, r0|mov r0, r5
          PatchMem(KArm9,s32(ii+2),0x1c0e4b01); //ldr r3, call|mov r6, r1
          PatchMem(KArm9,s32(ii+3),0x46c04718); //bx r3|nop
          PatchMem(KArm9,s32(ii+4),(u32)iDmaFuncs.iFunc2);
          PatchMem(KArm9,s32(ii+5),0xe0041c31); //mov r1, r6|b exit
        }
      }
    }
    else if(GameCode()==0x4a4d4d41) // Minna no Mahjong DS (Japan) (v1.1)
    {
      if(*ii==0xe92d4010&&*(ii+1)==0xe1a04000&&*(ii+2)==0xe1a0e001&&*(ii+3)==0xe59f0098&&*(ii+4)==0xe5900000&&*(ii+5)==0xe2000102&&*(ii+6)==0xe3500000&&*(ii+7)==0x1afffffa) //stmfd sp!, {r4,lr}|mov r4, r0|mov lr, r1|xxx:ldr r0, =0x40001a4|ldr r0, [r0]|and r0, r0, #0x80000000|cmp r0, #0|bne xxx
      {
        PatchMem(KArm9,s32(ii),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
      else if(*ii==0xe3a01000&&*(ii+1)==0xe59f0090&&*(ii+2)==0xe5c01000) //mov r1, #0|ldr r0, =0x40001af|strb r1, [r0]
      {
        PatchMem(KArm9,s32(ii),0xe28f5004);//adr r5, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc3);
      }
      //latency 13
      //00 00 81 E1 02 01 80 E3 02 02 80 E3
      else if(*ii==0xe1810000&&*(ii+1)==0xe3800102&&*(ii+2)==0xe3800202) //orr r0, r1, r0|orr r0, r0, #0x80000000|orr r0, r0, #0x20000000
      {
        PatchMem(KArm9,s32(ii+0),0xe3a004a1); //mov r0, #0xa1000000
        PatchMem(KArm9,s32(ii+1),0xe3800000|KOrrHigh); //orr r0, #0x00410000
        PatchMem(KArm9,s32(ii+2),0xe3800000|KOrrLow); //orr r0, #0x00006000
      }
    }
    //F0 B4 0A 0A 00 06 16 1C 06 43 02 20
    //twl thumb
    else if(*ii==0x0a0ab4f0)
    {
      if(*(ii+1)==0x1c160600&&*(ii+2)==0x20024306)
      {
        PatchMem(KArm9,s32(ii),0x47104a00); //ldr r2, [pc]|bx r2
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc6);
      }
    }
    //38 40 2D E9 00 0C A0 E1 21 24 80 E1 01 3C A0 E1
    //twl arm
    else if(*ii==0xe92d4038) //stmfd sp!, {r3-r5,lr}
    {
      if(*(ii+1)==0xe1a00c00&&*(ii+2)==0xe1802421&&*(ii+3)==0xe1a03c01) //mov r0, r0, lsl#24|orr r2, r0, r1, lsr#8|mov r3, r1, lsl#24
      {
        PatchMem(KArm9,s32(ii),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc6);
      }
    }
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn) || defined(_STORAGE_edge)
    // EDGE: games must not ask the card itself, Diamond waits forever then
    else if(!IsProtection()||0x004c5741==GameCodeAll()) //"World Ends with You, The"
    {
      //getcardid
      //tetris ds (u)
      //00 40 2D E9 04 D0 4D E2 2E 03 A0 E3 00 10 A0 E3
      //stmfd sp!, {lr}
      //sub sp, sp, #4
      //mov r0, #0xb8000000
      //mov r1, #0
      if(*ii==0xe92d4000&&*(ii+1)==0xe24dd004&&*(ii+2)==0xe3a0032e&&*(ii+3)==0xe3a01000)
      {
        PatchCardId((s32)ii);
      }
      //star fox command (u)
      //00 B5 81 B0 ? 48 00 21
      //push {lr}
      //sub sp, sp, #4
      //ldr r0, =0xb8000000
      //movs r1, #0
      else if(*ii==0xb081b500&&((*(ii+1))&0xffffff00)==0x21004800&&*(ii+2+((*(ii+1))&0xff))==0xb8000000)
      {
        PatchCardIdThumb((s32)ii);
      }
      //dead'n'furious (e)
      //08 B5 2E 20 80 06 00 21
      //push {r3,lr}
      //movs r0, #0x2e
      //lsls r0, r0, #0x1a
      //movs r1, #0
      else if(*ii==0x202eb508&&*(ii+1)==0x21000680)
      {
        PatchCardIdThumb((s32)ii);
      }
      //the world ends with you (e)
      //08 40 2D E9 2E 03 A0 E3 00 10 A0 E3
      //stmfd sp!, {r3,lr}
      //mov r0, #0xb8000000
      //mov r1, #0
      else if(*ii==0xe92d4008&&*(ii+1)==0xe3a0032e&&*(ii+2)==0xe3a01000)
      {
        PatchCardId((s32)ii);
      }
      //the legend of zelda - spirit tracks (u)
      //10 40 2D E9 00 40 A0 E3 04 10 A0 E1 2E 03 A0 E3
      //stmfd sp!, {r4,lr}
      //mov r4, #0
      //mov r1, r4
      //mov r0, #0xb8000000
      else if(*ii==0xe92d4010&&*(ii+1)==0xe3a04000&&*(ii+2)==0xe1a01004&&*(ii+3)==0xe3a0032e)
      {
        PatchCardId((s32)ii);
      }
      //twl-nitro
      //barbie and the three musketeers (e)
      //08 40 2D E9 B8 00 A0 E3 00 10 A0 E3 ? ? ? EB
      //stmfd sp!, {r3,lr}
      //mov r0, #0xb8
      //mov r1, #0
      //bl xxx
      else if(*ii==0xe92d4008&&*(ii+1)==0xe3a000b8&&*(ii+2)==0xe3a01000&&((*(ii+3))&0xff000000)==0xeb000000)
      {
        PatchCardId((s32)ii);
      }
      //twl-nitro
      //world of zoo (e)
      //08 B5 B8 20 00 21 FF F7
      //push {r3,lr}
      //movs r0, #0xb8
      //movs r1, #0
      else if(*ii==0x20b8b508&&((*(ii+1))&0xf800ffff)==0xf0002100)
      {
        PatchCardIdThumb((s32)ii);
      }
      //twl-nitro
      //bookworm (u)
      //10 40 2D E9 00 40 A0 E3 04 10 A0 E1 B8 00 A0 E3
      //stmfd sp!, {r4,lr}
      //mov r4, #0
      //mov r1, r4
      //mov r0, #0xb8
      else if(*ii==0xe92d4010&&*(ii+1)==0xe3a04000&&*(ii+2)==0xe1a01004&&*(ii+3)==0xe3a000b8)
      {
        PatchCardId((s32)ii);
      }
    }
#endif
  }
#if defined(_STORAGE_r4)
  //b8 spam
  if(0x504c5741==GameCode()||0x454c5741==GameCode()) // "World Ends with You, The (Europe)" & "World Ends with You, The (USA)"
  {
    PatchCardId(0x02042f48);
  }
  else if(0x45545559==GameCode()) //"Ultimate Mortal Kombat (USA) (En,Fr,De,Es,It)"
  {
    PatchCardId(0x020b3f24);
  }
  else if(0x50545559==GameCode()) //"Ultimate Mortal Kombat (Europe) (En,Fr,De,Es,It)"
  {
    PatchCardId(0x020b4524);
  }
  else if(0x4a435742==GameCode()) //"Minna no Conveni (Japan)"
  {
    PatchCardId(0x0200ce10);
  }
#endif
  //vblank syncro
  if(0x45574c43==GameCode()||0x50574c43==GameCode()) //"Star Wars - The Clone Wars - Jedi Alliance (USA) (En,Fr,De,Es)" & "Star Wars - The Clone Wars - Jedi Alliance (Europe) (En,Fr,De,Es)"
  {
    memcpy((void*)KMemProtMe,sw_cw_ja_bin,sw_cw_ja_bin_size);
    PatchMem(KArm9,0x0205653c,0x47084900); //ldr r1, [pc]|bx r1
    PatchMem(KArm9,0x02056540,KMemProtMe+1);
  }
#if defined(_STORAGE_ace3dsp)
  PatchCardReady();
#endif
}

#if defined(_STORAGE_ace3dsp)
// Games with newer sdk ask the card if it is ready (command 0xd6) when bit 29 of its id is set, as on Ace3DS+, and wait
// forever. Without the bit the function returns 0x20, ready. The id stays: other code of DS games compares it
void CPatcher::PatchCardReady(void)
{
  if(!(*(vu32*)0x27ffc00&0x20000000)) return;
  const u32 start=__NDSHeader->arm9destination,end=start+UncompressedSize();
  for(u32 ii=start+64;ii<end;ii+=2)
  {
    //50 30 9F E5 00 00 95 E5 02 02 10 E3 20 00 A0 03 ... D6 00 A0 E3
    //tst r0, #0x20000000
    //moveq r0, #0x20
    //...
    //mov r0, #0xd6
    if(!(ii&3)&&((*(u32*)ii)&0xffff0fff)==0xe3a000d6)
    {
      for(u32 jj=ii-4;jj>=ii-32;jj-=4)
      {
        if(((*(u32*)jj)&0xfff0ffff)!=0xe3100202) continue;
        PatchMem(KArm9,s32(jj),(*(u32*)jj)&0xfffff000); //tst rX, #0
        break;
      }
    }
    //02 24 00 68 24 07 20 42 01 D1 20 20 10 BD D6 20
    //movs r4, #2
    //ldr r0, [r0]
    //lsls r4, r4, #28
    //tst r0, r4
    //...
    //movs r0, #0xd6
    else if(((*(u16*)ii)&0xf8ff)==0x20d6)
    {
      for(u32 jj=ii-2;jj>=ii-24;jj-=2)
      {
        const u32 reg=((*(u16*)jj)>>8)&7;
        if(((*(u16*)jj)&0xf8ff)!=0x2002) continue;
        if(*(u16*)(jj+2)!=(0x0700|reg|(reg<<3))&&*(u16*)(jj+4)!=(0x0700|reg|(reg<<3))) continue; //lsls rX, rX, #28
        PatchMem(KArm9,-s32(jj),0x2000|(reg<<8)); //movs rX, #0
        break;
      }
    }
  }
}
#endif

static void FixCardId(void)
{
#if defined(_STORAGE_ace3dsp)
  //id of Ace3DS+ is 0xffff00c2. With bit 29 dsi enhanced games ask the card if it is ready (command 0xd6) and wait forever
  vu32* id=(vu32*)0x27ffc00;
  if((*id)&0x20000000) id[0]=id[1]=0xfc2;
#endif
}

// First words of all places below: a new one has to be added here too
static const TWordMask dmaWordsDSi[]=
{
  {0x0a0ab4f0,0xffffffff},{0x24b8b510,0xffffffff},{0x40014804,0xffffffff},{0xe5911000,0xffffffff},
  {0xe59f3050,0xffffffff},{0xe5c7500c,0xffffffff},{0xe89b07ff,0xffffffff},{0xe92d4010,0xffffffd7},
  {0xe92d4038,0xffffffff},
};

void CDsiPatcher::PatchDMA4(void)
{
  InitDMA4();
  const CWordFilter filter(dmaWordsDSi,sizeof(dmaWordsDSi)/sizeof(dmaWordsDSi[0]));
  const u32* const end=(const u32*)(__NDSHeader->arm9destination+UncompressedSize());
  for(u32* ii=(u32*)filter.Find((const u32*)__NDSHeader->arm9destination,end);ii<end;ii=(u32*)filter.Find(ii+1,end))
  {
    //F0 B4 0A 0A 00 06 16 1C 06 43 02 20
    if(*ii==0x0a0ab4f0)
    {
      if(*(ii+1)==0x1c160600&&*(ii+2)==0x20024306)
      {
        PatchMem(KArm9,s32(ii),0x47104a00); //ldr r2, [pc]|bx r2
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc6);
      }
    }
    //38 40 2D E9 00 0C A0 E1 21 24 80 E1 01 3C A0 E1
    else if(*ii==0xe92d4038) //stmfd sp!, {r3-r5,lr}
    {
      if(*(ii+1)==0xe1a00c00&&*(ii+2)==0xe1802421&&*(ii+3)==0xe1a03c01) //mov r0, r0, lsl#24|orr r2, r0, r1, lsr#8|mov r3, r1, lsl#24
      {
        PatchMem(KArm9,s32(ii),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc6);
      }
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn) || defined(_STORAGE_ace3dsp)
      //getcardid, same as "classic word games" below but with r5
      //mario vs. donkey kong - mini-land mayhem
      else if(*(ii+1)==0xe3a050b8&&*(ii+3)==0xe3500000&&*(ii+4)==0x13a05090) //mov r5, #0xb8|bl xxx|cmp r0, #0|movne r5, #0x90
      {
        PatchCardId((s32)ii);
        FixCardId();
      }
#endif
    }
    //50 30 9F E5 00 20 93 E5 02 01 12 E3 FC FF FF 1A
    //mario vs. donkey kong - mini-land mayhem
    else if(*ii==0xe59f3050) //ldr r3, =0x40001a4
    {
      if(*(ii+1)==0xe5932000&&*(ii+2)==0xe3120102&&*(ii+3)==0x1afffffc) //xxx: ldr r2, [r3]|tst r2, #0x80000000|bne xxx
      {
        PatchMem(KArm9,s32(ii),0xe51ff004);//ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),(u32)iDmaFuncs.iFunc2);
      }
    }
    //0C 50 C7 E5 0D 50 C7 E5 0E 50 C7 E5 03 30 87 E5
    else if(*ii==0xe5c7500c) //strb r5, [r7,#0xc]
    {
      if(*(ii+1)==0xe5c7500d&&*(ii+2)==0xe5c7500e&&*(ii+3)==0xe5873003) //strb r5, [r7,#0xd]|strb r5, [r7,#0xe]|str r3, [r7,#3]
      {
        PatchMem(KArm9,s32(ii),0xe28f5004);//adr r5, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc3);
      }
    }
    //FF 07 9B E8 00 B0 A0 E3 1C FF 2F E1
    else if(*ii==0xe89b07ff) //ldmia r11, {r0-r10}
    {
      if(*(ii+1)==0xe3a0b000&&*(ii+2)==0xe12fff1c) //mov r11, #0|bx r12
      {
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),(u32)iDmaFuncs.iFunc5);
        iUsePatchData=true;
      }
    }
    //00 10 91 E5 07 14 C1 E3 A1 14 81 E3 00 10 80 E5
    //latency 5
    else if(*ii==0xe5911000) //ldr r1, [r1]
    {
      if(*(ii+1)==0xe3c11407&&*(ii+2)==0xe38114a1&&*(ii+3)==0xe5801000) //bic r1, r1, #0x7000000|orr r1, r1, #0xa1000000|str r1, [r0]
      {
        PatchMem(KArm9,s32(ii+0),0xe3a014a1); //mov r1, #0xa1000000
        PatchMem(KArm9,s32(ii+1),0xe3811000|KOrrHigh); //orr r1, #0x00410000
        PatchMem(KArm9,s32(ii+2),0xe3811000|KOrrLow); //orr r1, #0x00006000
      }
    }
    //04 48 01 40 A1 20 00 06 01 43 03 48
    //latency 6
    else if(*ii==0x40014804) //ldr r0, =0xf8ffffff|ands r1, r0
    {
      if(*(ii+1)==0x060020a1&&*(ii+2)==0x48034301) //movs r0, #0xa1|lsls r0, r0, #0x18|orrs r1, r0|ldr r0, =0x40001a4
      {
        PatchMem(KArm9,s32(ii+0),0xe0014900); //ldr r1, data|b xxx
        PatchMem(KArm9,s32(ii+1),KGameRomCtrl); //data: .word 0xa1416000|xxx:
        PatchMem(KArm9,s32(ii+2),0x480346c0);
      }
    }
#if defined(_STORAGE_rpg) || defined(_STORAGE_ak2i) || defined(_STORAGE_r4idsn) || defined(_STORAGE_ace3dsp)
    //getcardid
    //twl only
    //mon coach personnel - mes recettes plaisir et ligne (f)
    //10 B5 B8 24 ? ? ? ? 00 28 00 D0 90 24 20 1C
    //push {r4,lr}
    //movs r4, #0xb8
    //bl xxx
    //cmp r0, #0
    //beq yyy
    //movs r4, #0x90
    //yyy:
    //adds r0, r4, #0
    else if(*ii==0x24b8b510&&*(ii+2)==0xd0002800&&*(ii+3)==0x1c202490)
    {
      PatchCardIdThumb((s32)ii);
      FixCardId();
    }
    //twl only
    //classic word games (u)
    //10 40 2D E9 B8 40 A0 E3 ? ? ? ? 00 00 50 E3 90 40 A0 13
    //stmfd sp!, {r4,lr} //r3?, r5?
    //mov r4, #0xb8 //r5?
    //bl xxx
    //cmp r0, #0
    //movne r4, #0x90 //r5?
    else if(((*ii)&0xffffffd7)==0xe92d4010&&((*(ii+1))&0xffffefff)==0xe3a040b8&&*(ii+3)==0xe3500000&&((*(ii+4))&0xffffefff)==0x13a04090)
    {
      PatchCardId((s32)ii);
      FixCardId();
    }
#endif
  }
  PatchFlashCardCheck3();
}

void CDsiPatcher::PatchFlashCardCheck3(void)
{
  //patch "4376 - Rabbids Go Home (Europe) (En,Fr,De,Es,It,Nl) (NDSi Enhanced)"
  if(0x56475256==GameCode()) //VRGV
  {
    NeedUncompressed();
    PatchOverlay8(0x0203d108,KDsiProtMe,0x0218da4c,0x0218da54); //size 1024
  }
  //patch "5220 - Rabbids Go Home (USA) (NDSi Enhanced)"
  else if(0x45475256==GameCode()) //VRGE
  {
    NeedUncompressed();
    PatchOverlay8(0x0203cf18,KDsiProtMe,0x0218d5c4,0x0218d5cc); //size 1024
  }
}

#if defined(_STORAGE_ncard)
u32 CPatcher::iSlots[2]={0,0};
u32 CPatcher::iMenuSlot=0;
u32 CPatcher::iMenuSum=0;

// Games have the memory of the driver for the card up to the code for arm7, or up to the code against protections (0x2003c00).
// In games with two tables the reset is at the end of it
u32 CPatcher::MemoryEnd(u32 aStart)
{
  const u32 end=(iPatchArm7Entry>aStart)?iPatchArm7Entry:0x2003c00;
  return (iSlots[1]&&IsSoftReset())?(end-KMemResetSize):end;
}

// The usual place of the reset has other code in some games: PatchDual() and, for Pokemon games, PatchBanks()
u32 CPatcher::ResetTarget(u32 aUsual)
{
  if(iSlots[1]) return MemoryEnd(iPatchDMA4Entry);
  if(IsPokemonGame()&&iBanks.bank[0]) return KMemPokemon7-KMemResetSize;
  return aUsual;
}

// First words of all places below: a new one has to be added here too
static const TWordMask dualWords[]=
{
  {0xe59f3070,0xffffffff},{0xe59f3050,0xffffffff},{0xe92d4038,0xffffffff},{0x0a0ab4f0,0xffffffff},{0xe5c8e000,0xffffffff},
  {0xe5c7500c,0xffffffff},
};

// Games of more than 256 MB: all functions which read the card first select the right table, see patches/ncard/dual.c. The places are the
// same as in PatchDMA4(), but the game still reads by itself. anEntry: memory for the reset on other cards, 1 KB
void CPatcher::PatchDual(u32 anEntry)
{
  enum {KMaxSize=0x400,KState=4}; //KState: place of "state" in dual_start.s, in words. The functions are before it
  if(!iSlots[1]) return;
  bool found=ncard_dual_bin_size<=KMaxSize;
  for(const u32* ii=(const u32*)anEntry;found&&ii<(const u32*)(anEntry+KMaxSize);++ii) if(*ii) found=false; //something else is there
  if(found)
  {
    NeedUncompressed();
    memcpy((void*)anEntry,ncard_dual_bin,ncard_dual_bin_size);
    memcpy((u32*)anEntry+KState,iSlots,sizeof(iSlots));
    const u32 func2=anEntry,func6=anEntry+4,func3=anEntry+8,func4=anEntry+12;
    u32 count=0;
    const CWordFilter filter(dualWords,sizeof(dualWords)/sizeof(dualWords[0]));
    const u32* const end=(const u32*)(__NDSHeader->arm9destination+UncompressedSize());
    for(u32* ii=(u32*)filter.Find((const u32*)__NDSHeader->arm9destination,end);ii<end;ii=(u32*)filter.Find(ii+1,end))
    {
      u32 func=0;
      if((*ii==0xe59f3070&&*(ii+1)==0xe5932000&&*(ii+2)==0xe2122102&&*(ii+3)==0x1afffffc)|| //ldr r3, =0x40001a4|xxx: ldr r2, [r3]|ands r2, r2, #0x80000000|bne xxx
        (*ii==0xe59f3050&&*(ii+1)==0xe5932000&&*(ii+2)==0xe3120102&&*(ii+3)==0x1afffffc)) func=func2; //the same with tst
      else if(*ii==0xe92d4038&&*(ii+1)==0xe1a00c00&&*(ii+2)==0xe1802421&&*(ii+3)==0xe1a03c01) func=func6; //stmfd sp!, {r3-r5,lr}|mov r0, r0, lsl#24|orr r2, r0, r1, lsr#8|mov r3, r1, lsl#24
      else if(*ii==0x0a0ab4f0&&*(ii+1)==0x1c160600&&*(ii+2)==0x20024306) //thumb, the same function
      {
        PatchMem(KArm9,s32(ii),0x47104a00); //ldr r2, [pc]|bx r2
        PatchMem(KArm9,s32(ii+1),func6);
        ++count;
      }
      else if(*ii==0xe5c8e000&&*(ii+1)==0xe59f807c&&*(ii+2)==0xe5c8e000) //strb lr, [r8]|ldr r8, =xxx|strb lr, [r8]
      {
        PatchMem(KArm9,s32(ii),0xe28fe004); //adr lr, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),func4);
      }
      else if(*ii==0xe5c7500c&&*(ii+1)==0xe5c7500d&&*(ii+2)==0xe5c7500e&&*(ii+3)==0xe5873003) //strb r5, [r7,#0xc]|strb r5, [r7,#0xd]|strb r5, [r7,#0xe]|str r3, [r7,#3]
      {
        PatchMem(KArm9,s32(ii),0xe28f5004); //adr r5, [pc, #4]
        PatchMem(KArm9,s32(ii+1),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+2),func3);
      }
      if(func)
      {
        PatchMem(KArm9,s32(ii),0xe51ff004); //ldr pc, [pc, #-4]
        PatchMem(KArm9,s32(ii+1),func);
        ++count;
      }
    }
    if(!count) found=false; //without it the game would get wrong data
  }
  if(found) return;
  showMsg(MSGID_NOT_SUPPORTED,MSG_ERROR_MAP_COLOR); //it can not start, wrong data could get into the save
  while(true) swiWaitForVBlank();
}
#endif
