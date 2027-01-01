/*
    patches_sr.cpp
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
#include "reset.h"
#include <string.h>
#include "patch7_bin.h"
#include "patch7wram_sr_bin.h"
#include "resetpatch9_bin.h"
#if defined(_STORAGE_ace3dsp)
#include "rts_stub_bin.h"
#if defined(_STORAGE_ncard)
#include "rts_stub_low_bin.h"
#endif
#include "../../patches/rts/rts.h"
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#endif
#if defined(_STORAGE_r4) && !defined(_STORAGE_ace3dsp)
#include "rpgmaps.h"
#endif
#include "dbgtool.h"
#if defined(_STORAGE_ace3dsp)
#include "acemaps.h"
#endif

u32 CDsPatcher::SoftResetTarget(void)
{
#if defined(WOOD162)
  if(0x4a52544e==GameCode()&&0xb31fcf56==*(u32*)0x2ffff5c) return 0x2000000; //download play version, only this one
  struct SResetInfo
  {
    u32 iGameCode;
    u32 iAddress;
  };
  static const SResetInfo info[]= //start of the heap in itcm
  {
    {0x45503441,0x020a9158}, //A4PE
    {0x50503441,0x020a914c}, //A4PP
    {0x4a375241,0x02009fdc}, //AR7J
    {0x4b375241,0x02009850}, //AR7K
    {0x50375241,0x02009850}, //AR7P
    {0x454c5741,0x0203997c}, //AWLE
    {0x4a4c5741,0x0203a348}, //AWLJ
    {0x504c5741,0x0203997c}, //AWLP
    {0x454e4e42,0x02008b30}, //BNNE
    {0x504e4e42,0x02008b30}, //BNNP
    {0x45393643,0x0200893c}, //C69E
    {0x50393643,0x0200893c}, //C69P
    {0x45503643,0x0207584c}, //C6PE
    {0x4a503643,0x0208df0c}, //C6PJ
    {0x50503643,0x02075778}, //C6PP
    {0x45444e43,0x0201b820}, //CNDE
    {0x50444e43,0x0201b820}, //CNDP
    {0x504b5143,0x02087c0c}, //CQKP
    {0x50515143,0x02086b84}, //CQQP
    {0x45514459,0x020c8414}, //YDQE
    {0x4a514459,0x020c9ee0}, //YDQJ
    {0x50514459,0x020c8424}, //YDQP
    {0x45454659,0x020a3eb0}, //YFEE
    {0x4a454659,0x020a2264}, //YFEJ
    {0x50454659,0x020a4558}, //YFEP
    {0x45324a59,0x0206b2ec}, //YJ2E
    {0x50324a59,0x0206b27c}, //YJ2P
    {0x4a375259,0x02008ce4}, //YR7J
    {0x50375259,0x02008c18}, //YR7P
    {0x45545559,0x020aa9b4}, //YUTE
    {0x50545559,0x020aaf94}, //YUTP
  };
  for(u32 ii=0;ii<ArraySize(info);++ii)
  {
    if(info[ii].iGameCode==GameCode())
    {
      NeedUncompressed();
      PatchMem(KArm9,info[ii].iAddress,0xe2401b01); //sub r1, r0, #0x400
      return KMemSoftResetITCM;
    }
  }
  //see FixAnimalCrossing
  return (0x4d4441==GameCodeAll()||0x323641==GameCodeAll())?KMemSoftResetITCM:KMemSoftReset;
#else
  switch(GameCodeAll())
  {
    case 0x4d4441: //Welcome to Animal Crossing - Wild World
    case 0x323641: //Welcome to Animal Crossing - Wild World (Demo)
    case 0x564341: //Castlevania - Dawn of Sorrow
    case 0x374641: //FIFA 07
    case 0x505841: //Picross DS
    case 0x375241: //Pinky Street - Kira Kira Music Hour
    case 0x375259: //Pinky Street - Kira Kira Music Night
    case 0x324a59: //Juiced 2 - Hot Import Nights
    case 0x485341: //Asphalt - Urban GT
    case 0x503441: //Asphalt - Urban GT 2
    case 0x474e59: //Ninja Gaiden - Dragon Sword
    case 0x4c5741: //World Ends with You, The
    case 0x414159: //Arkanoid DS
    case 0x454659: //Fire Emblem - Shadow Dragon
    case 0x545559: //Ultimate Mortal Kombat
    case 0x444e43: //Need for Speed - Undercover
    case 0x4e4e42: //Need for Speed - Nitro
    case 0x515143: //AFL Mascot Manor
    case 0x4b5143: //NRL Mascot Mania
    case 0x503643: //Picross 3D
    case 0x4e4843: //Might & Magic - Clash of Heroes
    case 0x385859: //Tomb Raider - Underworld
    case 0x514459: //Dragon Quest IX - Sentinels of the Starry Skies
    case 0x393643: //Dirt 2
    case 0x414642: //FIFA 10
    case 0x4c4342: //Sideswiped
      return KMemSoftResetITCM;
    default:
      return KMemSoftReset;
  }
#endif
}

#if defined(_STORAGE_ace3dsp)
u32 CPatcher::Hotkey(u32 aFlags)
{
  // REG_KEYINPUT|REG_EXTKEYINPUT<<10, 0 - pressed, see resetpatch9.s
  static const u32 keys[]=
  {
    0x0001fc7c, //L+R+A+B+Down
    0x0001f47d, //L+R+B+Y+Down
    0x0001f0fc, //L+R+A+B+X+Y
    0x0000f7fd, //B+Y+touch
    0x0000fef7  //Start+R+touch
  };
  const u32 index=(aFlags&PATCH_HOTKEY_MASK)>>PATCH_HOTKEY_SHIFT;
  return (index<ArraySize(keys))?keys[index]:0;
}

void CPatcher::InstallReset(u32 anISR,s32 anISRAddress,u32 aDestination)
{
#if defined(_STORAGE_ncard)
  aDestination=ResetTarget(aDestination);
  bool free=anISRAddress!=0;
  for(const u32* ii=(const u32*)aDestination;free&&aDestination>=0x2000000&&ii<(const u32*)(aDestination+KMemResetSize);++ii) if(*ii) free=false; //something else is there
  if(!free) return;
#else
  if(!gAceMap.BuildKernel()) return; //only reset does not work
#endif
  PatchMem(KArm9,anISRAddress,aDestination);
  memcpy((void*)aDestination,resetpatch9_bin,resetpatch9_bin_size);
  u32* end=(u32*)(aDestination+resetpatch9_bin_size);
  for(u32* ii=(u32*)aDestination;ii<end;++ii)
  {
    if(0xEFC0DE01==*ii) *ii=anISR; // old isr
    else if(0xEFC0DE02==*ii) *ii=(u32)anISRAddress; //patched address
    else if(0xEFC0DE03==*ii) *ii=Hotkey();
#if defined(_STORAGE_ace3dsp)
    else if(0xEFC0DE04==*ii)
    {
      *ii=aDestination+ii[1];
      iRtsHook=ii;
    }
#endif
    else if(0xEFC0DE10==*ii) *ii=IsDMA()?0xe12fff31:0xe1a00000; //blx r1 or nop
    // arm9 of DSi enhanced games has shared words without cache at 0x2ffff60 only
    else if(0xe3a0350a==*ii&&2==__NDSHeader->unitCode) *ii=0xe3a03403; //mov r3, #0x2800000 -> #0x3000000
    else if(0xEFC0DE11==*ii) *ii=iPatchDMA4Entry+1;
#if defined(_STORAGE_ncard)
    else if(0xdc0defa3==*ii) *ii=0x08000000|(iMenuSlot&~(KNCardParts-1));
    else if(0xdc0defa4==*ii) *ii=(iMenuSlot&(KNCardParts-1))*KNCardPart;
#endif
  }
#if !defined(_STORAGE_ncard)
  gAceMap.Apply((u32*)aDestination,end);
#endif
}

#if defined(_STORAGE_ncard)
u32 CPatcher::iRtsSlot=0;
static u32* rtsSum=NULL; //SConfig::sum in the stub
static u32* rtsHook=NULL;
static u32 rtsBack;
static u32 rtsMemory=RTS_X; //or RTS_X_LOW

static u32 codeSum(const u32* aData,u32 aCount,u32 aSum) //the same as in stub.c
{
  while(aCount--) aSum=aSum*33+*aData++;
  return aSum;
}

bool CPatcher::StoreCode(const u32* aSectors)
{
  if(!rtsSum) return false;
  const u32 size=ncardBlockSize();
  for(u32 ii=0,pos=0;pos<RTS_CODE_SECTORS*512;++ii,pos+=size)
  {
    const u32 rest=RTS_CODE_SECTORS*512-pos;
    if(ii==KNCardCodeBlocks||!ncardStore(aSectors[ii],(const u8*)rtsMemory+pos,rest<size?rest:size))
    {
      *rtsHook=rtsBack;
      rtsSum=NULL;
      return false;
    }
  }
  return true;
}

// The game starts without the menu if something is wrong
bool CPatcher::CheckCode(void)
{
  if(!rtsSum) return false;
  const u32 good=codeSum((const u32*)rtsMemory,RTS_CODE_SECTORS*128,0);
  const u32 start=((iRtsSlot&(KNCardParts-1))+RTS_CODE_PART)*KNCardPart,table=iRtsSlot&~(KNCardParts-1);
  bool res=false;
  for(u32 pass=0;pass<4&&!res;++pass) //single wrong bits are possible
  {
    ALIGN(4) u32 sector[128];
    u32 sum=0;
    res=table==iSlots[0]||ncardSelect(table);
    for(u32 ii=0;res&&ii<RTS_CODE_SECTORS;++ii)
    {
      res=ncardReadGame(start+ii*512,sector);
      sum=codeSum(sector,128,sum);
    }
    if(sum!=good) res=false;
  }
  if(table!=iSlots[0]&&!ncardSelect(iSlots[0])) res=false;
  if(res) *rtsSum=good;
  else *rtsHook=rtsBack;
  return res;
}

// Is all memory for the menu code of the game, which never changes. From the table of its start code
bool CPatcher::RtsCode(void)
{
  NeedUncompressed();
  const u32 start=__NDSHeader->arm9destination,end=start+UncompressedSize();
  u32 last=0;
  for(const u32* ii=(const u32*)(start+7*4);ii<(const u32*)(end-4);++ii)
  {
    if(ii[0]!=0xdec00621||ii[1]!=0x2106c0de) continue;
    last=ii[-5]; //the parts for itcm and dtcm are after the code
    break;
  }
  if(last>end) last=end;
  // The last part of the program are variables, so the lower place is also for games where the other one would only just fit
  const u32 size=RTS_CODE_SECTORS*512,free=0x2000;
  if(start+0x4000<=RTS_X&&RTS_X+size+free<=last) rtsMemory=RTS_X;
  else if(start==0x2000000&&RTS_X_LOW+size+free<=last) rtsMemory=RTS_X_LOW;
  else return false;
  return true;
}
#elif defined(_STORAGE_ace3dsp)
// Finds the file which the menu has made for the game
bool CPatcher::OpenRts(u32& aSector)
{
  static char name[MAX_FILENAME_LENGTH];
  const char* game=strrchr(FileName(),'/');
  strcpy(name,"fat0:/__rpg/rts");
  strncat(name,game,sizeof(name)-32);
  char* dot=strrchr(name,'.'); //of the game, always in its name. The same as in statefile.cpp of the menu
  if(dot>strrchr(name,'/')) *dot=0;
  strcat(name,".rts");
  u32 header[4]={0,0,0,0};
  int f=open(name,O_RDONLY);
  if(f<0) return false;
  read(f,header,sizeof(header));
  close(f);
  if(header[0]!=RTS_MAGIC||header[1]!=RTS_VERSION) return false;
  if(!gAceMap.Build(name,CAceMap::KPairs,CAceMap::EContinue)) return false;
  aSector=gAceMap.Sector(0);
  return gAceMap.Sector((RTS_FIRST_SECTORS-1)*512)==aSector+RTS_FIRST_SECTORS-1;
}

#endif

#if defined(_STORAGE_ace3dsp)
// How much itcm the game has itself, from the table of its start code. 0x8000: not known
u32 CPatcher::EndITCM(void)
{
  const u32 start=__NDSHeader->arm9destination,end=start+UncompressedSize();
  for(u32* ii=(u32*)(start+7*4);ii<(u32*)(end-4);++ii)
  {
    if(ii[0]!=0xdec00621||ii[1]!=0x2106c0de) continue;
    u32 res=0;
    if(ii[-7]<start||ii[-6]>end||ii[-7]>ii[-6]) return 0x8000;
    // address, size, size of zeroes. Sdk 5 and later: address, size, address of zeroes, size of zeroes
    const u32 words=((ii[-1]>>24)>=5)?4:3;
    for(const u32* jj=(const u32*)ii[-7];jj+words<=(const u32*)ii[-6];jj+=words)
    {
      const u32 last=(jj[0]&0x7fff)+jj[1]+jj[words-1];
      if(jj[0]<0x2000000&&last>res) res=last;
    }
    return res;
  }
  return 0x8000;
}

// Save states, see patches/rts. The small part of the code is after the memory for cheats.
void CPatcher::PatchRts(void)
{
  if(!(iParam&PATCH_RTS)||!iRtsHook) return;
  const bool itcm=(iPatchDMA4Entry<0x2000000); //games which use all memory
  const bool low=(!itcm&&(u32)iRtsHook>=0x2000000&&(u32)iRtsHook<0x2000400); //most of DSi enhanced games
  if(low&&iPatchDMA4Entry!=0x2001000) return; //other memory layout
  // code of reset is in itcm for some games, see SoftResetTarget. The engine knows it by the address
  if(!(iVBlank&&iSoftResetHandler&&iSoftResetHook)) return; //no code on arm7
#if defined(_STORAGE_ncard)
  if(!iRtsSlot||!RtsCode()) return;
  const u32 sector=(iRtsSlot&(KNCardParts-1))*(KNCardPart/512);
#else
  u32 sector;
  if(!OpenRts(sector)) return;
#endif
  const u32 size=(rts_stub_bin_size+3)&~3;
  // always the same place: a state has addresses of this code, so it can not depend on cheats or patches of the game
  const u32 target=itcm?KMemRtsITCM:(low?KMemRtsLow:KMemRts);
  if(size>KMemRtsSize) return;
  if(itcm)
  {
    if(iPatchDMA4Ptr+CountRepatch9()*8+4>target||EndITCM()>(iPatchDMA4Entry&0x7fff)) return;
    if(iPatchArm7Entry>=0x23ff000)
    {
      if(iPatchArm7Entry>KMemListEnd||(iPatchArm7Entry>KMemRtsArm7&&iPatchArm7Entry<KMemList)) return;
    }
    else if(iPatchArm7Entry>KMemRtsArm7Low) return;
  }
  else if(low?(iPatchDMA4Ptr+CountRepatch9()*8+4>target||iPatchArm7Entry>target):(iPatchArm7Entry<0x23fd000||iPatchArm7Entry>target)) return;
#if defined(_STORAGE_ncard)
  // Memory for SChanges: the buffer of bank.c, nobody uses it while the menu can open. Or free memory of the driver
  u32 changes=iPatchDMA4Entry,changesSize=2048;
  if(!iBanks.bank[0])
  {
    changes=(iPatchDMA4Ptr+(iUsePatchData?4+CountRepatch9()*sizeof(TPatchInfo):0)+7)&~7;
    changesSize=1024;
    u32 last=itcm?target:MemoryEnd(changes);
    if(target>changes&&last>target) last=target;
    if(changes+changesSize>last) return;
    for(const u32* ii=(const u32*)changes;ii<(const u32*)(changes+changesSize);++ii) if(*ii) return;
  }
  const u32 changesMax=(changesSize-129*4)/8;
#endif
#if defined(_STORAGE_ncard)
  if(target<rtsMemory+RTS_CODE_SECTORS*512&&target+KMemRtsSize>rtsMemory) return;
  if(RTS_X_LOW==rtsMemory) memcpy((void*)target,rts_stub_low_bin,size);
  else
#endif
  memcpy((void*)target,rts_stub_bin,rts_stub_bin_size);
  SRtsSettings settings;
  memset(&settings,0,sizeof(settings));
#if defined(_STORAGE_ncard)
  settings.save=settings.load=1; //no states
  settings.menu=(iParam&PATCH_MENUKEY_MASK)>>PATCH_MENUKEY_SHIFT;
#else
  int f=open("fat0:/__rpg/rts/settings.bin",O_RDONLY);
  if(f>=0) {read(f,&settings,sizeof(settings));close(f);}
#endif
  static const u32 keysMenu[]={0x1fcfb,0x1fcf7,0x1fc7f}; //L+R and Select, Start, Down
  for(u32* ii=(u32*)target;ii<(u32*)(target+size);++ii)
  {
    if(0xEFC0DE21==*ii)
    {
      *ii=*iRtsHook; //back to the code of reset
#if defined(_STORAGE_ncard)
      rtsBack=*ii;
      rtsSum=ii+1;
#endif
    }
    else if(0xEFC0DE22==*ii) *ii=(settings.save&1)?0:0x1fbfb; //Select+X
#if defined(_STORAGE_ncard)
    else if(0xEFC0DE23==*ii) *ii=(iSlots[1]||iSlots[0]==(iRtsSlot&~(KNCardParts-1)))?0:iSlots[0]; //back to this table
#else
    else if(0xEFC0DE23==*ii) *ii=(settings.load&1)?0:0x1f7fb; //Select+Y
#endif
    else if(0xEFC0DE24==*ii) *ii=sector;
    else if(0xEFC0DE25==*ii) *ii=Hotkey();
    else if(0xEFC0DE26==*ii) *ii=keysMenu[settings.menu<3?settings.menu:0];
    else if(0xEFC0DE27==*ii) *ii=iRtsCheats;
    else if(0xEFC0DE28==*ii) *ii=iRtsCheatsEnd;
    else if(0xEFC0DE29==*ii) *ii=2==__NDSHeader->unitCode?0x2ffff60:0x27fff60;
    else if(0xEFC0DE2A==*ii) *ii=iRtsPatches;
    else if(0xEFC0DE2B==*ii) *ii=iRtsDriver;
    else if(0xEFC0DE2C==*ii) *ii=iRtsDriverSize;
#if defined(_STORAGE_ncard)
    else if(0xEFC0DE2D==*ii) *ii=iSlots[1]?KMemSoftReset+16:0; //TState of dual.c
    else if(0xdc0defb0==*ii) *ii=iRtsSlot&~(KNCardParts-1);
    else if(0xEFC0DE2E==*ii) *ii=changes;
    else if(0xEFC0DE2F==*ii) *ii=changesMax;
#else
    else if(0xEFC0DE2D==*ii) *ii=IsDMA()?(u32)iDmaFuncs.iLastAddr:0;
#endif
  }
#if defined(_STORAGE_ncard)
  rtsHook=iRtsHook;
#else
  gAceMap.Apply((u32*)target,(u32*)(target+size));
#endif
  if(itcm)
  {
    // one part of the stub is for arm7, 52 bytes. Its places are offsets from the settings, see stub.s
    for(u32* ii=(u32*)target;ii<(u32*)(target+size);++ii)
    {
      if(*ii!=keysMenu[settings.menu<3?settings.menu:0]||ii[4]!=sector) continue;
      const u32 code=(u32)ii+ii[6];
      const u32 arm7=(iPatchArm7Entry<0x23ff000)?KMemRtsArm7Low:KMemRtsArm7;
      memcpy((void*)arm7,(void*)code,KMemRtsArm7Size);
      ii[6]+=arm7-code;
      ii[7]+=arm7-code;
      break;
    }
  }
  *iRtsHook=target;
}
#endif

void CDsPatcher::PatchArm9(u32& anArm7Address)
{
  anArm7Address=0;
  u32* start=(u32*)__NDSHeader->arm9executeAddress;
  if(GameCodeAll()==0x474942) start=(u32*)0x2000800; //Combat of Giants - Mutant Insects
  while(0xffff0000!=*(start++)) ;
  u32* address=start-3;
  u32 destination=SoftResetTarget();
  if(destination==KMemSoftReset||IsRts()) FixProtectionRegion2();
  InstallReset(*address,s32(address),destination);
}

void CDsiPatcher::PatchArm9(u32& anArm7Address)
{
  anArm7Address=0;
  u32* address=NULL;
  for(u32* ii=(u32*)__NDSHeader->arm9destination;ii<(u32*)(__NDSHeader->arm9destination+__NDSHeader->arm9binarySize);++ii)
  {
    if(0xffff0000==*ii)
    {
      address=ii-3;
      break;
    }
  }
  InstallReset(address?*address:0,s32(address),iPatchArm9Entry);
}
#else
void CDsPatcher::PatchArm9(u32& anArm7Address)
{
  anArm7Address=0;

  u32 original_isr=0;
  u32* original_isr_addr=NULL;
  u32* start=(u32*)__NDSHeader->arm9executeAddress;
  if(GameCodeAll()==0x474942) start=(u32*)0x2000800; //Combat of Giants - Mutant Insects
  while(0xffff0000!=*(start++)) ;
  original_isr_addr=start-3;
  original_isr=*original_isr_addr;
  u32 reset_destination=SoftResetTarget();

  if(reset_destination==KMemSoftReset)
  {
    FixProtectionRegion2();
  }

  u32* arm9start=NULL;u32* arm7start=NULL;
#if defined(_STORAGE_r4) && !defined(_STORAGE_ace3dsp)
  u32 loader_addr=GetR4Address("fat0:/_DS_MENU.DAT")&0xfffffffe;
#endif
  for(u32* ii=(u32*)resetpatch9_bin;ii<(u32*)(resetpatch9_bin+resetpatch9_bin_size);++ii)
  {
    if(0xEFC0DE01==*ii) // old isr
    {
      *ii=original_isr;
    }
    else if(0xEFC0DE02==*ii) //patched address
    {
      *ii=(u32)original_isr_addr;
      arm9start=ii;
    }
    else if(0xEFC0DE03==*ii)
    {
      *ii=(u32)original_isr_addr;
      arm7start=ii;
    }
    else if(0xEFC0DE10==*ii)
    {
      if(IsDMA()) *ii=0xe12fff31; //blx r1
      else *ii=0xe1a00000; //nop
    }
    else if(0xEFC0DE11==*ii)
    {
      *ii=iPatchDMA4Entry+1;
    }
#if defined(_STORAGE_r4) && !defined(_STORAGE_ace3dsp)
    else if(0xefc0de20==*ii)
    {
      *ii=0xb4000000|(loader_addr>>8);
    }
    else if(0xefc0de21==*ii)
    {
      *ii=loader_addr<<24;
    }
#endif
  }
  if(arm7start&&arm9start)
  {
    anArm7Address=(arm7start-arm9start)*4+0x23b0000;
  }
  PatchMem(KArm9,s32(original_isr_addr),reset_destination);
  memcpy((void*)reset_destination,resetpatch9_bin,resetpatch9_bin_size);
}

void CDsiPatcher::PatchArm9(u32& anArm7Address)
{
  u32 original_isr=0;
  u32* original_isr_addr=NULL;
  for(u32* ii=(u32*)__NDSHeader->arm9destination;ii<(u32*)(__NDSHeader->arm9destination+__NDSHeader->arm9binarySize);++ii)
  {
    if(0xffff0000==*ii)
    {
      original_isr_addr=ii-3;
      original_isr=*original_isr_addr;
      break;
    }
  }
  u32* arm9start=NULL;u32* arm7start=NULL;
#if defined(_STORAGE_r4) && !defined(_STORAGE_ace3dsp)
  u32 loader_addr=GetR4Address("fat0:/_DS_MENU.DAT")&0xfffffffe;
#endif
  for(u32* ii=(u32*)resetpatch9_bin;ii<(u32*)(resetpatch9_bin+resetpatch9_bin_size);++ii)
  {
    if(0xEFC0DE01==*ii) // old isr
    {
      *ii=original_isr;
    }
    else if(0xEFC0DE02==*ii) //patched address
    {
      *ii=(u32)original_isr_addr;
      arm9start=ii;
    }
    else if(0xEFC0DE03==*ii)
    {
      *ii=(u32)original_isr_addr;
      arm7start=ii;
    }
    else if(0xEFC0DE10==*ii)
    {
      if(IsDMA()) *ii=0xe12fff31; //blx r1
      else *ii=0xe1a00000; //nop
    }
    else if(0xEFC0DE11==*ii)
    {
      *ii=iPatchDMA4Entry+1;
    }
#if defined(_STORAGE_r4) && !defined(_STORAGE_ace3dsp)
    else if(0xefc0de20==*ii)
    {
      *ii=0xb4000000|(loader_addr>>8);
    }
    else if(0xefc0de21==*ii)
    {
      *ii=loader_addr<<24;
    }
#endif
  }
  if(arm7start&&arm9start)
  {
    anArm7Address=(arm7start-arm9start)*4+0x23b0000;
  }
  PatchMem(KArm9,s32(original_isr_addr),iPatchArm9Entry);
  memcpy((void*)iPatchArm9Entry,resetpatch9_bin,resetpatch9_bin_size);
}
#endif

void CPatcher::SearchArm7(void)
{
  u32* top=(u32*)__NDSHeader->arm7destination;
  u32* bottom=(u32*)(__NDSHeader->arm7destination+__NDSHeader->arm7binarySize);
  u32* target=NULL; bool twl=false;
  u32* getid=NULL; bool thumb=false;
  for(u32* ii=top;ii<bottom;++ii)
  {
    //isr handler
    //00 40 2D E9 01 C3 A0 E3 21 CE 8C E2 08 10 1C E5 00 00 51 E3
    //stmfd   sp!, {lr}
    //mov     r12, #0x4000000
    //add     r12, r12, #0x210
    //ldr     r1, [r12,#-8]
    //cmp     r1, #0
    if(0xe92d4000==*ii&&0xe3a0c301==*(ii+1)&&0xe28cce21==*(ii+2)&&0xe51c1008==*(ii+3)&&0xe3510000==*(ii+4))
    {
      for(u32 jj=5;jj<50;++jj)
      {
        //nitro
        //08 10 9F E5 00 01 91 E7 04 E0 9F E5 10 FF 2F E1
        //ldr     r1, [pc, #8]
        //ldr     r0, [r1,r0,lsl#2]
        //ldr     lr, [pc, #4]
        //bx      r0
        if(0xe59f1008==*(ii+jj)&&0xe7910100==*(ii+jj+1)&&0xe59fe004==*(ii+jj+2)&&0xe12fff10==*(ii+jj+3))
        {
          target=ii+jj+4;
          break;
        }
        //twl
        //10 20 9F E5 F0 2F 82 E8 0C E0 9F E5 10 FF 2F E1
        //ldr     r2, [pc, #16]
        //stmia   r2, {r4-r11,sp}
        //ldr     lr, [pc, #12]
        //bx      r0
        else if(0xe59f2010==*(ii+jj)&&0xe8822ff0==*(ii+jj+1)&&0xe59fe00c==*(ii+jj+2)&&0xe12fff10==*(ii+jj+3))
        {
          twl=true;
          target=ii+jj+4;
          break;
        }
      }
    }
    //place for softreset handler
    else
    //nfs: underground 2 (u)
    //00 40 2D E9 04 D0 4D E2 2E 03 A0 E3
    //stmfd   sp!, {lr}
    //sub     sp, sp, #4
    //mov     r0, #0xb8000000
    if(0xe92d4000==*ii&&0xe24dd004==*(ii+1)&&0xe3a0032e==*(ii+2))
    {
      getid=ii;
    }
    //kirby: canvas curse (u)
    //00 B5 81 B0 0B 48 00 21 ... 00 00 00 B8
    //push    {lr}
    //sub     sp, sp, #4
    //ldr     r0, =0xb8000000
    //movs    r1, #0
    else if(0xb081b500==*ii&&0x21004800==((*(ii+1))&0xffffff00)&&0xb8000000==*(ii+2+((*(ii+1))&0xff)))
    {
      thumb=true;
      getid=ii;
    }
    //the legend of zelda: phantom hourglass (u)
    //08 40 2D E9 2E 03 A0 E3 00 10 A0 E3
    //stmfd   sp!, {r3,lr}
    //mov     r0, #0xb8000000
    //mov     r1, #0
    //petz - dogz talent show (u)
    //08 40 2D E9 B8 00 A0 E3 00 10 A0 E3
    //stmfd   sp!, {r3,lr}
    //mov     r0, #0xb8
    //mov     r1, #0
    else if(0xe92d4008==*ii&&(0xe3a0032e==*(ii+1)||0xe3a000b8==*(ii+1))&&0xe3a01000==*(ii+2))
    {
      getid=ii;
    }
    //arkanoid ds (u)
    //08 B5 2E 20 80 06 00 21
    //push    {r3,lr}
    //movs    r0, #0x2e
    //lsls    r0, r0, #0x1a
    //movs    r1, #0
    else if(0x202eb508==*ii&&0x21000680==*(ii+1))
    {
      thumb=true;
      getid=ii;
    }
    //sonic & sega all-stars racing (u)
    //08 B5 B8 20 00 21
    //push    {r3,lr}
    //movs    r0, #0xb8
    //movs    r1, #0
    else if(0x20b8b508==*ii&&0x00002100==((*(ii+1))&0xffff))
    {
      thumb=true;
      getid=ii;
    }
    //mon coach personnel - mes recettes plaisir et ligne (f)
    //10 40 2D E9 B8 40 A0 E3 ? ? ? ? 00 00 50 E3 90 40 A0 13
    //stmfd   sp!, {r4,lr}
    //mov     r4, #0xb8
    //...
    //cmp     r0, #0
    //movne   r4, #0x90
    else if(0xe92d4010==*ii&&0xe3a040b8==*(ii+1)&&0xe3500000==*(ii+3)&&0x13a04090==*(ii+4))
    {
      getid=ii;
    }
    //just sing! (e)
    //38 40 2D E9 B8 50 A0 E3 ? ? ? ? 00 00 50 E3 90 50 A0 13
    //stmfd   sp!, {r3-r5,lr}
    //mov     r5, #0xb8
    //...
    //cmp     r0, #0
    //movne   r5, #0x90
    else if(0xe92d4038==*ii&&0xe3a050b8==*(ii+1)&&0xe3500000==*(ii+3)&&0x13a05090==*(ii+4))
    {
      getid=ii;
    }
    //bookworm (u)
    //10 40 2D E9 00 40 A0 E3 04 10 A0 E1 B8 00 A0 E3
    //stmfd   sp!, {r4,lr}
    //mov     r4, #0
    //mov     r1, r4
    //mov     r0, #0xb8
    else if(0xe92d4010==*ii&&0xe3a04000==*(ii+1)&&0xe1a01004==*(ii+2)&&0xe3a000b8==*(ii+3))
    {
      getid=ii;
    }
    //camp rock - final jam (e)
    //10 B5 B8 24 ? ? ? ? 00 28 ? ?
    //push    {r4,lr}
    //movs    r4, #0xb8
    //...
    //cmp     r0, #0
    else if(0x24b8b510==*ii&&0x00002800==((*(ii+2))&0xffff))
    {
      thumb=true;
      getid=ii;
    }
    //softreset hook
    else
    //00 10 0F E1 80 20 C1 E3 00 20 82 E1 02 F0 21 E1 80 00 01 E2 1E FF 2F E1
    //mrs r1, cpsr
    //bic r2, r1, #0x80
    //orr r2, r2, r0
    //msr cpsr_c, r2
    //and r0, r1, #0x80
    //bx lr
    if(0xe10f1000==*ii&&0xe3c12080==*(ii+1)&&0xe1822000==*(ii+2)&&0xe121f002==*(ii+3)&&0xe2010080==*(ii+4)&&0xe12fff1e==*(ii+5))
    {
      iSoftResetHook=u32(ii+5);
    }
    if(target&&getid&&iSoftResetHook) break;
  }
  if(!target)
  {
    dbg_printf("IntrMain not found\n");
    return;
  }
  u32 diff=0;
  if(twl)
  {
    if(0xe12fff1e!=target[11])
    {
      dbg_printf("unknown twl IntrMain\n");
      return;
    }
    diff=target[3]-(u32)(target+14);
  }
  else
  {
    diff=target[1]-(u32)(target+2);
  }
  iVBlank=(target[0]-diff);
  if(!getid)
  {
    dbg_printf("getid not found\n");
    return;
  }
  iSoftResetHandler=(u32)(getid+(thumb?2:3));
  if(thumb)
  {
    PatchMem(KArm7,s32(getid),0x47704800); //ldr r0, =0xfc2
#if defined(_STORAGE_ncard)
    PatchMem(KArm7,s32(getid+1),*(vu32*)0x27ffc00); //the id which arm7 compares it with
#else
    PatchMem(KArm7,s32(getid+1),0xfc2);    //bx lr
#endif
  }
  else
  {
#if defined(_STORAGE_ncard)
    PatchMem(KArm7,s32(getid),0xe59f0000);   // ldr r0, =id
    PatchMem(KArm7,s32(getid+1),0xe12fff1e); // bx lr
    PatchMem(KArm7,s32(getid+2),*(vu32*)0x27ffc00);
#else
    PatchMem(KArm7,s32(getid),0xe1df00b0);   // ldrh r0, =0xfc2
    PatchMem(KArm7,s32(getid+1),0xe12fff1e); // bx lr
    PatchMem(KArm7,s32(getid+2),0xfc2);
#endif
  }
}

void CPatcher::PatchArm7E(u32 anArm7Address2)
{
  SearchArm7();
  if(iVBlank&&iSoftResetHandler&&iSoftResetHook)
  {
    if(IsSoftReset()) PatchSoftReset7(anArm7Address2);
    if(IsCheats()) PatchCheats();
  }
  else
  {
    showMsgandWait(MSGID_LOADING,MSG_ERROR_SR_COLOR);
  }
}

void CPatcher::PatchSoftReset7(u32 anArm7Address2)
{
  for(u32* ii=(u32*)patch7wram_sr_bin;ii<(u32*)(patch7wram_sr_bin+patch7wram_sr_bin_size);++ii)
  {
    if(0xefc0de01==*ii)
    {
      *ii=anArm7Address2+1;
    }
  }
  u32 size=patch7wram_sr_bin_size/4;
  u32* ptr=(u32*)patch7wram_sr_bin;
  for(u32 ii=0;ii<size;ii++) PatchMem(KArm7,iSoftResetHandler+ii*sizeof(u32),*(ptr+ii));
  PatchMem(KArm7,iSoftResetHook,GenerateArmBL(iSoftResetHook,iSoftResetHandler,false));
}

void CPatcher::PatchCheats(void)
{
  PatchMem(KArm7,0x27fff68,*(u32*)iVBlank);
  PatchMem(KArm7,iVBlank,iPatchArm7Entry);
  memcpy((void*)iPatchArm7Entry,patch7_bin,patch7_bin_size);
  iPatchArm7Entry=LoadARCodeTable(iPatchArm7Entry,iPatchArm7Entry+patch7_bin_size);
}

void CPatcher::FixProtectionRegion2(void)
{
  if(!IsDMA()&&!iProtectionRegion2Fixed)
  {
    NeedUncompressed();
    for(u32* ii=(u32*)__NDSHeader->arm9destination;ii<(u32*)(__NDSHeader->arm9destination+UncompressedSize());ii++)
    {
      //12 0F 06 EE 1E FF 2F E1
      if(*ii==0xee060f12) //mcr p15, 0, r0, c6, c2
      {
        if(*(ii+1)==0xe12fff1e) //bx lr
        {
          PatchMPU2(s32(ii));
        }
      }
    }
    iProtectionRegion2Fixed=true;
  }
}
