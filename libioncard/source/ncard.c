/*
    ncard.c - N-Card and clones: table for games and memory for saves

    Commands and places follow XMenu 2.56 as described and used by XuluMenu, see README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "../nrio/ftl/state.h"
#include "../nrio/ftl/ftl.h"
#include "../nrio/ftl/mapping.h"
#include "../nrio/nand/page.h"
#include "../nrio/card/bus.h"
#include "../include/ncard.h"
#include <string.h>

enum
{
  KPage=2048,
  KPageWords=KPage/4,
  KSpareWords=16,
  KFirstSlot=0x300000, //8 places for tables, the card's own programs use the same ones
  KEndSlot=0x400000,
  KSlotStep=0x20000,
  KSetTiming=0xaf000000
};

static bool command(u8 anId,u32 aValue,u32 aTiming,u32* aData,u32 aCount)
{
  if(!nrio_wait_card_idle()) return false;
  REG_AUXSPICNTH=CARD_SPICNTH_ENABLE|CARD_SPICNTH_IRQ;
  REG_CARD_COMMAND[0]=anId;
  REG_CARD_COMMAND[1]=aValue>>24;
  REG_CARD_COMMAND[2]=aValue>>16;
  REG_CARD_COMMAND[3]=aValue>>8;
  REG_CARD_COMMAND[4]=aValue;
  REG_CARD_COMMAND[5]=REG_CARD_COMMAND[6]=REG_CARD_COMMAND[7]=0;
  REG_ROMCTRL=aTiming;
  for(u32 ii=0;ii<aCount;++ii)
  {
    if(!nrio_wait_card_data()) return false;
    aData[ii]=REG_CARD_DATA_RD;
  }
  return nrio_wait_card_idle();
}

static bool set(u32 aValue)
{
  u32 reply;
  return command(0xc1,aValue,KSetTiming,&reply,1);
}

bool ncardInit(void)
{
  u32 reply;
  nrio_bus_fault=0;
  return command(0x86,0,KSetTiming,&reply,1)&&set(0x0fb40000)&&set(0x10cf0000);
}

bool ncardFault(void)
{
  return nrio_bus_fault!=0;
}

void ncardInfo(TNCardInfo* aInfo)
{
  aInfo->id=0;
  nrio_read_nand_id(&aInfo->id);
  aInfo->pages=nrio_pages_per_block;
  aInfo->sectors=nrio_sector_capacity;
  aInfo->files=nrio_nand_data_base;
  aInfo->table=nrio_block_table_address;
  aInfo->retries=nrio_read_retries+nrio_copy_retries;
}

bool ncardFlush(void)
{
#if !defined(NCARD_READONLY)
  if(!nrio_sector_capacity) return false;
  const u16 zones[4]={nrio_current_zone,0,nrio_first_cached_zone,nrio_second_cached_zone}; //all of them are in memory
  for(u32 ii=0;ii<4;++ii)
  {
    if(zones[ii]>=nrio_zone_count) continue;
    if(zones[ii]!=nrio_current_zone)
    {
      nrio_current_zone=zones[ii];
      nrio_load_zone();
      if(!nrio_sector_capacity) return false;
    }
    if(nrio_pending_logical_block!=0xff&&nrio_flush_block()) return false;
  }
  nrio_cached_logical_page=~0u;
#endif
  return !nrio_bus_fault;
}

//---- table

static bool readPage(u32 anAddress,u32* aData,u32* aSpare)
{
  nrio_set_nand_address(anAddress);
  nrio_read_nand_spare(aSpare);
  for(u32 ii=0;ii<4&&!nrio_bus_fault;++ii) nrio_read_nand_sector(aData+ii*128,ii);
  return !nrio_bus_fault;
}

static bool empty(const u32* aData,u32 aCount)
{
  for(u32 ii=0;ii<aCount;++ii) if(~aData[ii]) return false;
  return true;
}

static bool validAddress(u32 aValue)
{
  return aValue>=nrio_nand_data_base&&!(aValue&(KNCardPart-1))&&aValue-nrio_nand_data_base<=nrio_nand_end-nrio_nand_data_base-KNCardPart;
}

bool ncardAddress(u32 aSector,u32* anAddress)
{
  if(!nrio_lookup_mapped_sector(aSector,anAddress)) return false;
#if !defined(NCARD_READONLY)
  // A block here can be unfinished: the start of it is new, the rest is still in the old block. The driver would move the rest with a
  // later write, so let it finish now.
  if(nrio_pending_logical_block!=0xff)
  {
    if(nrio_flush_block()||nrio_bus_fault) return false;
    nrio_cached_logical_page=~0u;
    if(!nrio_lookup_mapped_sector(aSector,anAddress)) return false;
  }
#endif
  for(u32 ii=1;ii<KNCardPart/512;++ii)
  {
    u32 address;
    if(!nrio_lookup_mapped_sector(aSector+ii,&address)||address!=*anAddress+ii*512) return false;
  }
  return validAddress(*anAddress);
}

static u32 tablePage[KPageWords],tableSpare[KSpareWords];

static bool sameTable(u32 aSlot,const u32* aMap,u32 aCount)
{
  for(u32 pos=0;pos<aCount;pos+=KPageWords)
  {
    if(!readPage(aSlot+pos*4,tablePage,tableSpare)) return false;
    for(u32 ii=0;ii<KPageWords;++ii)
    {
      if(tablePage[ii]!=(pos+ii<aCount?aMap[pos+ii]:0)) return false;
    }
  }
  return true;
}

#if !defined(NCARD_READONLY)
// A block is marked as bad with a byte of the spare data in its first pages. Other programs for the card leave random data
// there when they write a table, so a page with a table is no mark.
static bool usable(u32 aBlock)
{
  for(u32 page=0;page<2;++page)
  {
    if(!readPage(aBlock+page*KPage,tablePage,tableSpare)) return false;
    if((tableSpare[0]&0xff)==0xff) continue;
    if(empty(tableSpare+1,KSpareWords-1)&&(tableSpare[0]|0xff)==~0u) return false;
    if(!validAddress(tablePage[0])) return false;
    bool end=false;
    for(u32 ii=1;ii<KPageWords;++ii)
    {
      if(!tablePage[ii]) end=true;
      else if(end||!validAddress(tablePage[ii])) return false;
    }
  }
  return true;
}

static bool writeTable(u32 aBlock,u32 aBlockSize,const u32* aMap,u32 aCount)
{
  if(!usable(aBlock)) return false;
  nrio_set_nand_address(aBlock);
  nrio_erase_nand_block();
  if(nrio_bus_fault||nrio_decode_nand_status()) return false;
  for(u32 pos=0;pos<aBlockSize;pos+=KPage)
  {
    if(!readPage(aBlock+pos,tablePage,tableSpare)||!empty(tablePage,KPageWords)||!empty(tableSpare,KSpareWords)) return false;
  }
  for(u32 pos=0;pos<aCount;pos+=KPageWords)
  {
    for(u32 ii=0;ii<KPageWords;++ii) tablePage[ii]=pos+ii<aCount?aMap[pos+ii]:0;
    memset(tableSpare,0xff,sizeof(tableSpare));
    nrio_set_nand_address(aBlock+pos*4);
    for(u32 ii=0;ii<4&&!nrio_bus_fault;++ii) nrio_write_nand_sector_raw((const u8*)(tablePage+ii*128),ii);
    nrio_finish_nand_write(tableSpare);
    if(nrio_bus_fault||nrio_decode_nand_status()) return false;
  }
  return sameTable(aBlock,aMap,aCount);
}
#endif

static u32 publish(const u32* aMap,u32 aCount)
{
  const u32 block=nrio_pages_per_block*KPage;
  // only the area for tables is ever written here
  if(!nrio_sector_capacity||(block!=0x20000&&block!=0x40000)||nrio_nand_data_base<KEndSlot||nrio_block_table_address<KEndSlot) return 0;
  if(!aCount||aCount>KNCardParts) return 0;
  for(u32 ii=0;ii<aCount;++ii) if(!validAddress(aMap[ii])) return 0;

  for(u32 slot=KFirstSlot;slot<KEndSlot;slot+=KSlotStep)
  {
    if(sameTable(slot,aMap,aCount)) return slot;
    if(nrio_bus_fault) return 0;
  }
#if !defined(NCARD_READONLY)
  const u32 blocks=(KEndSlot-KFirstSlot)/block;
  u32 tried=0;
  for(u32 ii=0;ii<blocks;++ii) //empty ones first
  {
    const u32 slot=KFirstSlot+ii*block;
    if(!readPage(slot,tablePage,tableSpare)) return 0;
    if(!empty(tablePage,KPageWords)||!empty(tableSpare,KSpareWords)) continue;
    tried|=1<<ii;
    if(writeTable(slot,block,aMap,aCount)) return slot;
    if(nrio_bus_fault) return 0;
  }
  const u32 start=aMap[0]/KNCardPart; //not always the same one, each write wears the chip
  for(u32 ii=0;ii<blocks;++ii)
  {
    const u32 index=(start+ii)%blocks,slot=KFirstSlot+index*block;
    if(tried&(1<<index)) continue;
    if(writeTable(slot,block,aMap,aCount)) return slot;
    if(nrio_bus_fault) return 0;
  }
#endif
  return 0;
}

u32 ncardPublish(const u32* aMap,u32 aCount)
{
  nrio_use_stock_map_transfers(true);
  const u32 result=publish(aMap,aCount);
  nrio_use_stock_map_transfers(false);
  nrio_cached_logical_page=~0u; //other page is selected in the chip
  return result;
}

static bool selectSave(TNCardSave aSave)
{
  switch(aSave)
  {
    case ENCard4K: return set(0x0b600000)&&set(0x0c000000);
    case ENCard512K: return set(0x0b6b0000)&&set(0x0c200000);
    case ENCard2M: return set(0x0b740000)&&set(0x0c330000);
  }
  return false;
}

bool ncardActivate(u32 aSlot,TNCardSave aSave)
{
  if(aSlot<KFirstSlot||aSlot>=KEndSlot||(aSlot&(KSlotStep-1))) return false;
  return set(0x07000000)&&set(0x08000000|aSlot)&&set(0x09000000)&&selectSave(aSave)&&set(0x0fb40000);
}

bool ncardReadGame(u32 anOffset,u32* aBuffer)
{
  return command(0xb7,anOffset,KNCardTimingGame,aBuffer,128);
}

//---- save memory. Each byte is in a word of 16 bits, the bus of it has only 8

bool ncardReadSave(u8* aData)
{
  if(!selectSave(ENCard512K)) return false; //the window works only with this one
  bool res=set(0x0d000000);
  for(u32 pos=0;res&&pos<KNCardSave;pos+=256)
  {
    res=command(0,0x08000000+pos*2,0xa9180000,nrio_scratch,128);
    for(u32 ii=0;ii<128;++ii)
    {
      aData[pos+ii*2]=nrio_scratch[ii];
      aData[pos+ii*2+1]=nrio_scratch[ii]>>16;
    }
  }
  return set(0x0d210000)&&res;
}

// The second command has to follow the first one at once
__attribute__((target("arm"),noinline)) static bool writeStripe(u32 aPos,const u8* aData)
{
  const u32 address=0x08000000+aPos*2;
  if(!nrio_wait_card_idle()) return false;
  REG_CARD_COMMAND[0]=0x87;
  REG_CARD_COMMAND[1]=address>>24;
  REG_CARD_COMMAND[2]=address>>16;
  REG_CARD_COMMAND[3]=address>>8;
  REG_CARD_COMMAND[4]=address;
  REG_CARD_COMMAND[5]=0;
  REG_CARD_COMMAND[6]=aData[0];
  REG_CARD_COMMAND[7]=0;
  REG_ROMCTRL=KSetTiming;
  if(!nrio_wait_card_data()) return false;
  (void)REG_CARD_DATA_RD;
  REG_CARD_COMMAND[0]=0x7e;
  REG_CARD_COMMAND[1]=0;
  REG_CARD_COMMAND[2]=aData[1];
  REG_CARD_COMMAND[3]=0;
  REG_CARD_COMMAND[4]=0x7e;
  REG_CARD_COMMAND[5]=0;
  REG_CARD_COMMAND[6]=aData[2];
  REG_CARD_COMMAND[7]=0;
  if(!nrio_wait_card_idle()) return false;
  REG_ROMCTRL=0xe9000000;
  for(u32 ii=0;ii<128;++ii)
  {
    const u32 value=ii<125?((u32)aData[ii+3]<<16)|0x7e:0;
    if(!nrio_wait_card_data()) return false;
    REG_CARD_DATA_RD=value;
  }
  return nrio_wait_card_idle();
}

bool ncardWriteSave(const u8* aData,const u8* aCurrent)
{
#if defined(NCARD_READONLY)
  (void)aData;(void)aCurrent;
  return false;
#else
  if(!selectSave(ENCard512K)) return false;
  bool res=set(0x0d000000);
  for(u32 pos=0;res&&pos<KNCardSave;pos+=128)
  {
    if(aCurrent&&!memcmp(aData+pos,aCurrent+pos,128)) continue;
    res=writeStripe(pos,aData+pos);
  }
  return set(0x0d210000)&&res;
#endif
}
