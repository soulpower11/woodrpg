/*
    patches_hb.cpp
    Copyright (C) 2011 yellow wood goblin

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
#include "hb_reset_bin.h"
#include "reset.h"
#if defined(_STORAGE_ace3dsp)
#include "acemaps.h"
#include "bootstub_bin.h"

#include "dlditool.h"

// Start of the interrupt handler. Its first instructions work at any address, they are moved to the slots.
// The last one is the right one: programs can have other programs inside.
bool CHbPatcher::FindIsr(u32 aStart,u32 aEnd,u32* aSlots,u32& anAddress,u32& aFixed)
{
  bool res=false;
  for(const u32* ii=(const u32*)aStart;ii+8<(const u32*)aEnd;++ii)
  {
    if(0xe3a03301==ii[0]&&0xe5931208==ii[1]&&0xe5833208==ii[2]) ; //libnds before 2010
    else if(0xe3a0c301==ii[0]&&0xe59c1208==ii[1]&&0xe3510000==ii[2]) ; //libnds
    else if(0xe3a0c301==ii[0]&&0xe59c0208==ii[1]&&0xe3500000==ii[2]) ; //blocksds
    else if(0xe24ee004==ii[0]&&0xe92d500f==ii[1]&&0xe59fc000==(ii[2]&0xfffff000)&&0xe89c0003==ii[3]) ; //calico
    else continue;
    aSlots[0]=ii[0];aSlots[1]=ii[1];
    anAddress=(u32)ii;
    aFixed=0;
    res=true;
  }
  if(res&&0xe24ee004==aSlots[0]) //processor starts it, there is a table with addresses
  {
    res=false;
    for(const u32* ii=(const u32*)aStart;ii+12<(const u32*)aEnd;++ii)
    {
      u32 jj=0;
      while(jj<6&&0xe59ff010==ii[jj]) ++jj;
      if(jj==6) {aFixed=ii[11]+8;res=true;break;}
    }
  }
  return res;
}

// "Reset in Homebrew". The code is a part of the stub for the exit
bool CHbPatcher::InstallReset(u32 aStub,u32 aFlags)
{
  const u32* table=(const u32*)(KBootStub+0x14);
  const u32 hook9=aStub+table[0],hook7=aStub+table[1];
  SHook* hook=(SHook*)(aStub+table[2]);
  const u32 start=__NDSHeader->arm9destination,end=start+__NDSHeader->arm9binarySize;
  u32 isr9;
  if(!FindIsr(start,end,hook->slots9,isr9,hook->fixed9)) return false;
  hook->hotkey=CPatcher::Hotkey(aFlags);
  hook->pcOffset=hook->fixed9?20:44;
  // no reset while the driver works, a file could be damaged
  static const u8 magic[]={0xed,0xa5,0x8d,0xbf,' ','C','h','i','s','h','m',0};
  for(const u32* ii=(const u32*)start;ii+0x20<(const u32*)end;++ii)
  {
    if(0xbf8da5ed==*ii&&0==memcmp(ii,magic,sizeof(magic)))
    {
      hook->dldiStart=ii[0x40/4];
      hook->dldiEnd=ii[0x44/4];
      break;
    }
  }
  // arm7 looks for its handler, moves instructions to the slots and jumps to hook7
  hook->slots7[2]=hook7;
  DC_FlushAll();
  fifoSendValue32(FIFO_USER_04,(u32)hook->slots7);
  while(!fifoCheckValue32(FIFO_USER_04)) ;
  if(0==fifoGetValue32(FIFO_USER_04)) return false;
  DC_InvalidateRange((void*)((u32)hook->slots7&~31),64);
  ((u32*)isr9)[0]=0xe51ff004; //ldr pc,[pc,#-4]
  ((u32*)isr9)[1]=hook9;
  return true;
}

// "exit to menu" of libnds. official Ace3DS+ loader has neither this nor the reset
void CHbPatcher::InstallExit(u32 aFlags)
{
  const u32 end=__NDSHeader->arm9destination+__NDSHeader->arm9binarySize;
  if(end>KBootStub) return;
#if !defined(_STORAGE_ncard)
  if(!gAceMap.BuildKernel()) return;
#endif
  memcpy((void*)KBootStub,bootstub_bin,bootstub_bin_size);
#if defined(_STORAGE_ncard)
  for(u32* ii=(u32*)KBootStub;ii<(u32*)(KBootStub+bootstub_bin_size);++ii)
  {
    if(0xdc0defa3==*ii) *ii=0x08000000|(CPatcher::iMenuSlot&~(KNCardParts-1));
    else if(0xdc0defa4==*ii) *ii=(CPatcher::iMenuSlot&(KNCardParts-1))*KNCardPart;
    else if(0xdc0defa5==*ii) *ii=CPatcher::iMenuSum;
  }
#else
  gAceMap.Apply((u32*)KBootStub,(u32*)(KBootStub+bootstub_bin_size));
#endif
  boot_stub_size=bootstub_bin_size;
  if(!(aFlags&PATCH_SOFT_RESET)) return;
  u32 stub=KBootStubOld;
  for(const u32* ii=(const u32*)__NDSHeader->arm9destination;ii<(const u32*)end;++ii)
  {
    if(0x02ff4000==*ii||0x023f4000==*ii) {stub=KBootStub;break;} //knows the stub and leaves its memory free
  }
  if(stub!=KBootStub)
  {
    const u32* table=(const u32*)(KBootStub+0x14);
    const u32 from=table[3],loader=table[4],size=bootstub_bin_size-loader;
    if(stub+from<0x23ff880||stub+loader>0x23ffc00||KBootLoaderOld+size>0x23ff800) return;
    memcpy((void*)(stub+from),(void*)(KBootStub+from),loader-from);
    memcpy((void*)KBootLoaderOld,(void*)(KBootStub+loader),size);
    SHook* hook=(SHook*)(stub+table[2]);
    hook->loaderStart=KBootLoaderOld;
    hook->loaderEnd=KBootLoaderOld+size;
  }
  InstallReset(stub,aFlags);
}
#endif

static u32 GetValueFromLDR(u32 ptr)
{
  u32 result=0;
  u32 value=*(u32*)ptr;
  if((value&0xffff0000)==0xe59f0000)
  {
    ptr+=(value&0xfff)+8;
    result=*(u32*)ptr;
  }
  return result;
}

void CHbPatcher::Patch(void)
{
#if defined(_STORAGE_ace3dsp)
  if(!gAceMap.BuildKernel()) return;
#endif
  bool installed=false;
  u32* isr9=NULL;
  u32 start=0,startITCM=0,isr9real=0;
  for(size_t ii=0;ii<2;++ii)
  {
    if(ii&&!copy_data_itcm) break;
    u32* begin=(u32*)__NDSHeader->arm9destination;
    u32* end=(u32*)(copy_data_itcm?0x023c0000:(__NDSHeader->arm9destination+__NDSHeader->arm9binarySize));
    if(ii)
    {
      begin=(u32*)0x06040000;
      end=(u32*)(0x06040000+data_size_itcm);
    }
    for(u32* jj=begin;jj<end;++jj)
    {
      if(isr9&&start) break;
      //00 00 4F E1
      if(0xe14f0000==*jj) //mrs r0, spsr
      {
        isr9=jj;
        isr9real=(u32)jj;
        if(ii) isr9real=(isr9real-0x06040000)+0x023c0000;
      }
      //1F 00 A0 E3 00 F0 29 E1
      else if(0xe3a0001f==*jj&&0xe129f000==*(jj+1)&&start==0) //mov r0, #0x1f|msr cpsr_cf, r0
      {
        start=GetValueFromLDR((u32)(jj+3));
        startITCM=GetValueFromLDR((u32)(jj+4));
      }
    }
  }
  if(isr9&&start)
  {
    fifoSendValue32(FIFO_USER_04,0x23ff900);
    while(!fifoCheckValue32(FIFO_USER_04));
    u32 isr7=fifoGetValue32(FIFO_USER_04);
    if(isr7)
    {
      u32 isr9_itcm=((u32)isr9real)-start+startITCM;
      u32 second_instruction=isr9[1];
      isr9[0]=0xe51ff004; //ldr pc, [pc, #-4]
      isr9[1]=0x23ff904;
      memcpy((void*)0x23ff900,hb_reset_bin,hb_reset_bin_size);
      for(u32* ii=(u32*)0x23ff900;ii<(u32*)(0x23ff900+hb_reset_bin_size);ii++)
      {
        if(0xefc0de01==*ii)
        {
          *ii=isr7+4;
        }
        else if(0xefc0de02==*ii)
        {
          *ii=isr9_itcm+8;
        }
        else if(0xefc0de03==*ii)
        {
          *ii=second_instruction;
        }
      }
#if defined(_STORAGE_ace3dsp)
      gAceMap.Apply((u32*)0x23ff900,(u32*)(0x23ff900+hb_reset_bin_size));
#endif
      *(u32*)0x27fff6c=1; //arm9ResetFlag
      installed=true;
    }
  }
  if(!installed)
  {
    showMsgandWait(MSGID_LOADING,MSG_ERROR_SR_COLOR);
  }
}
