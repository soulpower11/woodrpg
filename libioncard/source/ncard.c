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
#include "../nrio/ftl/zone_math.h"
#include "../nrio/nand/page.h"
#include "../nrio/card/bus.h"
#include "../nrio/card/fifo.h"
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
  nrio_cached_logical_page=~0u; //the chip forgets its page. The next file read would get wrong data, and the code of the data can miss that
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

static u32 moves;

u32 ncardMoves(void) {return moves;}

bool ncardAddress(u32 aSector,u32* anAddress)
{
  if(!nrio_lookup_mapped_sector(aSector,anAddress)) return false;
#if !defined(NCARD_READONLY)
  // A block here can be unfinished: the start of it is new, the rest is still in the old block. The driver would move the rest with a
  // later write, so let it finish now.
  if(nrio_pending_logical_block!=0xff)
  {
    if(nrio_flush_block()||nrio_bus_fault) return false;
    ++moves;
    nrio_cached_logical_page=~0u;
    if(!nrio_lookup_mapped_sector(aSector,anAddress)) return false;
  }
#endif
  // The start is at a multiple of 16 KB, so all of the part is in one block. If the last sector fits, all of them do
  u32 last;
  return validAddress(*anAddress)&&nrio_lookup_mapped_sector(aSector+KNCardPart/512-1,&last)&&last==*anAddress+KNCardPart-512;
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

u32 ncardKnown(const u32* aMap,u32 aCount)
{
  u32 best=0;
  nrio_use_stock_map_transfers(true);
  for(u32 slot=KFirstSlot;slot<KEndSlot&&best<aCount;slot+=KSlotStep)
  {
    u32 pos=0;
    for(bool same=true;same&&pos<aCount;)
    {
      if((same=readPage(slot+pos*4,tablePage,tableSpare)))
      {
        u32 ii=0;
        for(;ii<KPageWords&&pos<aCount&&tablePage[ii]==aMap[pos];++ii) ++pos;
        same=ii==KPageWords;
      }
    }
    if(pos>best) best=pos;
  }
  nrio_use_stock_map_transfers(false);
  nrio_cached_logical_page=~0u; //other page is selected in the chip
  return nrio_bus_fault?0:best;
}

#if !defined(NCARD_READONLY) || defined(NCARD_DUALTEST)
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

static bool writePages(u32 aSlot,const u32* aMap,u32 aCount)
{
  for(u32 pos=0;pos<aCount;pos+=KPageWords)
  {
    for(u32 ii=0;ii<KPageWords;++ii) tablePage[ii]=pos+ii<aCount?aMap[pos+ii]:0;
    memset(tableSpare,0xff,sizeof(tableSpare));
    nrio_set_nand_address(aSlot+pos*4);
    for(u32 ii=0;ii<4&&!nrio_bus_fault;++ii) nrio_write_nand_sector_raw((const u8*)(tablePage+ii*128),ii);
    nrio_finish_nand_write(tableSpare);
    if(nrio_bus_fault||nrio_decode_nand_status()) return false;
  }
  return true;
}

static char states[9];

static bool state(u32 aBlock,u32 aBlockSize,char aState)
{
  states[(aBlock-KFirstSlot)/aBlockSize]=aState;
  return aState=='k';
}

// aSecond: another table for the same block, in the next slot. Can be NULL
static bool writeTable(u32 aBlock,u32 aBlockSize,const u32* aMap,u32 aCount,const u32* aSecond)
{
  if(!usable(aBlock)) return state(aBlock,aBlockSize,'b');
  nrio_set_nand_address(aBlock);
  nrio_erase_nand_block();
  if(nrio_bus_fault||nrio_decode_nand_status()) return state(aBlock,aBlockSize,'e');
  for(u32 pos=0;pos<aBlockSize;pos+=KPage)
  {
    if(!readPage(aBlock+pos,tablePage,tableSpare)||!empty(tablePage,KPageWords)||!empty(tableSpare,KSpareWords)) return state(aBlock,aBlockSize,'n');
  }
  if(!writePages(aBlock,aMap,aCount)||(aSecond&&!writePages(aBlock+KSlotStep,aSecond,aCount))) return state(aBlock,aBlockSize,'w');
  return state(aBlock,aBlockSize,sameTable(aBlock,aMap,aCount)&&(!aSecond||sameTable(aBlock+KSlotStep,aSecond,aCount))?'k':'v');
}
#endif

static bool mapValid(const u32* aMap,u32 aCount)
{
  const u32 block=nrio_pages_per_block*KPage;
  // only the area for tables is ever written here
  if(!nrio_sector_capacity||(block!=0x20000&&block!=0x40000)||nrio_nand_data_base<KEndSlot||nrio_block_table_address<KEndSlot) return false;
  if(!aCount) return false;
  for(u32 ii=0;ii<aCount;++ii) if(!validAddress(aMap[ii])) return false;
  return true;
}

static u32 kept[3]; //tables which are not overwritten: menu, game

static u32 find(const u32* aMap,u32 aCount,const u32* aSecond)
{
  const u32 block=nrio_pages_per_block*KPage;
  for(u32 slot=KFirstSlot;slot<KEndSlot;slot+=aSecond?block:(u32)KSlotStep)
  {
    if(sameTable(slot,aMap,aCount)&&(!aSecond||sameTable(slot+KSlotStep,aSecond,aCount))) return slot;
    if(nrio_bus_fault) return 0;
  }
  return 0;
}

// aSecond: see writeTable()
static u32 publish(const u32* aMap,u32 aCount,const u32* aSecond)
{
  const u32 same=find(aMap,aCount,aSecond);
  if(same||nrio_bus_fault) return same;
#if !defined(NCARD_READONLY) || defined(NCARD_DUALTEST)
  const u32 block=nrio_pages_per_block*KPage;
  const u32 blocks=(KEndSlot-KFirstSlot)/block;
  u32 tried=0;
  memset(states,0,sizeof(states));
  memset(states,'-',blocks);
  for(u32 ii=0;ii<blocks;++ii) //empty ones first
  {
    const u32 slot=KFirstSlot+ii*block;
    for(u32 jj=0;jj<3;++jj)
    {
      if(slot!=(kept[jj]&~(block-1))) continue;
      tried|=1<<ii;
      state(slot,block,'m');
    }
    if(tried&(1<<ii)) continue;
    if(!readPage(slot,tablePage,tableSpare)) return 0;
    if(!empty(tablePage,KPageWords)||!empty(tableSpare,KSpareWords)) continue;
    tried|=1<<ii;
    if(writeTable(slot,block,aMap,aCount,aSecond)) return slot;
    if(nrio_bus_fault) return 0;
  }
  const u32 start=aMap[0]/KNCardPart; //not always the same one, each write wears the chip
  for(u32 ii=0;ii<blocks;++ii)
  {
    const u32 index=(start+ii)%blocks,slot=KFirstSlot+index*block;
    if(tried&(1<<index)) continue;
    if(writeTable(slot,block,aMap,aCount,aSecond)) return slot;
    if(nrio_bus_fault) return 0;
  }
#endif
  return 0;
}

u32 ncardPublish(const u32* aMap,u32 aCount)
{
  nrio_use_stock_map_transfers(true);
  const u32 result=(aCount<=KNCardParts&&mapValid(aMap,aCount))?publish(aMap,aCount,NULL):0;
  nrio_use_stock_map_transfers(false);
  nrio_cached_logical_page=~0u; //other page is selected in the chip
  return result;
}

void ncardKeep(const u32* aSlots)
{
  kept[1]=aSlots[0];
  kept[2]=aSlots[1];
}

bool ncardKeepMenu(const u32* aMap,u32 aCount)
{
  kept[0]=kept[1]=kept[2]=0;
  if(!aCount) return false;
  nrio_use_stock_map_transfers(true);
  if(mapValid(aMap,aCount)) kept[0]=find(aMap,aCount,NULL);
  nrio_use_stock_map_transfers(false);
  nrio_cached_logical_page=~0u; //other page is selected in the chip
  return kept[0]!=0;
}

const char* ncardTableStates(void)
{
#if !defined(NCARD_READONLY) || defined(NCARD_DUALTEST)
  return states;
#else
  return "";
#endif
}

bool ncardPublish2(const u32* aMap,u32* aSlots)
{
  const u32* second=aMap+KNCardParts;
  aSlots[0]=aSlots[1]=0;
  nrio_use_stock_map_transfers(true);
  if(mapValid(aMap,2*KNCardParts))
  {
    if(nrio_pages_per_block*KPage==2*KSlotStep) //both are in one block, so there is only one erase
    {
      aSlots[0]=publish(aMap,KNCardParts,second);
      if(aSlots[0]) aSlots[1]=aSlots[0]+KSlotStep;
    }
    else
    {
      aSlots[0]=publish(aMap,KNCardParts,NULL);
      kept[1]=aSlots[0]; //the second one must not overwrite it
      if(aSlots[0]) aSlots[1]=publish(second,KNCardParts,NULL);
      kept[1]=0;
      if(aSlots[1]&&!sameTable(aSlots[0],aMap,KNCardParts)) aSlots[1]=0;
    }
  }
  nrio_use_stock_map_transfers(false);
  nrio_cached_logical_page=~0u; //other page is selected in the chip
  return aSlots[1]!=0;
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

static bool selectTable(u32 aSlot)
{
  return set(0x07000000)&&set(0x08000000|aSlot)&&set(0x09000000)&&set(0x0fb40000);
}

bool ncardSelect(u32 aSlot) {return selectTable(aSlot);}

// Compares some places of both tables with the flash memory. Chips can have single wrong bits, a wrong table gives something else
bool ncardCheckTables(const u32* aSlots)
{
  static const u16 parts[]={2,1000,8191,KNCardParts-3,KNCardParts-2,KNCardParts-1};
  enum {KCount=sizeof(parts)/sizeof(parts[0])};
  static u32 good[2][KCount][128];
  for(u32 half=0;half<2;++half)
  {
    if(aSlots[half]<KFirstSlot||aSlots[half]>=KEndSlot||(aSlots[half]&(KSlotStep-1))) return false;
    for(u32 ii=0;ii<KCount;++ii)
    {
      if(!readPage(aSlots[half]+(parts[ii]*4&~(KPage-1)),tablePage,tableSpare)) return false;
      const u32 address=tablePage[parts[ii]&(KPageWords-1)];
      if(!validAddress(address)||!readPage(address,tablePage,tableSpare)) return false;
      memcpy(good[half][ii],tablePage,512);
    }
  }
  nrio_cached_logical_page=~0u;
  for(u32 pass=0;pass<4;++pass)
  {
    if(!selectTable(aSlots[pass&1])) return false;
    for(u32 ii=0;ii<KCount;++ii)
    {
      if(!ncardReadGame(parts[ii]*KNCardPart,tablePage)) return false;
      u32 bits=0;
      for(u32 jj=0;jj<128;++jj) for(u32 value=tablePage[jj]^good[pass&1][ii][jj];value;value&=value-1) ++bits;
      if(bits>8) return false;
    }
  }
  return true;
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

//---- banks

bool ncardBankValid(u32 aBank)
{
  const u32 block=nrio_pages_per_block*KPage;
  return nrio_sector_capacity&&(block==0x20000||block==0x40000)&&nrio_nand_data_base>=KNCardBankEnd&&nrio_block_table_address>=KNCardBankEnd&&
    aBank>=KNCardBankFirst&&aBank<KNCardBankEnd&&!(aBank&(KNCardSave-1));
}

static void bankSpare(const u8* aPage,u8* aSpare) //the same as XMenu
{
  memset(aSpare,0xff,KSpareWords*4);
  aSpare[0]=aSpare[2]=0x55;
  aSpare[1]=aSpare[3]=0xaa;
  aSpare[7]=aSpare[11]=aSpare[15]=0;
  for(u32 ii=0;ii<4;++ii,aSpare+=16)
  {
    nrio_fifo_ecc(aPage+ii*512,aSpare+8);
    memcpy(aSpare+4,aSpare+8,3);
    memcpy(aSpare+12,aSpare+8,3);
  }
}

static u32 bankError,bankErrorPage;

static bool failed(u32 anError,u32 aPos)
{
  bankError=anError;
  bankErrorPage=aPos/KPage;
  return false;
}

u32 ncardBankError(u32* aPage)
{
  *aPage=bankErrorPage;
  return bankError;
}

// Chips with more than one bit in a cell can have single wrong bits after they were erased. The code for the data repairs them later,
// one for each 512 bytes. XMenu accepts them too
static bool blankPage(const u32* aData,const u32* aSpare)
{
  for(u32 part=0;part<5;++part)
  {
    const u32* data=part<4?aData+part*128:aSpare;
    u32 bits=0;
    for(u32 ii=0;ii<(part<4?128:KSpareWords);++ii) for(u32 value=~data[ii];value;value&=value-1) ++bits;
    if(bits>1) return false;
  }
  return true;
}

static TNCardBank readBankPage(u32 anAddress,u8* aData)
{
  TNCardBank res=ENCardBankBad;
  for(u32 pass=0;pass<4&&ENCardBankBad==res;++pass)
  {
    ALIGN(4) u8 good[KSpareWords*4];
    if(!readPage(anAddress,(u32*)aData,tableSpare)) return ENCardBankBad;
    if(blankPage((u32*)aData,tableSpare)) return ENCardBankEmpty;
    const u8* spare=(const u8*)tableSpare;
    if((tableSpare[0]&0xffff)!=0xaa55) continue;
    bankSpare(aData,good);
    res=ENCardBankData;
    for(u32 ii=0;ii<4;++ii) //three times the same code, one can be wrong
    {
      const u8* own=spare+ii*16;
      const u8* code=!memcmp(own+4,own+12,3)?own+4:own+8;
      if(nrio_correct_ecc(code,good+ii*16+8,aData+ii*512)>2) res=ENCardBankBad;
    }
  }
  return res;
}

TNCardBank ncardReadBank(u32 aBank,u8* aData)
{
  if(!ncardBankValid(aBank)) return ENCardBankBad;
  TNCardBank res=ENCardBankBad;
  for(u32 pos=0;pos<KNCardSave;pos+=KPage)
  {
    const TNCardBank page=readBankPage(aBank+pos,aData+pos);
    if(pos&&page!=res) res=ENCardBankBad;
    else res=page;
    if(ENCardBankBad==res) break;
  }
  nrio_cached_logical_page=~0u;
  return res;
}

bool ncardEraseBank(u32 aBank)
{
#if defined(NCARD_READONLY)
  (void)aBank;
  return false;
#else
  if(!ncardBankValid(aBank)) return failed(ENCardBankAddress,0);
  nrio_cached_logical_page=~0u;
  for(u32 pos=0;pos<KNCardSave;pos+=nrio_pages_per_block*KPage)
  {
    nrio_set_nand_address(aBank+pos);
    nrio_erase_nand_block();
    if(nrio_bus_fault||nrio_decode_nand_status()) return failed(ENCardBankErase,pos);
  }
  for(u32 pos=0;pos<KNCardSave;pos+=KPage)
  {
    bool res=false;
    for(u32 pass=0;!res&&pass<4&&!nrio_bus_fault;++pass) res=readPage(aBank+pos,tablePage,tableSpare)&&blankPage(tablePage,tableSpare);
    if(!res) return failed(ENCardBankBlank,pos);
  }
  return true;
#endif
}

bool ncardWriteBank(u32 aBank,const u8* aData)
{
#if defined(NCARD_READONLY)
  (void)aBank;(void)aData;
  return false;
#else
  if(!ncardEraseBank(aBank)) return false;
  for(u32 pos=0;pos<KNCardSave;pos+=KPage)
  {
    memcpy(tablePage,aData+pos,KPage);
    bankSpare((const u8*)tablePage,(u8*)tableSpare);
    nrio_set_nand_address(aBank+pos);
    for(u32 ii=0;ii<4&&!nrio_bus_fault;++ii) nrio_write_nand_sector_raw((const u8*)(tablePage+ii*128),ii);
    nrio_finish_nand_write(tableSpare);
    if(nrio_bus_fault||nrio_decode_nand_status()) return failed(ENCardBankProgram,pos);
  }
  for(u32 pos=0;pos<KNCardSave;pos+=KPage)
  {
    bool res=false;
    for(u32 pass=0;!res&&pass<4&&!nrio_bus_fault;++pass) res=ENCardBankData==readBankPage(aBank+pos,(u8*)tablePage)&&!memcmp(tablePage,aData+pos,KPage);
    if(!res) return failed(ENCardBankVerify,pos);
  }
  return true;
#endif
}

bool ncardTestBank(u32 aBank,bool aUsed,u8* aWork)
{
  bankError=ENCardBankOk;
  if(!ncardBankValid(aBank)) return failed(ENCardBankAddress,0);
  for(u32 pos=0;pos<KNCardSave;pos+=nrio_pages_per_block*KPage)
  {
    for(u32 page=0;page<2*KPage;page+=KPage) //mark of the factory: 0, and nothing else is in the page. Or everything is 0
    {
      if(!readPage(aBank+pos+page,tablePage,tableSpare)) return failed(ENCardBankVerify,pos+page);
      if(tableSpare[0]&0xff) continue;
      u32 zero=0;
      for(u32 ii=0;ii<KSpareWords;++ii) zero|=tableSpare[ii];
      if(!zero||((tableSpare[0]|0xff)==~0u&&empty(tableSpare+1,KSpareWords-1))) return failed(ENCardBankMarked,pos+page);
    }
  }
  if(!aUsed&&ENCardBankEmpty!=ncardReadBank(aBank,aWork)) return failed(ENCardBankUsed,0);
  for(u32 pass=0;pass<2;++pass)
  {
    u32 value=0x12345678;
    for(u32 ii=0;ii<KNCardSave/4;++ii)
    {
      value=value*1664525+1013904223;
      ((u32*)aWork)[ii]=pass?~value:value;
    }
    if(!ncardWriteBank(aBank,aWork)) return false;
  }
  return ncardEraseBank(aBank);
}

//---- a block of a file

u32 ncardBlockSize(void) {return nrio_pages_per_block*KPage;}

static bool sameBlock(u32 anAddress,const u8* aData,u32 aSize)
{
  for(u32 pos=0;pos<aSize;pos+=KPage)
  {
    if(ENCardBankData!=readBankPage(anAddress+pos,(u8*)tablePage)||memcmp(tablePage,aData+pos,aSize-pos<KPage?aSize-pos:(u32)KPage)) return false;
  }
  return true;
}

bool ncardStore(u32 aSector,const void* aData,u32 aSize)
{
#if defined(NCARD_READONLY)
  (void)aSector;(void)aData;(void)aSize;
  return false;
#else
  const u32 block=ncardBlockSize();
  const u8* data=(const u8*)aData;
  u32 address,last;
  if(!aSize||aSize>block||!nrio_lookup_mapped_sector(aSector,&address)||!validAddress(address)||((address-nrio_nand_data_base)&(block-1))) return false;
  if(!nrio_lookup_mapped_sector(aSector+block/512-1,&last)||last!=address+block-512||nrio_pending_logical_block!=0xff) return false;
  nrio_cached_logical_page=~0u;
  if(sameBlock(address,data,aSize)) return true;
  if(nrio_bus_fault||!readPage(address,tablePage,tableSpare)) return false;
  const u8* old=(const u8*)tableSpare;
  const u8 marker=old[7]==old[15]?old[7]:old[11]; //number of the block in the file system, three times. One can be wrong
  if((tableSpare[0]&0xffff)!=0xaa55||marker!=nrio_block_in_zone((aSector+nrio_sector_base)/(block/512),nrio_current_zone)) return false;
  nrio_set_nand_address(address);
  nrio_erase_nand_block();
  bool res=!nrio_bus_fault&&!nrio_decode_nand_status();
  // All pages get the number, also after an error: without it the block would be missing in the file system
  for(u32 pos=0;pos<block&&!nrio_bus_fault;pos+=KPage)
  {
    memset(tablePage,0xff,KPage);
    if(pos<aSize) memcpy(tablePage,data+pos,aSize-pos<KPage?aSize-pos:(u32)KPage);
    u8* spare=(u8*)tableSpare;
    bankSpare((const u8*)tablePage,spare);
    spare[7]=spare[11]=spare[15]=marker;
    nrio_set_nand_address(address+pos);
    for(u32 ii=0;ii<4&&!nrio_bus_fault;++ii) nrio_write_nand_sector_raw((const u8*)(tablePage+ii*128),ii);
    nrio_finish_nand_write(tableSpare);
    if(nrio_bus_fault||nrio_decode_nand_status()) res=false;
  }
  return res&&sameBlock(address,data,aSize);
#endif
}

bool ncardBlockStart(u32 aSector)
{
  return nrio_sector_capacity&&!((aSector+nrio_sector_base)&(ncardBlockSize()/512-1));
}

static bool stateBlock(u32 aSector,u32* aPlace)
{
  const u32 block=ncardBlockSize();
  u32 last;
  if(!ncardAddress(aSector,aPlace)||(*aPlace&(block-1))||!nrio_lookup_mapped_sector(aSector+block/512-1,&last)||last!=*aPlace+block-512) return false;
  const u8 number=nrio_block_in_zone((aSector+nrio_sector_base)/(block/512),nrio_current_zone);
  nrio_cached_logical_page=~0u;
  for(u32 ii=0;ii<2;++ii) //the first page and the last one tell that a block is complete
  {
    const u8* spare=(const u8*)tableSpare;
    if(!readPage(*aPlace+(ii?block-KPage:0),tablePage,tableSpare)||(tableSpare[0]&0xffff)!=0xaa55) return false;
    if(number!=(spare[7]==spare[15]?spare[7]:spare[11])) return false;
  }
  *aPlace|=number;
  return true;
}

bool ncardStateBlock(u32 aSector,u32* aPlace,bool aWrite)
{
  if(!ncardBlockStart(aSector)) return false;
#if !defined(NCARD_READONLY)
  if(aWrite)
  {
    const u32 pages=nrio_pages_per_block;
    for(u32 ii=0;ii<pages;++ii)
    {
      memset(tablePage,0,KPage);
      if(!nrio_ftl_write((aSector<<9)+ii*KPage,tablePage,KPage)) return false;
    }
    if(!ncardFlush()) return false;
  }
#else
  (void)aWrite;
#endif
  return stateBlock(aSector,aPlace);
}
