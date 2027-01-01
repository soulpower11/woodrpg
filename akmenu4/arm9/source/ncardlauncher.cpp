/*
    ncardlauncher.cpp - games and saves on N-Card and its clones, see libioncard/README.md

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#if defined(_STORAGE_ncard)

#include <nds.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <elm.h>
#include <ncard.h>
#include "ncardlauncher.h"
#include "msgbox.h"
#include "progresswnd.h"
#include "language.h"
#include "systemfilenames.h"
#include "globalsettings.h"
#include <errno.h>
#include "../../../akloader/share/kernelfile.h"
#include "../../../akloader/patches/rts/rts.h"
#include "../../../akloader/patches/ncard/pages.h"
#include "statefile.h"

#define SFN_NCARD_DIR    "fat0:/DSYSTEM"
#define SFN_NCARD_RECORD "fat0:/DSYSTEM/LASTSAVE.SDB" //the same file as in XMenu, so both can be used
#define SFN_NCARD_RESCUE "fat0:/__rpg/lastsave.sav"
#define SFN_NCARD_OLD    "fat0:/__rpg/oldsave.sav" //the last save of 4 Mbit before it was replaced
#define SFN_NCARD_PAGES  "fat0:/__rpg/bigsave.sav" //changed pages of a save of 8 Mbit or more, if another menu has copied them
#define SFN_NCARD_MENU   "fat0:/__rpg/menucopy.bin" //the boot file for homebrew, see menuCopy()
#define SFN_NCARD_BANKS  "fat0:/DSYSTEM/SAVETYPE.SDB" //list of XMenu, the banks are in it

static char errorStep='-';
enum {KMenuParts=64,KRtsParts=RTS_NCARD_PARTS,KSaveParts=PAGES_MAX*PAGES_PAGE/KNCardPart,KExtraParts=KSaveParts+KMenuParts+KRtsParts+RTS_CHEAT_PARTS}; //save of 8 or 16 Mbit, 1 MB for the boot file, then the file of the in-game menu and cheats

static TLaunchResult cardError(char aStep)
{
  errorStep=aStep;
  return ELaunchCardError;
}

std::string NCardErrorCode(void)
{
  return std::string(1,errorStep)+(ncardFault()?"!":"")+" "+ncardTableStates();
}

// At the end of the save memory, if the save of the game is smaller. It is lost with the save when the battery is empty.
static const char saveMark[17]="WOOD N-CARD SAVE";
enum {KMarkPos=KNCardSave-16,KMarkMax=128*1024,KBigSave=KNCardSave*2};

namespace
{
  template<class T> class CBuffer //freed at the end, NULL without memory
  {
    public:
      CBuffer(u32 aCount): iData((T*)malloc(aCount*sizeof(T))) {}
      ~CBuffer() {free(iData);}
      operator T*(void) const {return iData;}
    private:
      CBuffer(const CBuffer&);
      T* iData;
  };
}

static void message(const std::string& aText)
{
  if(progressWnd().isVisible()) progressWnd().hide();
  akui::messageBox(NULL,"N-Card",aText,MB_OK);
}

//---- record: which file the data in the save memory belongs to
// 3 times the length of the name with the 0 at its end, 3 times its crc, 3 times the name

static u16 crc16(const u8* aData,u32 aSize)
{
  u16 crc=0xffff;
  while(aSize--)
  {
    crc^=*aData++;
    for(u32 ii=0;ii<8;++ii) crc=(crc&1)?(crc>>1)^0xa001:(crc>>1);
  }
  return crc;
}

static bool sameFile(const std::string& aFile,const u8* aData,u32 aSize);

enum TRecord {ENone,EFound,EBroken,EReadError};

static TRecord readRecord(std::string& aName)
{
  enum {KMaxSize=12+3*1024};
  aName="";
  struct stat st;
  if(stat(SFN_NCARD_RECORD,&st)) return (ENOENT==errno)?ENone:EReadError;
  CBuffer<u8> data(KMaxSize);
  int f=data?open(SFN_NCARD_RECORD,O_RDONLY):-1;
  if(f<0) return EReadError;
  const ssize_t size=read(f,data,KMaxSize);
  close(f);
  if(size<0) return EReadError;
  if(size==st.st_size) //XMenu does not always delete the file when the save is copied, it can fill it with 0
  {
    ssize_t used=0;
    while(used<size&&!data[used]) ++used;
    if(used==size) return ENone;
  }
  if(size<12) return EBroken;
  u16 lengths[3],crcs[3];
  memcpy(lengths,data,6);
  memcpy(crcs,data+6,6);
  for(u32 ii=0;ii<3;++ii)
  {
    const u32 length=lengths[ii];
    if(length<2||12+length*3>(u32)size) continue;
    for(u32 jj=0;jj<3;++jj)
    {
      const u8* name=data+12+length*jj;
      if(name[length-1]||strlen((const char*)name)!=length-1) continue;
      const u16 crc=crc16(name,length);
      if(crc!=crcs[0]&&crc!=crcs[1]&&crc!=crcs[2]) continue;
      aName=(const char*)name;
      return EFound;
    }
  }
  return EBroken;
}

extern "C" int libnds_disk_write(unsigned char aDrive,const void* aData,u32 aSector,u32 aCount); //also updates the cache. 0 is ok

// A small file which changes often. It always has 512 bytes, so only its sector is written and neither its entry in the folder nor the
// table of the disk: one block of the chip instead of 4 to 10
bool NCardWriteNote(const char* aName,const std::string& aText,char aFill)
{
  enum {KSize=512};
  if(aText.size()>KSize) return false;
  ALIGN(4) u8 data[KSize],old[KSize];
  memset(data,aFill,KSize);
  memcpy(data,aText.data(),aText.size());
  struct stat st;
  int f=stat(aName,&st)||KSize!=st.st_size?-1:open(aName,O_RDONLY);
  if(f>=0)
  {
    uint32_t sector=0;
    const bool res=read(f,old,KSize)==KSize&&ELM_GetFAT(f,1,&sector)&&sector;
    close(f);
    if(res)
    {
      if(!memcmp(old,data,KSize)) return true;
      return 0==libnds_disk_write(0,data,sector,1)&&ncardFlush()&&sameFile(aName,data,KSize);
    }
  }
  f=open(aName,O_WRONLY|O_CREAT|O_TRUNC,0666);
  if(f<0) return false;
  const bool written=write(f,data,KSize)==KSize;
  return !close(f)&&written&&ncardFlush();
}

static bool writeRecord(const std::string& aFile,bool aBig=false)
{
  std::string name=aFile.substr(5); //without fat0:
  if(aBig) name[0]='\\'; //the same as XMenu
  const u16 length=name.length()+1,crc=crc16((const u8*)name.c_str(),length);
  std::string data;
  for(u32 ii=0;ii<3;++ii) data.append((const char*)&length,2);
  for(u32 ii=0;ii<3;++ii) data.append((const char*)&crc,2);
  for(u32 ii=0;ii<3;++ii) data.append(name.c_str(),length);
  mkdir(SFN_NCARD_DIR,0777);
  if(!NCardWriteNote(SFN_NCARD_RECORD,data,0)) //or the name is long
  {
    int f=open(SFN_NCARD_RECORD,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(f<0) return false;
    const bool written=write(f,data.data(),data.size())==(ssize_t)data.size();
    if(close(f)||!written) return false;
  }
  std::string check;
  return EFound==readRecord(check)&&check==name&&ncardFlush();
}

//---- saves of 4 Mbit

// Places of the banks. Each card has its own ones, and only those which are registered are used
static bool findBanks(TNCardBanks& aBanks)
{
  memset(&aBanks,0,sizeof(aBanks));
  aBanks.pages=ncardBlockSize()/2048;
  int f=open(SFN_NCARD_BANKS,O_RDONLY);
  if(f<0) return false;
  CBuffer<u32> data(512);
  bool res=data!=NULL;
  for(ssize_t size=1;res&&size>0;)
  {
    size=read(f,data,2048);
    if(size<0) res=false;
    for(ssize_t ii=0;res&&ii+2<=size/4;ii+=2)
    {
      const u32 index=data[ii]-0xfeefab01;
      if(index>1) continue;
      if(aBanks.bank[index]) res=false; //two of the same
      aBanks.bank[index]=data[ii+1];
    }
  }
  close(f);
  if(res&&aBanks.bank[0]!=aBanks.bank[1]&&ncardBankValid(aBanks.bank[0])&&ncardBankValid(aBanks.bank[1])) return true;
  aBanks.bank[0]=aBanks.bank[1]=0;
  return false;
}

// Is the save of this game still in the card, as the game left it. Nothing has to be written then, the record is still there too
static bool saveInCard(const std::string& aSave,bool aBig,TNCardBanks& aBanks)
{
  std::string name=aSave.substr(5),record;
  if(aBig) name[0]='\\';
  if(EFound!=readRecord(record)||record!=name) return false;
  if(!aBig) return true;
  CBuffer<u8> data(KNCardSave);
  if(!data||!findBanks(aBanks)) return false;
  const TNCardBank state[2]={ncardReadBank(aBanks.bank[0],data),ncardReadBank(aBanks.bank[1],data)};
  // Exactly one half is in its bank and the other bank is empty, everything else is for NCardBackup()
  for(u32 live=0;live<2;++live) if(ENCardBankEmpty==state[live]&&ENCardBankData==state[1-live]) {aBanks.live=live;return true;}
  return false;
}

//---- save files

static bool sameFile(const std::string& aFile,const u8* aData,u32 aSize)
{
  int f=open(aFile.c_str(),O_RDONLY);
  if(f<0) return false;
  ALIGN(4) u8 buffer[2048];
  bool res=true;
  for(u32 pos=0;res&&pos<aSize;pos+=sizeof(buffer))
  {
    const u32 part=(aSize-pos<sizeof(buffer))?aSize-pos:sizeof(buffer);
    res=read(f,buffer,part)==(ssize_t)part&&!memcmp(buffer,aData+pos,part);
  }
  close(f);
  return res;
}

static bool writeFile(const std::string& aFile,const u8* aData,u32 aSize,const std::string& aTail,u32 aTotal,int aFlags)
{
  int f=open(aFile.c_str(),O_WRONLY|O_CREAT|aFlags,0666);
  if(f<0) return false;
  bool res=write(f,aData,aSize)==(ssize_t)aSize;
  if(res&&aTotal>aSize) //rest of a file which is bigger than the memory of the card
  {
    int old=open(aTail.c_str(),O_RDONLY);
    // Each change between the two files can copy a complete block of the flash memory, 256 KB. So big parts
    CBuffer<u8> buffer(KNCardSave);
    res=old>=0&&buffer&&lseek(old,aSize,SEEK_SET)==(off_t)aSize;
    for(u32 pos=aSize;res&&pos<aTotal;)
    {
      const ssize_t part=read(old,buffer,KNCardSave);
      res=part>0&&write(f,buffer,part)==part;
      pos+=part;
    }
    if(old>=0) close(old);
  }
  if(close(f)) res=false;
  struct stat st;
  return res&&!stat(aFile.c_str(),&st)&&(u32)st.st_size>=aTotal&&sameFile(aFile,aData,aSize);
}

// The old file stays until the new one is complete. aKeep: it is not deleted then, but gets this name
static bool replaceFile(const std::string& aFile,const u8* aData,u32 aSize,u32 aTotal,const char* aKeep=NULL)
{
  struct stat st;
  const std::string temp=aFile+".new";
  if(stat(aFile.c_str(),&st))
  {
    if(!writeFile(aFile,aData,aSize,"",aSize,O_TRUNC)) return false;
    unlink(temp.c_str()); //power was off between the two steps below
    return true;
  }
  if(writeFile(temp,aData,aSize,aFile,aTotal,O_TRUNC))
  {
    if(aKeep) unlink(aKeep);
    if(!(aKeep?rename(aFile.c_str(),aKeep):unlink(aFile.c_str()))&&!rename(temp.c_str(),aFile.c_str())) return true;
    return false; //the data is in the card, and maybe in the new file
  }
  unlink(temp.c_str());
  return (u32)st.st_size>=aSize&&writeFile(aFile,aData,aSize,"",aSize,0); //no space for a second file
}

// Only the changed part, in the old file. A power cut can leave a mix, so the data has to be somewhere else until this is ready
static bool updateFile(const std::string& aFile,const u8* aData,u32 aSize)
{
  int f=open(aFile.c_str(),O_RDWR);
  if(f<0) return false;
  ALIGN(4) u8 buffer[2048];
  u32 first=aSize,last=0;
  bool res=true;
  for(u32 pos=0;res&&pos<aSize;pos+=sizeof(buffer))
  {
    const u32 part=(aSize-pos<sizeof(buffer))?aSize-pos:sizeof(buffer);
    res=read(f,buffer,part)==(ssize_t)part;
    if(!res||!memcmp(buffer,aData+pos,part)) continue;
    if(first==aSize) first=pos;
    last=pos+part;
  }
  if(res&&last) res=lseek(f,first,SEEK_SET)==(off_t)first&&write(f,aData+first,last-first)==(ssize_t)(last-first);
  if(close(f)) res=false;
  return res&&sameFile(aFile,aData,aSize);
}

static bool blank(const u8* aData,u32 aSize)
{
  for(u32 ii=0;ii<aSize;++ii) if(aData[ii]!=0xff) return false;
  return true;
}

static u32 chipSize(u32 aSize)
{
  static const u32 sizes[]={512,8*1024,64*1024,128*1024};
  for(u32 ii=0;ii<sizeof(sizes)/sizeof(sizes[0]);++ii) if(aSize<=sizes[ii]) return sizes[ii];
  return KNCardSave;
}

static bool clearRecord(void)
{
  struct stat st;
  // XMenu and XuluMenu also know a sector of 0 as "nothing to do"
  if(ncardFlush()&&!stat(SFN_NCARD_RECORD,&st)&&512==st.st_size&&NCardWriteNote(SFN_NCARD_RECORD,"",0)) return true;
  if(ncardFlush()&&!unlink(SFN_NCARD_RECORD)) return ncardFlush();
  message("Could not delete "+std::string(SFN_NCARD_RECORD+6)+".");
  return false;
}

static bool rescue(const u8* aData,u32 aSize=KNCardSave)
{
  return replaceFile(SFN_NCARD_RESCUE,aData,aSize,aSize)&&clearRecord();
}

static bool readMemory(u8* aData) //two times the same
{
  CBuffer<u8> second(KNCardSave);
  for(u32 ii=0;ii<3&&second;++ii) if(ncardReadSave(aData)&&ncardReadSave(second)&&!memcmp(aData,second,KNCardSave)) return true;
  message("Can not read the save memory of the card. The save of the last game was not copied, please restart.");
  return false;
}

static bool backupBig(const std::string& aFile)
{
  TNCardBanks banks;
  CBuffer<u8> data(KBigSave);
  if(!data||!findBanks(banks))
  {
    message("The last game has a save of 4 Mbit, and its places in the card are not in "+std::string(SFN_NCARD_BANKS+6)+". The save was not copied.");
    return false;
  }
  // The bank of the half in the save memory is empty, or not complete after a power cut. If both are complete the game did not write
  // to the save memory yet
  const bool good[2]={ENCardBankData==ncardReadBank(banks.bank[0],data),ENCardBankData==ncardReadBank(banks.bank[1],data+KNCardSave)};
  if(ncardFault())
  {
    message("The card does not answer. The save of the last game was not copied, please restart.");
    return false;
  }
  const u32 live=good[0]?1:0;
  const bool memory=!good[0]||!good[1];
  if(memory&&!readMemory(data+live*KNCardSave)) return false;
  struct stat st;
  const bool exists=!stat(aFile.c_str(),&st);
  if(!good[0]&&!good[1])
  {
    if(!rescue(data,KNCardSave)) return false;
    message("A half of the save of the last game can not be read. The old save file was kept. The other half is in "+std::string(SFN_NCARD_RESCUE+6)+".");
    return true;
  }
  if(exists&&(u32)st.st_size>=KBigSave&&sameFile(aFile,data,KBigSave)) return clearRecord();
  if(exists&&memory&&blank(data+live*KNCardSave,KNCardSave))
  {
    CBuffer<u8> old(KNCardSave);
    int f=old?open(aFile.c_str(),O_RDONLY):-1;
    const bool had=f>=0&&lseek(f,live*KNCardSave,SEEK_SET)>=0&&read(f,old,KNCardSave)==KNCardSave&&!blank(old,KNCardSave);
    if(f>=0) close(f);
    if(had)
    {
      if(!rescue(data,KBigSave)) return false;
      message("The save memory of the card is empty, so the old save file was kept. Is the battery of the card empty? The data from the card is in "+std::string(SFN_NCARD_RESCUE+6)+".");
      return true;
    }
  }
  const u32 total=(exists&&(u32)st.st_size>KBigSave)?st.st_size:(u32)KBigSave;
  if(replaceFile(aFile,data,KBigSave,total,SFN_NCARD_OLD)) return clearRecord();
  message("Could not write "+aFile.substr(6)+". The save of the last game is still in the card. Make some space, then restart.");
  return false;
}

static bool backup(const TRecord record,const std::string& name)
{
  if(EReadError==record)
  {
    message("Can not read "+std::string(SFN_NCARD_RECORD+6)+". The save of the last game was not copied from the card.");
    return false;
  }
  if('\\'==name[0]) return backupBig("fat0:/"+name.substr(1));
  CBuffer<u8> data(KNCardSave);
  if(!data||!readMemory(data)) return false;
  const bool marked=!memcmp(data+KMarkPos,saveMark,16);
  if(marked) memset(data+KMarkPos,0xff,16);
  const std::string file="fat0:"+name;
  if(EBroken==record)
  {
    if(blank(data,KNCardSave)) return clearRecord();
    if(!rescue(data)) return false;
    message("The name of the last game was not readable. Its save is in "+std::string(SFN_NCARD_RESCUE+6)+".");
    return true;
  }

  struct stat st;
  const bool exists=!stat(file.c_str(),&st);
  const u32 oldSize=exists?st.st_size:0;
  u32 used=KNCardSave;
  while(used&&data[used-1]==0xff) --used;
  const u32 oldPart=(oldSize<KNCardSave)?oldSize:(u32)KNCardSave;
  if(exists&&used<=oldPart&&sameFile(file,data,oldPart)) return clearRecord();

  if(exists&&!marked)
  {
    if(!used)
    {
      if(!clearRecord()) return false;
      message("The save memory of the card is empty, so the old save file was kept. Is the battery of the card empty?");
      return true;
    }
    // Without a mark it is a save of XMenu, or the battery is empty and there is only garbage. That is in all of the memory
    u32 count=0;
    for(u32 ii=KMarkMax;ii<KNCardSave;++ii) if(data[ii]!=0xff&&data[ii]) ++count;
    if(oldSize<=KMarkMax&&count>(KNCardSave-KMarkMax)/4)
    {
      if(progressWnd().isVisible()) progressWnd().hide();
      if(ID_YES!=akui::messageBox(NULL,"N-Card","The save memory of the card looks damaged. Is its battery empty? Copy it to the save file anyway?",MB_YES|MB_NO))
      {
        if(!rescue(data)) return false;
        message("The old save file was kept. The data from the card is in "+std::string(SFN_NCARD_RESCUE+6)+".");
        return true;
      }
    }
  }

  u32 size=chipSize(used);
  if(size<oldPart) size=oldPart;
  // With the mark the save in the card is complete, and it stays there with its record until the file is checked.
  // After a power cut it is copied again, so no second file is necessary. This is much faster.
  if(exists&&marked&&oldSize>=size&&updateFile(file,data,size)) return clearRecord();
  if(replaceFile(file,data,size,(oldSize>size)?oldSize:size)) return clearRecord();
  if(!exists&&rescue(data))
  {
    message("Could not write "+name+". The save of the last game is in "+std::string(SFN_NCARD_RESCUE+6)+".");
    return true;
  }
  message("Could not write "+name+". The save of the last game is still in the card. Make some space, then restart.");
  return false;
}

static bool loadMemory(const u8* aData)
{
  CBuffer<u8> current(KNCardSave);
  for(u32 ii=0;ii<4&&current;++ii)
  {
    if(!ncardReadSave(current)) return false;
    if(!memcmp(aData,current,KNCardSave)) return true;
    if(3==ii||!ncardWriteSave(aData,current)) return false;
  }
  return false;
}

//---- saves of 8 and 16 Mbit: the save memory has the pages which the game has changed, see pages.h
// The record has the name of an own file, so other menus only copy the memory to it, and Wood can still use it later.
// XuluMenu needs the name .sav and a file which is there already

static bool pagesHeader(const u8* aData,u32& aCount,std::string& aName)
{
  u16 values[2];
  memcpy(values,aData+16,4);
  const char* name=(const char*)aData+PAGES_NAME;
  aCount=values[0]*256;
  if(memcmp(aData,PAGES_MAGIC,16)||(4096!=aCount&&PAGES_MAX!=aCount)||!memchr(name,0,PAGES_INDEX-PAGES_NAME)) return false;
  aName=name;
  return crc16((const u8*)name,aName.size()+1)==values[1];
}

static bool pagesRecord(void)
{
  std::string record;
  return EFound==readRecord(record)&&record==SFN_NCARD_PAGES+5;
}

// One part of the save file with the changed pages. aFirst and aLast: what is different, 0 - nothing
enum {KMergePart=32*1024};
static bool mergedPart(int aFile,const u8* aData,u32 aCount,u32 aPos,u8* aPart,u32& aFirst,u32& aLast)
{
  const u32 places=PAGES_PLACES(aCount),*list=(const u32*)(aData+PAGES_INDEX)+aPos/PAGES_PAGE;
  bool used=false;
  aFirst=KMergePart;aLast=0;
  for(u32 ii=0;ii<KMergePart/PAGES_PAGE;++ii) if(PAGES_VALID(list[ii],places)) used=true;
  if(!used) return true;
  if(lseek(aFile,aPos,SEEK_SET)!=(off_t)aPos||read(aFile,aPart,KMergePart)!=KMergePart) return false;
  for(u32 ii=0;ii<KMergePart/PAGES_PAGE;++ii)
  {
    if(!PAGES_VALID(list[ii],places)) continue;
    const u8* page=aData+PAGES_DATA(aCount)+(list[ii]&0xffff)*PAGES_PAGE;
    if(!memcmp(aPart+ii*PAGES_PAGE,page,PAGES_PAGE)) continue;
    memcpy(aPart+ii*PAGES_PAGE,page,PAGES_PAGE);
    if(!aLast) aFirst=ii*PAGES_PAGE&~511;
    aLast=((ii+1)*PAGES_PAGE+511)&~511;
  }
  return true;
}

// Puts the pages into the save file. After a power cut the memory still has all of them, so this can be done again. The file is only
// checked at the end: to complete a block of the chip after each part would copy it many times
static bool mergePages(const u8* aData,u32 aCount,const std::string& aFile)
{
  CBuffer<u8> part(KMergePart);
  if(!part) return false;
  bool res=true;
  for(u32 pass=0;res&&pass<2;++pass)
  {
    int f=open(aFile.c_str(),pass?O_RDONLY:O_RDWR);
    if(f<0) return false;
    for(u32 pos=0;res&&pos<aCount*PAGES_PAGE;pos+=KMergePart)
    {
      u32 first,last;
      res=mergedPart(f,aData,aCount,pos,part,first,last);
      if(!res||!last) continue;
      res=!pass&&lseek(f,pos+first,SEEK_SET)==(off_t)(pos+first)&&write(f,part+first,last-first)==(ssize_t)(last-first);
    }
    if(close(f)||!ncardFlush()) res=false;
  }
  return res;
}

static bool createPages(const std::string& aSave,u32 aSize) //makes the file as big as the chip. Empty chips have ff everywhere
{
  enum {KPart=32*1024};
  CBuffer<u8> data(KPart);
  int f=data?open(aSave.c_str(),O_RDWR|O_CREAT,0666):-1;
  if(f<0) return false;
  memset(data,0xff,KPart);
  off_t pos=lseek(f,0,SEEK_END);
  bool res=pos>=0;
  while(res&&pos<(off_t)aSize)
  {
    const ssize_t part=KPart-pos%KPart;
    res=write(f,data,part)==part;
    pos+=part;
  }
  if(close(f)) res=false;
  struct stat st;
  return res&&!stat(aSave.c_str(),&st)&&(u32)st.st_size>=aSize&&ncardFlush();
}

static bool clearPagesFile(void) //only the header, the file is used again
{
  ALIGN(4) u8 data[PAGES_INDEX];
  memset(data,0,sizeof(data));
  int f=open(SFN_NCARD_PAGES,O_RDWR);
  if(f<0) return false;
  const bool res=write(f,data,sizeof(data))==(ssize_t)sizeof(data);
  return !close(f)&&res&&ncardFlush();
}

static bool backupPages(const u8* aData,bool aMemory)
{
  u32 count;
  std::string name;
  if(!pagesHeader(aData,count,name))
  {
    if(!aMemory) return clearPagesFile();
    if(!clearRecord()) return false;
    message("The save memory of the card is empty, so the old save file was kept. Is the battery of the card empty?");
    return true;
  }
  const std::string file="fat0:"+name;
  struct stat st;
  if(stat(file.c_str(),&st)||(u32)st.st_size<count*PAGES_PAGE)
  {
    // Without the old file the changed pages are not a complete save
    if(aMemory&&(!replaceFile(SFN_NCARD_RESCUE,aData,KNCardSave,KNCardSave)||!clearRecord())) return false;
    if(!aMemory) {unlink(SFN_NCARD_RESCUE);if(rename(SFN_NCARD_PAGES,SFN_NCARD_RESCUE)) return false;}
    message("The save file "+name+" is missing or too small. The changes of the last game are in "+std::string(SFN_NCARD_RESCUE+6)+".");
    return true;
  }
  if(mergePages(aData,count,file)) return aMemory?clearRecord():clearPagesFile();
  message("Could not write "+name+". The save of the last game is still in the card, please restart.");
  return false;
}

static bool pagesInFile(void)
{
  ALIGN(4) char data[16];
  int f=open(SFN_NCARD_PAGES,O_RDONLY);
  if(f<0) return false;
  const bool res=read(f,data,16)==16&&!memcmp(data,PAGES_MAGIC,16);
  close(f);
  return res;
}

static bool backupPagesFile(void) //another menu has copied the memory to a file
{
  CBuffer<u8> data(KNCardSave);
  if(!data) return false;
  memset(data,0,KNCardSave);
  int f=open(SFN_NCARD_PAGES,O_RDONLY);
  if(f<0) return false;
  const bool res=read(f,data,KNCardSave)>=0;
  close(f);
  return res&&backupPages(data,false);
}

static bool pagesInCard(const std::string& aSave,TNCardBanks& aBanks) //as saveInCard()
{
  u32 count;
  std::string name;
  CBuffer<u8> data(KNCardSave);
  if(!pagesRecord()||!data||!readMemory(data)||!pagesHeader(data,count,name)||name!=aSave.substr(5)) return false;
  const u32* list=(const u32*)(data+PAGES_INDEX);
  aBanks.pages=count;
  aBanks.live=0;
  for(u32 ii=0;ii<count;++ii) if(PAGES_VALID(list[ii],PAGES_PLACES(count))&&aBanks.live<=(list[ii]&0xffff)) aBanks.live=(list[ii]&0xffff)+1;
  return aBanks.live<PAGES_PLACES(count)/2; //reset also makes free space again, but not each time
}

static bool loadPages(const std::string& aSave,u32 aSize,TNCardBanks& aBanks) //no page has changed
{
  const std::string name=aSave.substr(5);
  if(name.size()>=PAGES_INDEX-PAGES_NAME) return false;
  aBanks.pages=aSize/PAGES_PAGE;
  CBuffer<u8> data(KNCardSave);
  if(!data||!ncardReadSave(data)) return false;
  memset(data,0,PAGES_DATA(aBanks.pages));
  const u16 values[2]={(u16)(aBanks.pages/256),crc16((const u8*)name.c_str(),name.size()+1)};
  memcpy(data,PAGES_MAGIC,16);
  memcpy(data+16,values,4);
  memcpy(data+PAGES_NAME,name.c_str(),name.size()+1);
  return createPages(SFN_NCARD_PAGES,KNCardSave)&&loadMemory(data)&&writeRecord(SFN_NCARD_PAGES);
}

static bool keepSave=false; //the save memory still has a save which was not copied
static bool saveKept=false; //the same game starts with it, see NCardCheck()
static TNCardBanks keptBanks;

void NCardKeepSave(void)
{
  keepSave=true;
}

bool NCardBackup(void)
{
  keepSave=saveKept=false;
  std::string name;
  const TRecord record=readRecord(name);
  // Another menu can copy the memory to this file, before or just now
  const bool pages=pagesInFile();
  if(ENone==record&&!pages) return true;
  progressWnd().setTipText(LANG("progress window","processing save"));
  progressWnd().show();
  progressWnd().setPercent(0);
  bool res=true;
  if(EFound==record&&name==SFN_NCARD_PAGES+5)
  {
    CBuffer<u8> data(KNCardSave);
    res=data&&readMemory(data)&&backupPages(data,true);
  }
  else if(ENone!=record) res=backup(record,name);
  if(res&&pages) res=backupPagesFile();
  if(progressWnd().isVisible()) progressWnd().hide();
  return res;
}

//---- start of a game

static bool findParts(const std::string& aRom,u32* aSectors,u32& aCount)
{
  int f=open(aRom.c_str(),O_RDONLY);
  if(f<0) return false;
  struct stat st;
  uint32_t per=0,sector=0;
  bool res=!fstat(f,&st)&&ELM_SectorsPerClusterFromHandle(f,&per)&&per>=KNCardPart/512;
  if(res)
  {
    aCount=(st.st_size+KNCardPart-1)/KNCardPart;
    uint32_t cluster=1; //gives the first one
    for(u32 ii=0;res&&ii<aCount;)
    {
      cluster=ELM_GetFAT(f,cluster,&sector);
      res=cluster!=0;
      for(u32 pos=0;res&&pos<per&&ii<aCount;pos+=KNCardPart/512) aSectors[ii++]=sector+pos;
    }
  }
  close(f);
  return res;
}

#if defined(NCARD_READONLY)
static std::string testFiles(void) //are files still readable, and what stopped them
{
  TNCardInfo info;
  ncardInfo(&info);
  std::string res=info.sectors?"ok":"stopped";
  if(ncardFault()) res+=" (card)";
  u8 data[2];
  const std::string file=SFN_FORM_TITLE_L;
  int f=open(file.c_str(),O_RDONLY);
  if(f<0)
  {
    char text[24];
    sprintf(text,", open %d",errno);
    return res+text;
  }
  const ssize_t size=read(f,data,2);
  close(f);
  return res+(2!=size?", no read":memcmp(data,"BM",2)?", wrong data":", picture ok");
}

//---- test of the file system: are all folders and files complete. Only for FAT12 and FAT16, a card has nothing else

extern "C" bool readSectors(u32 sector,u32 numSecs,void* buffer);

namespace
{
  class CDiskTest
  {
    public:
      CDiskTest(): iFat(NULL),iUsed(NULL),iFolders(0),iFiles(0),iBad(0) {}
      ~CDiskTest() {free(iFat);free(iUsed);}
      std::string Run(void);
    private:
      u32 Get16(const u8* aData) {return aData[0]|(aData[1]<<8);}
      u32 Next(u32 aCluster)
      {
        if(!i12) return Get16(iFat+aCluster*2);
        const u32 value=Get16(iFat+aCluster+aCluster/2);
        const u32 res=(aCluster&1)?(value>>4):(value&0xfff);
        return (res>=0xff7)?(res|0xf000):res;
      }
      const char* Chain(u32 aCluster,u32& aCount);
      void Bad(const std::string& aName,const char* aReason,u32 aCluster)
      {
        if(++iBad>3) return;
        char text[32];
        sprintf(text," %s %lx",aReason,(unsigned long)aCluster);
        iText+="; "+aName+text;
      }
      bool Entries(const u8* aData,const std::string& aPath,u32 aDepth);
      void Folder(u32 aCluster,const std::string& aPath,u32 aDepth);
      u8* iFat;
      u8* iUsed;
      u32 iPer,iData,iClusters,iFolders,iFiles,iBad;
      bool i12;
      std::string iText;
  };
}

const char* CDiskTest::Chain(u32 aCluster,u32& aCount)
{
  aCount=0;
  while(aCluster<0xfff8)
  {
    if(aCluster<2||aCluster>=iClusters+2) return aCluster?"wrong":"cut off";
    if(iUsed[aCluster]) return "used twice";
    iUsed[aCluster]=1;
    ++aCount;
    aCluster=Next(aCluster);
  }
  return NULL;
}

bool CDiskTest::Entries(const u8* aData,const std::string& aPath,u32 aDepth) //one sector, false at the end of the folder
{
  for(u32 ii=0;ii<512;ii+=32)
  {
    const u8* entry=aData+ii;
    if(!entry[0]) return false;
    if(0xe5==entry[0]||0x0f==entry[11]||(entry[11]&8)||'.'==entry[0]) continue;
    std::string name=aPath+"/";
    bool valid=true;
    for(u32 jj=0;jj<11;++jj)
    {
      if(8==jj&&' '!=entry[8]) name+=".";
      if(' '!=entry[jj]) name+=(entry[jj]>' '&&entry[jj]<127)?(char)entry[jj]:'?';
      if(entry[jj]<' ') valid=false;
    }
    const u32 cluster=Get16(entry+26),size=Get16(entry+28)|(Get16(entry+30)<<16);
    if(!valid||(entry[11]&0xc0))
    {
      Bad(name,"no name",cluster);
      return false; //there is something else in this place
    }
    u32 count=0;
    const char* reason=(!size&&!cluster&&!(entry[11]&16))?NULL:Chain(cluster,count);
    if(!reason&&!(entry[11]&16)&&count!=(size+iPer*512-1)/(iPer*512)) reason="wrong size";
    if(entry[11]&16) ++iFolders; else ++iFiles;
    if(reason) Bad(name,reason,cluster);
    if((entry[11]&16)&&cluster>=2&&cluster<iClusters+2&&aDepth<8) Folder(cluster,name,aDepth+1);
  }
  return true;
}

void CDiskTest::Folder(u32 aCluster,const std::string& aPath,u32 aDepth)
{
  CBuffer<u8> data(512);
  for(u32 count=0;data&&count<64&&aCluster>=2&&aCluster<iClusters+2;++count,aCluster=Next(aCluster))
  {
    for(u32 ii=0;ii<iPer;++ii)
    {
      const u32 sector=iData+(aCluster-2)*iPer+ii;
      if(!readSectors(sector,1,data))
      {
        Bad(aPath,"can not read",sector);
        return;
      }
      if(!count&&!ii&&'.'!=data[0])
      {
        Bad(aPath,"no folder",aCluster);
        return;
      }
      if(!Entries(data,aPath,aDepth)) return;
    }
  }
}

std::string CDiskTest::Run(void)
{
  CBuffer<u8> data(512);
  if(!data||!readSectors(0,1,data)) return "can not read";
  u32 start=0;
  if(memcmp(data+0x36,"FAT",3))
  {
    start=Get16(data+0x1c6)|(Get16(data+0x1c8)<<16);
    if(!readSectors(start,1,data)) return "can not read";
  }
  const u32 fatSize=Get16(data+22),fats=data[16],root=Get16(data+17),fat=start+Get16(data+14);
  const u32 total=Get16(data+19)?Get16(data+19):(Get16(data+32)|(Get16(data+34)<<16));
  iPer=data[13];
  if(!fatSize||fatSize>256||!iPer||!fats) return "unknown format";
  iData=fat+fats*fatSize+(root+15)/16;
  iClusters=(total-(iData-start))/iPer;
  i12=iClusters<4085;
  char text[80];
  if(iClusters>fatSize*(i12?341:256)) return "wrong format";
  iFat=(u8*)malloc(fatSize*512+4);
  iUsed=(u8*)calloc(iClusters+2,1);
  if(!iFat||!iUsed) return "no memory";
  if(!readSectors(fat,fatSize,iFat)) return "can not read";
  u32 different=0;
  for(u32 ii=0;fats>1&&ii<fatSize;++ii)
  {
    if(!readSectors(fat+fatSize+ii,1,data)) return "can not read";
    if(memcmp(data,iFat+ii*512,512)) ++different;
  }
  for(u32 ii=0;ii<(root+15)/16;++ii)
  {
    if(!readSectors(fat+fats*fatSize+ii,1,data)) return "can not read";
    if(!Entries(data,"",0)) break;
  }
  sprintf(text,"%lu folders, %lu files, %lu bad, tables differ %lu",(unsigned long)iFolders,(unsigned long)iFiles,(unsigned long)iBad,(unsigned long)different);
  return text+iText;
}

void NCardTest(void)
{
#if defined(NCARD_DUALTEST)
  message("Test 5, no game starts. Select a game of more than 256 MB. Your files and saves are not changed.");
  return;
#endif
  TNCardInfo info;
  ncardInfo(&info);
  char text[256];
  sprintf(text,"Test 4, only reads. Chip %08lx, %lu pages, %lu MB, files %lx, table %lx. ",(unsigned long)info.id,(unsigned long)info.pages,
    (unsigned long)(info.sectors/2048),(unsigned long)info.files,(unsigned long)info.table);
  std::string result=text;
  result+="1: "+testFiles();
  std::string name;
  const TRecord record=readRecord(name);
  if(EFound!=record)
  {
    name=(ENone==record)?"none":(EBroken==record)?"not readable":"read error";
    struct stat st;
    if(!stat(SFN_NCARD_RECORD,&st)) //what is in the file
    {
      u8 start[12]={0};
      int f=open(SFN_NCARD_RECORD,O_RDONLY);
      ssize_t size=-1;
      if(f>=0)
      {
        size=read(f,start,sizeof(start));
        close(f);
      }
      sprintf(text,", %lu bytes:",(unsigned long)st.st_size);
      name+=text;
      for(ssize_t ii=0;ii<size;++ii)
      {
        sprintf(text,ii&1?"%02x":" %02x",start[ii]);
        name+=text;
      }
      if(size<0) name+=" error";
    }
  }
  result+=". Last save: "+name+". 2: "+testFiles();
  CBuffer<u8> data(KNCardSave),second(KNCardSave);
  const bool same=data&&second&&ncardReadSave(data)&&ncardReadSave(second)&&!memcmp(data,second,KNCardSave);
  result+=std::string(". Save memory: ")+(same?"ok":"not the same twice")+((same&&blank(data,KNCardSave))?", empty":"")+". 3: "+testFiles();
  ncardInfo(&info);
  TNCardBanks banks;
  result+=". 4 Mbit: ";
  if(!findBanks(banks)) result+="no places";
  for(u32 ii=0;ii<2&&banks.bank[ii];++ii)
  {
    static const char* const states[]={"data","empty","bad"};
    sprintf(text,ii?", %lx ":"%lx ",(unsigned long)banks.bank[ii]);
    result+=text;
    result+=states[ncardReadBank(banks.bank[ii],data)];
  }
  ncardInfo(&info);
  sprintf(text,". Read again: %lu",(unsigned long)info.retries);
  message(result+text);
  CDiskTest test;
  result="Files: "+test.Run();
  ncardInfo(&info);
  sprintf(text,". Read again: %lu, %s",(unsigned long)info.retries,info.sectors?"ok":"stopped");
  message(result+text);
}

static void testGame(const std::string& aRom)
{
  CBuffer<u32> sectors(KNCardParts);
  u32 count=0,good=0,address=0,first=0;
  const bool found=sectors&&findParts(aRom,sectors,count);
  for(u32 ii=0;found&&ii<count;++ii)
  {
    if(ncardAddress(sectors[ii],&address)) {if(!good++) first=address;}
  }
  char text[128];
  sprintf(text,"Test, games do not start. %lu of %lu parts are ok, first one at %lx.",(unsigned long)good,(unsigned long)count,(unsigned long)first);
  message(text);
}
#endif

static u32 typeSize(SAVE_TYPE aType)
{
  switch(aType)
  {
    case ST_NOSAVE: return 0;
    case ST_4K: return 512;
    case ST_64K: return 8*1024;
    case ST_512K: return 64*1024;
    case ST_1M: return 128*1024;
    case ST_2M: return 256*1024;
    case ST_4M: return KBigSave;
    case ST_8M: return 1024*1024;
    case ST_16M: return 2*1024*1024;
    default: return ~0;
  }
}

// The same as XMenu: the first two good places from 0x400000 on. Empty ones first. The other lines of the list stay
static bool createBanks(void)
{
  enum {KMaxList=64*1024};
  std::string list;
  struct stat st;
  if(!stat(SFN_NCARD_BANKS,&st))
  {
    if(st.st_size>KMaxList) return false;
    CBuffer<u32> old(st.st_size/4+1);
    int f=old?open(SFN_NCARD_BANKS,O_RDONLY):-1;
    if(f<0) return false;
    const bool res=read(f,old,st.st_size)==(ssize_t)st.st_size;
    close(f);
    if(!res) return false;
    for(s32 ii=0;ii+2<=st.st_size/4;ii+=2) if(old[ii]-0xfeefab01>1) list.append((const char*)(old+ii),8);
  }
  else if(ENOENT!=errno) return false;
  CBuffer<u8> work(KNCardSave);
  if(!work) return false;
  progressWnd().setTipText("Preparing...");
  progressWnd().show();
  u32 rows[4]={0xfeefab01,0,0xfeefab02,0},count=0;
  std::string errors;
  for(u32 pass=0;pass<2;++pass)
  {
    for(u32 bank=KNCardBankFirst;count<2&&bank<KNCardBankEnd&&!ncardFault();bank+=KNCardSave)
    {
      progressWnd().setPercent((bank-KNCardBankFirst)*100/(KNCardBankEnd-KNCardBankFirst));
      if(count&&rows[1]==bank) continue;
      if(ncardTestBank(bank,pass>0,work))
      {
        rows[1+2*count++]=bank;
        continue;
      }
      static const char* const names[]={"?","address","marked bad","used","erase","not blank","write","check"};
      u32 page;
      const u32 error=ncardBankError(&page);
      if(!pass) continue;
      char text[64];
      sprintf(text,"%s%lx %s %lu",errors.empty()?"":", ",(unsigned long)bank>>16,names[error&7],(unsigned long)page);
      errors+=text;
    }
  }
  progressWnd().hide();
  if(count<2)
  {
    message("No good places for the save: "+errors+(ncardFault()?". The card does not answer":"")+". Nothing else was changed.");
    return false;
  }
  list.append((const char*)rows,sizeof(rows));
  mkdir(SFN_NCARD_DIR,0777);
  if(replaceFile(SFN_NCARD_BANKS,(const u8*)list.data(),list.size(),list.size())) return true;
  message("The places are ready, but "+std::string(SFN_NCARD_BANKS+6)+" can not be written. Is there free space?");
  return false;
}

// Games of more than 256 MB: the card never shows the first 32 KB of a table. For the second table they are in the place of its last 32 KB.
// The code in the game reads the part before that for them, so the last 3 parts have to be the same. That is empty space in games
static bool tailFits(const std::string& aRom,u32 aSize)
{
  const u32 start=2u*KNCardPart*KNCardParts-3*KNCardPart;
  if(aSize<=start+KNCardPart) return true;
  CBuffer<u8> first(KNCardPart),other(KNCardPart);
  int f=open(aRom.c_str(),O_RDONLY);
  if(f<0) return false;
  bool res=first&&other&&aSize==start+3*KNCardPart&&lseek(f,start,SEEK_SET)==(off_t)start&&read(f,first,KNCardPart)==KNCardPart;
  for(u32 ii=0;res&&ii<2;++ii) res=read(f,other,KNCardPart)==KNCardPart&&!memcmp(first,other,KNCardPart);
  close(f);
  return res;
}

TLaunchResult NCardCheck(const std::string& aRom,const std::string& aSave,SAVE_TYPE& aType)
{
  struct stat st;
  if(stat(aRom.c_str(),&st)||!st.st_size) return cardError('8');
  if((u32)st.st_size>2u*KNCardPart*KNCardParts||!tailFits(aRom,st.st_size)) return ELaunchTooBig;
#if defined(NCARD_READONLY)
#if defined(NCARD_DUALTEST)
  NCardDual(aRom,st.st_size);
#else
  testGame(aRom);
#endif
  return ELaunchCancelled;
#endif
  const bool exists=!stat(aSave.c_str(),&st);
  if(ST_UNKNOWN==aType||ST_AUTO==aType) //only the file can tell
  {
    aType=ST_512K;
    if(exists&&512==st.st_size) aType=ST_4K;
    else if(exists&&8*1024==st.st_size) aType=ST_64K;
    else if(exists&&128*1024==st.st_size) aType=ST_1M;
    else if(exists&&st.st_size>64*1024) aType=ST_2M;
  }
  const u32 size=typeSize(aType);
  if(size>PAGES_MAX*PAGES_PAGE) return ELaunchBigSave;
  TNCardBanks banks;
  memset(&keptBanks,0,sizeof(keptBanks));
  saveKept=keepSave&&size&&exists&&(u32)st.st_size>=size&&(size>KBigSave?pagesInCard(aSave,keptBanks):saveInCard(aSave,size>KNCardSave,keptBanks));
  if(saveKept) return ELaunchRomOk;
  if(!NCardBackup()) return ELaunchCancelled; //before new banks: the save of the last game can be in them
  if(size>KBigSave) return createPages(aSave,size)?ELaunchRomOk:ELaunchNoFreeSpace;
  if(size>KNCardSave&&!findBanks(banks))
  {
    if(progressWnd().isVisible()) progressWnd().hide();
    if(ID_YES!=akui::messageBox(NULL,"N-Card","This game has a save of 4 Mbit. It needs two places of 256 KB in the reserved part of the card, outside of your files. Prepare them now? This is needed only once, do not turn off the power.",MB_YES|MB_NO)) return ELaunchCancelled;
    if(!createBanks()) return ELaunchCancelled;
    if(!findBanks(banks)) return ELaunchNoBanks;
  }
  if(!size||(exists&&(u32)st.st_size>=size)) return ELaunchRomOk;
  // new, or too small. Empty chips have ff everywhere
  CBuffer<u8> data(size>KNCardSave?KBigSave:KNCardSave);
  if(!data) return cardError('b');
  memset(data,0xff,size>KNCardSave?KBigSave:KNCardSave);
  if(exists)
  {
    int f=open(aSave.c_str(),O_RDONLY);
    if(f<0) return cardError('a');
    const bool read_=read(f,data,st.st_size)==(ssize_t)st.st_size;
    close(f);
    if(!read_) return cardError('c');
  }
  return replaceFile(aSave,data,size,size)?ELaunchRomOk:ELaunchNoFreeSpace;
}

// One half to a bank, the other one to the save memory, its bank is empty. Often one of the halves is still in its bank
static bool loadBig(const std::string& aSave,TNCardBanks& aBanks)
{
  CBuffer<u8> data(KBigSave);
  if(!data||!findBanks(aBanks)) return false;
  int f=open(aSave.c_str(),O_RDONLY);
  if(f<0) return false;
  const bool res=read(f,data,KBigSave)==KBigSave;
  close(f);
  if(!res) return false;
  TNCardBank state[2];
  bool same[2];
  {
    CBuffer<u8> current(KNCardSave);
    if(!current) return false;
    for(u32 ii=0;ii<2;++ii)
    {
      state[ii]=ncardReadBank(aBanks.bank[ii],current);
      same[ii]=ENCardBankData==state[ii]&&!memcmp(current,data+ii*KNCardSave,KNCardSave);
    }
  }
  const u32 live=(same[1]&&!same[0])?0:1,other=1-live;
  aBanks.live=live;
  if(!same[other]&&!ncardWriteBank(aBanks.bank[other],data+other*KNCardSave)) return false;
  if(!loadMemory(data+live*KNCardSave)) return false;
  if(ENCardBankEmpty!=state[live]&&!ncardEraseBank(aBanks.bank[live])) return false;
  return writeRecord(aSave,true);
}

static bool loadSave(const std::string& aSave,u32 aSize)
{
  CBuffer<u8> data(KNCardSave);
  if(!data) return false;
  memset(data,0xff,KNCardSave);
  int f=open(aSave.c_str(),O_RDONLY);
  if(f<0) return false;
  struct stat st;
  bool res=!fstat(f,&st);
  const u32 part=(st.st_size<KNCardSave)?st.st_size:(u32)KNCardSave;
  res=res&&read(f,data,part)==(ssize_t)part;
  close(f);
  if(!res) return false;
  if(aSize<=KMarkMax&&blank(data+KMarkPos,16)) memcpy(data+KMarkPos,saveMark,16);
  return loadMemory(data)&&writeRecord(aSave);
}

static bool publishGame(const u32* aMap,u32 aCount,u32* aSlots)
{
  if(aCount>KNCardParts) return ncardPublish2(aMap,aSlots);
  return (aSlots[0]=ncardPublish(aMap,aCount))!=0;
}

// Can this part of the game be used for something else: only empty space
static bool emptyParts(const std::string& aRom,u32 aFirst,u32 aEnd)
{
  CBuffer<u32> data(KNCardPart/4);
  int f=open(aRom.c_str(),O_RDONLY);
  if(f<0) return false;
  bool res=data&&lseek(f,aFirst*KNCardPart,SEEK_SET)==(off_t)(aFirst*KNCardPart);
  for(u32 part=aFirst;res&&part<aEnd;++part)
  {
    const int size=read(f,data,KNCardPart);
    if(size<=0) res=false;
    for(int ii=0;res&&ii<size/4;++ii) if(~data[ii]) res=false;
  }
  close(f);
  return res;
}

// The end of most games is empty, so the boot file can be there in the table of the game. aMap: the game, then the boot file.
// Returns the first part of it, 0: no space. aCount: parts of the game, gets bigger if the boot file is after them
static u32 menuInGame(const std::string& aRom,u32* aMap,u32& aCount,u32 aMenu)
{
  CBuffer<u32> parts(aMenu);
  if(!parts) return 0;
  memcpy(parts,aMap+aCount,aMenu*sizeof(u32));
  const bool two=aCount>KNCardParts;
  // The last 3 parts have to stay the same for games with two tables, see tailFits()
  const u32 end=two?2*KNCardParts-3:(u32)KNCardParts,last=end-aMenu;
  const u32 first=(!two&&aCount<last)?aCount:last;
  if(first<(two?KNCardParts:0)+2u) return 0;
  if(first<aCount&&!emptyParts(aRom,first,aCount<end?aCount:end)) return 0;
  const u32 tail=aMap[aCount-1];
  for(u32 ii=aCount;ii<first;++ii) aMap[ii]=tail; //tables have no empty places
  memcpy(aMap+first,parts,aMenu*sizeof(u32));
  if(aCount<first+aMenu) aCount=first+aMenu;
  return first;
}

enum {KCodeSize=RTS_CODE_PARTS*KNCardPart,KStateFirst=RTS_NCARD_PARTS-RTS_CODE_PARTS-RTS_SHARED_PARTS};

u32 NCardStateSize(void) //complete blocks for the code, also if the file starts in the middle of a block
{
  const u32 block=ncardBlockSize();
  return ((KCodeSize+block-1)/block+1)*block;
}

// Parts of both files in the order of rts.h. The code of the game gets blocks of the chip where nothing else is: the loader erases
// and writes them after the table is there, see ncardStore(). aCode: first sectors of these blocks
static bool stateParts(const std::string& aFile,u32* aParts,u32* aCode)
{
  enum {KMax=128};
  u32 sectors[KMax],count=0;
  struct stat st;
  if(aFile.empty()||0!=stat(NCARD_MENU_FILE,&st)||st.st_size!=RTS_SHARED_PARTS*KNCardPart||!findParts(NCARD_MENU_FILE,sectors,count)) return false;
  for(u32 ii=0;ii<RTS_SHARED_PARTS;++ii) aParts[ii<RTS_CODE_PART?ii:ii+RTS_CODE_PARTS]=sectors[ii];
  const u32 block=ncardBlockSize(),per=block/KNCardPart,need=(KCodeSize+block-1)/block;
  if(need>KNCardCodeBlocks) return false;
  u32 found=0;
  for(u32 pass=0;pass<4;++pass)
  {
    if(0!=stat(aFile.c_str(),&st)||st.st_size>KMax*KNCardPart||!findParts(aFile,sectors,count)||count<KStateFirst) return false;
    found=0;
    for(u32 ii=KStateFirst;ii+per<=count&&found<need;)
    {
      bool res=ncardBlockStart(sectors[ii]);
      for(u32 jj=1;res&&jj<per;++jj) res=sectors[ii+jj]==sectors[ii]+jj*(KNCardPart/512);
      if(res) aCode[found++]=sectors[ii];
      ii+=res?per:1;
    }
    if(found==need) break;
    // Many pieces on the card: more space, until there are enough complete blocks
    const off_t size=st.st_size+2*block;
    u64 total,used,space;
    if(size>KMax*KNCardPart||!getDiskSpaceInfo("fat0:/",total,used,space)||space<2*block+0x100000) return false;
    int f=open(aFile.c_str(),O_RDWR);
    if(f<0) return false;
    const bool res=lseek(f,size,SEEK_SET)==size&&!fsync(f);
    if(close(f)||!res) return false;
  }
  if(found<need) return false;
  for(u32 ii=0;ii<KStateFirst;++ii) aParts[RTS_SHARED_PARTS+RTS_CODE_PARTS+ii]=sectors[ii];
  for(u32 ii=0;ii<need;++ii)
  {
    u32 place;
    if(!ncardStateBlock(aCode[ii],&place,false)&&!ncardStateBlock(aCode[ii],&place,true)) return false; //a new file has no blocks yet
  }
  for(u32 ii=0;ii<RTS_CODE_PARTS;++ii) aParts[RTS_CODE_PART+ii]=aCode[ii/per]+ii%per*(KNCardPart/512);
  return true;
}

// Settings of the in-game menu: a file with one complete block, the game writes it again when they are changed (patches/rts/nand.c).
// Gives its address in the chip + number, 0 - not possible
static u32 menuKey=0;
u32 NCardMenuKey(void) {return menuKey;}

enum {EKeyPrepare=-1,EKeyRead=-2}; //other numbers: write this one. EKeyRead does not make the file
static u32 menuSettings(int aKey=EKeyPrepare)
{
  enum {KMax=64};
  const u32 block=ncardBlockSize(),per=block/KNCardPart;
  menuKey=0;
  if(EKeyRead!=aKey) mkdir("fat0:/__rpg/rts",0777);
  int f=open(NCARD_SETTINGS_FILE,EKeyRead==aKey?O_RDONLY:O_RDWR|O_CREAT,0666);
  if(f<0) return 0;
  u32 sectors[KMax],count,place=0;
  bool res=true;
  for(off_t size=2*block;res&&!place&&size<=KMax*KNCardPart;size+=2*block)
  {
    struct stat st;
    res=!fstat(f,&st)&&st.st_size<=KMax*KNCardPart;
    if(EKeyRead==aKey&&(!res||st.st_size<size)) break;
    if(res&&st.st_size<size)
    {
      u64 total,used,space;
      res=getDiskSpaceInfo("fat0:/",total,used,space)&&space>=size-st.st_size+0x100000&&lseek(f,size,SEEK_SET)==size&&!fsync(f);
    }
    if(!res||!findParts(NCARD_SETTINGS_FILE,sectors,count)) break;
    for(u32 ii=0;ii+per<=count;++ii)
    {
      bool whole=ncardBlockStart(sectors[ii]);
      for(u32 jj=1;whole&&jj<per;++jj) whole=sectors[ii+jj]==sectors[ii]+jj*(KNCardPart/512);
      if(!whole) continue;
      union {SRtsSettings s;u8 bytes[512];} data;
      const off_t at=ii*KNCardPart;
      if(aKey>=0) //all of the block at once, so it is complete and only erased one time
      {
        CBuffer<u8> part(KNCardPart);
        memset(&data,0,sizeof(data));
        data.s.magic=RTS_MAGIC;
        data.s.menu=aKey;
        bool done=part&&lseek(f,at,SEEK_SET)==at;
        for(u32 pos=0;done&&pos<block;pos+=KNCardPart)
        {
          memset(part,0,KNCardPart);
          if(!pos) memcpy(part,&data,sizeof(data));
          done=write(f,part,KNCardPart)==KNCardPart;
        }
        if(done&&!fsync(f)&&ncardFlush()&&ncardStateBlock(sectors[ii],&place,false)) menuKey=aKey; else place=0;
        break;
      }
      if(ncardStateBlock(sectors[ii],&place,false))
      {
        if(lseek(f,at,SEEK_SET)==at&&read(f,&data,512)==512&&RTS_MAGIC==data.s.magic&&data.s.menu<3) menuKey=data.s.menu;
      }
      else if(EKeyRead==aKey||!ncardStateBlock(sectors[ii],&place,true)) place=0; //new, or the power was gone while the game wrote it
      break;
    }
    if(ncardFault()) break;
  }
  close(f);
  return place;
}

u32 NCardReadMenuKey(void) {menuSettings(EKeyRead);return menuKey;}
bool NCardWriteMenuKey(u32 aKey) {return aKey<3&&menuSettings(aKey)!=0;}

// Finds the parts of the game and writes one table, or two. aSlots: their places, the second one can be 0
// aMenu: table with the boot file + its first part there, so a game can start Wood again without the driver. 0: not possible, or NULL
// aSave: save file for the table too, aBase: its address in the game
// aState: file of the in-game menu. aRts: the same as aMenu for it, aCode: see stateParts()
static TLaunchResult writeTables(const std::string& aRom,u32* aSlots,u32* aMenu,const std::string& aState="",u32* aRts=NULL,u32* aCode=NULL,u32 aCheatOffset=0,u32 aCheatSize=0,const std::string& aSave="",u32* aBase=NULL)
{
  enum {KHidden=2}; //the card does not show the first 32 KB of a table, only the header
  aSlots[0]=aSlots[1]=0;
  CBuffer<u32> sectors(2*KNCardParts+KExtraParts),map(2*KNCardParts+KExtraParts);
  u32 count=0;
  if(!sectors||!map) return cardError('1');
  if(!findParts(aRom,sectors,count)) return ELaunchNotAligned;
  const u32 game=count;
  u32 save=0;
  if(aBase)
  {
    struct stat st;
    if(stat(aSave.c_str(),&st)||st.st_size>KSaveParts*KNCardPart||!findParts(aSave,sectors+count,save)) return ELaunchNotAligned;
    count+=save; //these places are looked up like the ones of the game
  }
  u32 menu=0;
  if(aMenu)
  {
    *aMenu=0;
    errorStep='f';
    const char* name=findWoodFile(SFN_KERNEL,SFN_KERNEL_SECOND);
    struct stat st;
    if(name&&0==stat(name,&st)&&st.st_size<=(KMenuParts-KHidden)*KNCardPart&&!findParts(name,sectors+count,menu))
    {
      menu=0;
      errorStep='p';
    }
  }
  u32 state=0;
  if(aRts)
  {
    *aRts=0;
    if(menu&&stateParts(aState,sectors+count+menu,aCode))
    {
      state=KRtsParts;
      if(aCheatSize)
      {
        const u32 first=aCheatOffset/KNCardPart,cheats=(aCheatOffset+aCheatSize-1)/KNCardPart+1-first;
        u32 all=0;
        struct stat st;
        CBuffer<u32> parts(0!=stat(SFN_CHEATS,&st)?1:st.st_size/KNCardPart+2);
        if(!parts||cheats>RTS_CHEAT_PARTS||!findParts(SFN_CHEATS,parts,all)||first+cheats>all) return cardError('g');
        memcpy(sectors+count+menu+state,parts+first,cheats*sizeof(u32));
        state+=cheats;
      }
    }
  }
  // To look up a place can finish a write in this block, and the card can give wrong data once. So look until nothing changes.
  // It takes long for big games. Places which are the same in a table of the last start are right, they are not looked up again
  bool same=false;
  u32 known[2]={0,0};
  memset(map,0,(2*KNCardParts+KExtraParts)*sizeof(u32));
  for(u32 pass=0;pass<4&&!same;++pass)
  {
    same=true;
    const u32 moves=ncardMoves();
    for(u32 ii=0;ii<count+menu+state;++ii)
    {
      if(ii<game&&ii%KNCardParts<known[ii/KNCardParts]) continue;
      u32 address;
      if(!ncardAddress(sectors[ii],&address)) return ncardFault()?cardError(ii<count?'2':'3'):ELaunchNotAligned;
      if(address!=map[ii]) same=false;
      map[ii]=address;
    }
    if(moves!=ncardMoves())
    {
      known[0]=known[1]=0;
      same=false;
    }
    else if(!pass)
    {
      known[0]=ncardKnown(map,game<KNCardParts?game:(u32)KNCardParts);
      if(game>KNCardParts) known[1]=ncardKnown(map+KNCardParts,game-KNCardParts);
      if(ncardFault()) return cardError('2');
    }
  }
  if(!same) return cardError('4');
  const u32 extra=menu+state;
  u32 files[KMenuParts+KRtsParts+RTS_CHEAT_PARTS],parts[KHidden+KMenuParts+KRtsParts+RTS_CHEAT_PARTS]; //the boot file and the in-game menu
  memcpy(files,map+count,extra*sizeof(u32));
  count=game;
  const u32 tail=map[count-1];
  u32 inGame=state?menuInGame(aRom,map,count,save+menu+state):0;
  u32 own=0,ownMenu=0,ownRts=0; //parts of another table, for what has no place in the game
  if(inGame) state=inGame+save+menu; //its first part
  else
  {
    if(menu) inGame=menuInGame(aRom,map,count,save+menu);
    if(menu&&!inGame)
    {
      ownMenu=KHidden;
      own=menu;
      memcpy(parts+KHidden,files,menu*sizeof(u32));
    }
    if(state)
    {
      ownRts=KHidden+own;
      memcpy(parts+ownRts,files+menu,state*sizeof(u32));
      own+=state;
    }
    state=0;
  }
  if(aBase)
  {
    const u32 first=inGame?inGame:menuInGame(aRom,map,count,save);
    if(!first||count>KNCardParts) return ELaunchBigSave; //no place for it
    *aBase=first*KNCardPart;
    if(inGame) inGame+=save;
  }
  if(own)
  {
    for(u32 ii=0;ii<KHidden;++ii) parts[ii]=parts[KHidden];
    own+=KHidden;
  }
  // The card can have only one good place for a table. The game gets it, and it is not written at each start
  const bool found=ncardKeepMenu(parts,own);
  if(ncardFault()) return cardError('5');
  if(count>KNCardParts)
  {
    for(u32 ii=count;ii<2*KNCardParts;++ii) map[ii]=tail; //after the end of the file. Tables have no empty places
    map[2*KNCardParts-2]=map[KNCardParts]; //see tailFits()
    map[2*KNCardParts-1]=map[KNCardParts+1];
  }
  if(!publishGame(map,count,aSlots))
  {
    if(!found||ncardFault()) return cardError('6');
    ncardKeepMenu(NULL,0);
    if(!publishGame(map,count,aSlots)) return cardError('7');
  }
  if(inGame) *aMenu=aSlots[inGame/KNCardParts]+inGame%KNCardParts;
  if(state) *aRts=aSlots[state/KNCardParts]+state%KNCardParts;
  if(own)
  {
    ncardKeep(aSlots);
    const u32 slot=ncardPublish(parts,own); //0: only the way back and the in-game menu do not work
    if(ncardFault()) return cardError('9');
    if(slot)
    {
      if(ownMenu) *aMenu=slot+ownMenu;
      if(ownRts) *aRts=slot+ownRts;
    }
    else errorStep='t';
  }
  return ELaunchRomOk;
}

#if defined(NCARD_DUALTEST)
bool NCardTables(const std::string& aRom,u32* aSlots)
{
  return ELaunchRomOk==writeTables(aRom,aSlots,NULL);
}
#endif

TLaunchResult NCardPrepare(const std::string& aRom,const std::string& aSave,SAVE_TYPE aType,bool aReset,bool aMenu,u32 aCheatOffset,u32 aCheatSize)
{
  TNCardSave chip=ENCard512K;
  if(ST_4K==aType) chip=ENCard4K;
  else if(ST_1M==aType||ST_2M==aType||ST_4M==aType||ST_8M==aType||ST_16M==aType) chip=ENCard2M;
  TNCardBanks banks;
  memset(&banks,0,sizeof(banks));
  if(saveKept) banks=keptBanks;
  else if(ST_4M==aType)
  {
    if(!loadBig(aSave,banks)) return ELaunchRestoreFail;
  }
  else if(typeSize(aType)>KBigSave)
  {
    if(!loadPages(aSave,typeSize(aType),banks)) return ELaunchRestoreFail;
  }
  else if(ST_NOSAVE!=aType&&!loadSave(aSave,typeSize(aType))) return ELaunchRestoreFail;
  u32 slots[2],menu=0,rts=0,code[KNCardCodeBlocks]={0};
  std::string state;
  // RTS_CHEATS_OFF is only for the menu. Too much for the table: the menu says that there are none
  if(aCheatSize&&(aCheatOffset%KNCardPart+aCheatSize+KNCardPart-1)/KNCardPart>RTS_CHEAT_PARTS) aCheatOffset=aCheatSize=0;
  if(aReset&&aMenu)
  {
    const u32 settings=menuSettings();
    if(ncardFault()) return cardError('s');
    state=NCardStateFile(aRom,aCheatOffset,aCheatSize,settings);
  }
  const TLaunchResult result=writeTables(aRom,slots,aReset?&menu:NULL,state,&rts,code,aCheatOffset,aCheatSize,aSave,typeSize(aType)>KBigSave?banks.bank:NULL);
  if(ELaunchRomOk!=result) return result;
  if(aReset&&!menu)
  {
    if(progressWnd().isVisible()) progressWnd().hide();
    akui::messageBox(NULL,"N-Card","You can not go back to the menu from this game with the hotkey. The game works. To hide this message, turn off \"Reset in Game\" for it. Code: "+NCardErrorCode(),MB_OK);
  }
  else if(aReset&&aMenu&&!rts)
  {
    if(progressWnd().isVisible()) progressWnd().hide();
    akui::messageBox(NULL,"N-Card","The in-game menu does not work with this game. The game works. To hide this message, turn off \"In-Game Menu\" for it. Code: "+NCardErrorCode(),MB_OK);
  }
  *(u32*)KNCardParamSlot=slots[0];
  *(u32*)KNCardParamSlot2=slots[1];
  *(u32*)KNCardParamMenu=menu;
  *(u32*)KNCardParamRts=rts;
  memcpy((void*)KNCardParamCode,code,sizeof(code));
  *(u32*)KNCardParamSave=chip;
  *(TNCardBanks*)KNCardParamBanks=banks;
  return ELaunchRomOk;
}

//---- the way back from homebrew

// Copy of the boot file in blocks of the chip which have nothing else. A homebrew can write files, and the driver moves a complete block
// then. If a part of the boot file is in it, the table does not fit any more. This file is only written after an update of Wood
static bool menuCopy(const char* aName,u32 aSize,u32* aParts,u32& aCount)
{
  const u32 block=ncardBlockSize(),per=block/KNCardPart,need=(aSize+block-1)/block;
  CBuffer<u8> data(block),old(block);
  int f=data&&old?open(SFN_NCARD_MENU,O_RDWR|O_CREAT,0666):-1;
  if(f<0) return false;
  u32 places[KMenuParts]; //numbers of parts in the file
  u32 found=0;
  CBuffer<u32> sectors(4*KMenuParts);
  for(u32 pass=0;sectors&&pass<5&&found<need;++pass)
  {
    struct stat st;
    if(fsync(f)||fstat(f,&st)||(u32)st.st_size>4*KMenuParts*KNCardPart) break;
    const u32 size=(need+pass)*block;
    if(pass&&(u32)st.st_size<size) //more space, until there are enough complete blocks in it
    {
      u64 total,used,space;
      if(size>4*KMenuParts*KNCardPart||!getDiskSpaceInfo("fat0:/",total,used,space)||space<(u64)(size-st.st_size)+0x100000) break;
      if(lseek(f,size,SEEK_SET)!=(off_t)size||fsync(f)) break;
    }
    u32 count=0;
    found=0;
    if(!findParts(SFN_NCARD_MENU,sectors,count)) continue;
    for(u32 ii=0;ii+per<=count&&found<need;)
    {
      bool res=ncardBlockStart(sectors[ii]);
      for(u32 jj=1;res&&jj<per;++jj) res=sectors[ii+jj]==sectors[ii]+jj*(KNCardPart/512);
      if(res) places[found++]=ii;
      ii+=res?per:1;
    }
  }
  int from=found==need?open(aName,O_RDONLY):-1;
  bool res=from>=0;
  for(u32 ii=0;res&&ii<need;++ii)
  {
    const off_t place=places[ii]*KNCardPart;
    const u32 size=ii+1<need?block:aSize-ii*block;
    memset(data,0xff,block);
    res=read(from,data,size)==(ssize_t)size;
    if(res&&(lseek(f,place,SEEK_SET)!=place||read(f,old,block)!=(ssize_t)block||memcmp(data,old,block)))
    {
      res=lseek(f,place,SEEK_SET)==place&&write(f,data,block)==(ssize_t)block&&!fsync(f)
        &&lseek(f,place,SEEK_SET)==place&&read(f,old,block)==(ssize_t)block&&!memcmp(data,old,block);
    }
  }
  if(from>=0) close(from);
  if(close(f)) res=false;
  if(!res) return false;
  aCount=(aSize+KNCardPart-1)/KNCardPart;
  for(u32 ii=0;ii<aCount;++ii) aParts[ii]=sectors[places[ii/per]+ii%per];
  return ncardFlush();
}

// The same as in bootloader.s: arm9 and arm7 as they are read, in sectors
static bool menuSum(const char* aName,u32& aSum)
{
  int f=open(aName,O_RDONLY);
  if(f<0) return false;
  u32 header[16],data[128];
  bool res=read(f,header,sizeof(header))==(ssize_t)sizeof(header);
  aSum=0;
  for(u32 ii=8;res&&ii<16;ii+=4) //offset, start, target, size
  {
    res=lseek(f,header[ii],SEEK_SET)==(off_t)header[ii];
    for(s32 rest=header[ii+3];res&&rest>0;rest-=sizeof(data))
    {
      memset(data,0xff,sizeof(data));
      res=read(f,data,sizeof(data))>0;
      for(u32 jj=0;res&&jj<128;++jj) aSum=((aSum>>1)|(aSum<<31))+data[jj];
    }
  }
  close(f);
  return res;
}

void NCardHomebrew(void)
{
  enum {KHidden=2}; //see writeTables()
  *(u32*)KNCardParamMenu=0;
#if !defined(NCARD_READONLY)
  const char* name=findWoodFile(SFN_KERNEL,SFN_KERNEL_SECOND);
  struct stat st;
  u32 sum,count=0,sectors[KMenuParts],parts[KMenuParts];
  if(!name||stat(name,&st)||!st.st_size||st.st_size>(KMenuParts-KHidden)*KNCardPart||!menuSum(name,sum)) return;
  // Without space for the copy it works too, as long as the homebrew writes nothing near the boot file
  if(!menuCopy(name,st.st_size,sectors,count)&&!findParts(name,sectors,count)) return;
  bool same=false;
  memset(parts,0,sizeof(parts));
  for(u32 pass=0;pass<4&&!same;++pass) //to look up a place can finish a write
  {
    same=true;
    for(u32 ii=0;ii<count;++ii)
    {
      u32 address;
      if(!ncardAddress(sectors[ii],&address)) return;
      if(address!=parts[ii+KHidden]) same=false;
      parts[ii+KHidden]=address;
    }
  }
  if(!same) return;
  for(u32 ii=0;ii<KHidden;++ii) parts[ii]=parts[KHidden];
  ncardKeepMenu(NULL,0);
  const u32 slot=ncardPublish(parts,count+KHidden);
  if(!slot||ncardFault()) return;
  *(u32*)KNCardParamSum=sum;
  *(u32*)KNCardParamMenu=slot+KHidden;
#endif
}

#endif
