/*
    acemaps.cpp
    File maps and kernel loading for Ace3DS+, recovered from the official Wood 1.62 kernel for Ace3DS+

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#if defined(_STORAGE_ace3dsp)
#include "pico.h"
#include "acemaps.h"
#if defined(_STORAGE_dstt)
extern "C" u32 SCDSSDHC_IsSDHC(void);
#elif defined(_STORAGE_ak2)
extern "C" bool ioRPG_IsSDHC(void);
#endif
#include <elm.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <nds/card.h>
#include "msgdisplay.h"
#include "../../share/kernelfile.h"
#if defined(_STORAGE_r4ds) || defined(_STORAGE_edge)
#include "rpgmaps.h"
#include <ior4.h>
#endif

CAceMap gAceMap;

bool CAceMap::Build(const char* aPath,u32 aPairs,TPieces aPieces)
{
  int fd=open(aPath,O_RDONLY);
  if(fd<0) return false;
#if defined(_STORAGE_r4ds)
  iEntry=GetR4Address(aPath)&0xfffffffe;
  if(!iEntry&&EFail==aPieces) {close(fd);return false;}
#endif
  u32 perCluster=1,sector=0;
  ELM_SectorsPerClusterFromHandle(fd,&perCluster);
  iMask=perCluster-1;
  iShift=0;
  while(perCluster>1)
  {
    perCluster>>=1;
    iShift++;
  }
  memset(iMap,0,sizeof(iMap));
  u32 pos=0,index=0,expected=0;
  u32 cluster=ELM_GetFAT(fd,1,&sector);
  iBase=sector-((cluster-2)<<iShift);
  while(cluster)
  {
#if defined(_STORAGE_r4ds)
    // The address of a byte has 32 bits: behind 4 GB it would be another place on the memory card
    if(!isSDHC()&&iBase+((cluster-2)<<iShift)+iMask>=0x800000)
    {
      close(fd);
      if(EStop!=aPieces) return false;
      showMsg(MSGID_LOADING,MSG_ERROR_MAP_COLOR);
      while(true) ;
    }
#endif
    if(cluster!=expected)
    {
      if(pos+1>=aPairs)
      {
        // Official loader writes over its own code here. Too many pieces, file must be copied again.
        if(EContinue==aPieces) break;
        close(fd);
        if(EFail==aPieces) return false;
        showMsg(MSGID_LOADING,MSG_ERROR_MAP_COLOR);
        while(true) ;
      }
      iMap[pos*2]=index;
      iMap[pos*2+1]=cluster;
      ++pos;
    }
    expected=cluster+1;
    ++index;
    cluster=ELM_GetFAT(fd,cluster,&sector);
  }
  iMap[pos*2]=0xffffffff;
  iMap[pos*2+1]=0;
  close(fd);
  return true;
}

bool CAceMap::BuildKernel(void)
{
#if defined(_PICO) // reset goes to the launcher: this file starts it, see woodloader/README.md
  if(Build(PICO_RETURN_FILE,KPairsReset,EFail)) return true;
#endif
#if defined(KERNEL_ID)
#if defined(KERNEL_FILE_2)
  const char* name=findWoodFile(KERNEL_FILE,KERNEL_FILE_2);
#else
  const char* name=findWoodFile(KERNEL_FILE,NULL);
#endif
  if(name&&Build(name,KPairsReset,EFail)) return true;
#endif
  if(Build(KERNEL_FILE,KPairsReset,EFail)) return true;
#if defined(KERNEL_FILE_2)
  return Build(KERNEL_FILE_2,KPairsReset,EFail);
#else
  return false;
#endif
}

u32 CAceMap::Sector(u32 anOffset) const
{
  const u32 sector=anOffset>>9,cluster=sector>>iShift;
  u32 pos=1;
  while(pos<KPairs&&cluster>=iMap[pos*2]) ++pos;
  --pos;
  return iBase+((cluster-iMap[pos*2]+iMap[pos*2+1]-2)<<iShift)+(sector&iMask);
}

void CAceMap::Apply(u32* aStart,u32* aEnd) const
{
  for(u32* ii=aStart;ii<aEnd;++ii)
  {
    if(0xdc0defa2==*ii)
    {
      for(u32 jj=0;jj<KPairs*2;jj+=2)
      {
        ii[jj]=iMap[jj];
        ii[jj+1]=iMap[jj+1];
        if(0xffffffff==iMap[jj]) break;
      }
    }
    else if(0xdc0defac==*ii) *ii=iShift;
    else if(0xdc0defad==*ii) *ii=iMask;
    else if(0xdc0defae==*ii) *ii=iBase;
#if defined(_STORAGE_r4ds) //the card finds the pieces of the kernel itself, it needs the address of the directory entry
    else if(0xdc0defb1==*ii) *ii=0xb4000000|(iEntry>>8);
    else if(0xdc0defb2==*ii) *ii=iEntry<<24;
#if defined(_KERNEL_r4sdhc) //kernel is not encrypted there
    else if(0xdc0defb3==*ii) *ii=0xb7000000;
#else
    else if(0xdc0defb3==*ii) *ii=0xbf000000;
#endif
#endif
#if defined(_STORAGE_dstt)
    else if(0xdc0defb0==*ii) *ii=SCDSSDHC_IsSDHC()?0:9;
#elif defined(_STORAGE_ak2)
    else if(0xdc0defb0==*ii) *ii=ioRPG_IsSDHC()?0:9;
#elif defined(_STORAGE_edge)
    else if(0xdc0defb0==*ii) *ii=(isSDHC()?0:9)|edgeAddress(); //address of the memory card is in the upper half
#elif defined(_STORAGE_r4ds)
    else if(0xdc0defb0==*ii) *ii=isSDHC()?0:9; //R4 SDHC with the changed program for the card: sectors
#else
    else if(0xdc0defb0==*ii) *ii=0; //always addresses sectors
#endif
  }
}

#if !defined(_STORAGE_dstt) && !defined(_STORAGE_ezp) && !defined(_STORAGE_dspico) && !defined(_STORAGE_edge) && !defined(_STORAGE_r4ds) && !defined(_STORAGE_ak2) && !defined(_STORAGE_ncard) //kernel is not encrypted there, original R4 reads it in another way
static void aceCommand(u8* aCommand,u8 anId,u32 aValue)
{
  aCommand[7]=anId;
  aCommand[6]=aValue>>24;
  aCommand[5]=aValue>>16;
  aCommand[4]=aValue>>8;
  aCommand[3]=aValue;
  aCommand[2]=aCommand[1]=aCommand[0]=0;
}

u32 ioAceCardInfo(void)
{
  u8 command[8];
  u32 data=0;
  aceCommand(command,0xb0,0);
  cardPolledTransfer(0xa7586000,&data,1,command);
  return data;
}

void CAceMap::Read(u32 anOffset,void* aBuffer) const
{
  u8 command[8];
  u32 data;
  aceCommand(command,0xb9,Sector(anOffset));
  do
  {
    data=0xffffffff;
    cardPolledTransfer(0xa7586000,&data,1,command);
  } while(data);
  aceCommand(command,0xbf,anOffset);
  command[2]=1;
  cardPolledTransfer(0xa1586000,(u32*)aBuffer,128,command);
}
#endif

#endif
