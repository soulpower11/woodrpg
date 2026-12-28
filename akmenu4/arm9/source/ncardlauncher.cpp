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

#define SFN_NCARD_DIR    "fat0:/DSYSTEM"
#define SFN_NCARD_RECORD "fat0:/DSYSTEM/LASTSAVE.SDB" //the same file as in XMenu, so both can be used
#define SFN_NCARD_RESCUE "fat0:/__rpg/lastsave.sav"

// At the end of the save memory, if the save of the game is smaller. It is lost with the save when the battery is empty.
static const char saveMark[17]="WOOD N-CARD SAVE";
enum {KMarkPos=KNCardSave-16,KMarkMax=128*1024};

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

static bool writeRecord(const std::string& aFile)
{
  const std::string name=aFile.substr(5); //without fat0:
  const u16 length=name.length()+1,crc=crc16((const u8*)name.c_str(),length);
  std::string data;
  for(u32 ii=0;ii<3;++ii) data.append((const char*)&length,2);
  for(u32 ii=0;ii<3;++ii) data.append((const char*)&crc,2);
  for(u32 ii=0;ii<3;++ii) data.append(name.c_str(),length);
  mkdir(SFN_NCARD_DIR,0777);
  int f=open(SFN_NCARD_RECORD,O_WRONLY|O_CREAT|O_TRUNC,0666);
  if(f<0) return false;
  const bool written=write(f,data.data(),data.size())==(ssize_t)data.size();
  if(close(f)||!written) return false;
  std::string check;
  return EFound==readRecord(check)&&check==name&&ncardFlush();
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

// The old file stays until the new one is complete
static bool replaceFile(const std::string& aFile,const u8* aData,u32 aSize,u32 aTotal)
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
    if(!unlink(aFile.c_str())&&!rename(temp.c_str(),aFile.c_str())) return true;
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
  if(ncardFlush()&&!unlink(SFN_NCARD_RECORD)) return ncardFlush();
  message("Could not delete "+std::string(SFN_NCARD_RECORD+6)+".");
  return false;
}

static bool rescue(const u8* aData)
{
  return replaceFile(SFN_NCARD_RESCUE,aData,KNCardSave,KNCardSave)&&clearRecord();
}

static bool backup(const TRecord record,const std::string& name)
{
  if(EReadError==record)
  {
    message("Can not read "+std::string(SFN_NCARD_RECORD+6)+". The save of the last game was not copied from the card.");
    return false;
  }
  if('\\'==name[0]) //save in two parts, the second one is in a place which only this menu knows
  {
    message("The last game was started with XMenu and has a save of 4 Mbit. Start XMenu once, it has to copy this save.");
    return false;
  }
  CBuffer<u8> data(KNCardSave),second(KNCardSave);
  bool read=false;
  for(u32 ii=0;ii<3&&!read&&data&&second;++ii) read=ncardReadSave(data)&&ncardReadSave(second)&&!memcmp(data,second,KNCardSave);
  if(!read)
  {
    message("Can not read the save memory of the card. The save of the last game was not copied, please restart.");
    return false;
  }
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

bool NCardBackup(void)
{
  std::string name;
  const TRecord record=readRecord(name);
  if(ENone==record) return true;
  progressWnd().setTipText(LANG("progress window","processing save"));
  progressWnd().show();
  progressWnd().setPercent(0);
  const bool res=backup(record,name);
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
  TNCardInfo info;
  ncardInfo(&info);
  char text[256];
  sprintf(text,"Test 3, only reads. Chip %08lx, %lu pages, %lu MB, files %lx, table %lx. ",(unsigned long)info.id,(unsigned long)info.pages,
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
    default: return ~0;
  }
}

TLaunchResult NCardCheck(const std::string& aRom,const std::string& aSave,SAVE_TYPE& aType)
{
  struct stat st;
  if(stat(aRom.c_str(),&st)||!st.st_size) return ELaunchCardError;
  if((u32)st.st_size>(u32)KNCardPart*KNCardParts) return ELaunchTooBig;
#if defined(NCARD_READONLY)
  testGame(aRom);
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
  if(size>KNCardSave) return ELaunchBigSave;
  if(!NCardBackup()) return ELaunchCancelled;
  if(!size||(exists&&(u32)st.st_size>=size)) return ELaunchRomOk;
  // new, or too small. Empty chips have ff everywhere
  CBuffer<u8> data(KNCardSave);
  if(!data) return ELaunchCardError;
  memset(data,0xff,KNCardSave);
  if(exists)
  {
    int f=open(aSave.c_str(),O_RDONLY);
    if(f<0) return ELaunchCardError;
    const bool read_=read(f,data,st.st_size)==(ssize_t)st.st_size;
    close(f);
    if(!read_) return ELaunchCardError;
  }
  return replaceFile(aSave,data,size,size)?ELaunchRomOk:ELaunchNoFreeSpace;
}

static bool loadSave(const std::string& aSave,u32 aSize)
{
  CBuffer<u8> data(KNCardSave),current(KNCardSave);
  if(!data||!current) return false;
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
  for(u32 ii=0;ii<4;++ii)
  {
    if(!ncardReadSave(current)) return false;
    if(!memcmp(data,current,KNCardSave)) return writeRecord(aSave);
    if(3==ii||!ncardWriteSave(data,current)) return false;
  }
  return false;
}

TLaunchResult NCardPrepare(const std::string& aRom,const std::string& aSave,SAVE_TYPE aType)
{
  TNCardSave chip=ENCard512K;
  if(ST_4K==aType) chip=ENCard4K;
  else if(ST_1M==aType||ST_2M==aType) chip=ENCard2M;
  CBuffer<u32> sectors(KNCardParts),map(KNCardParts);
  u32 count=0;
  if(!sectors||!map) return ELaunchCardError;
  if(ST_NOSAVE!=aType&&!loadSave(aSave,typeSize(aType))) return ELaunchRestoreFail;
  if(!findParts(aRom,sectors,count)) return ELaunchNotAligned;
  // To look up a place can finish a write in this block. So look until nothing changes
  bool same=false;
  memset(map,0,KNCardParts*sizeof(u32));
  for(u32 pass=0;pass<4&&!same;++pass)
  {
    same=true;
    for(u32 ii=0;ii<count;++ii)
    {
      u32 address;
      if(!ncardAddress(sectors[ii],&address)) return ncardFault()?ELaunchCardError:ELaunchNotAligned;
      if(address!=map[ii]) same=false;
      map[ii]=address;
    }
  }
  const u32 slot=same?ncardPublish(map,count):0;
  if(!slot) return ELaunchCardError;
  *(u32*)KNCardParamSlot=slot;
  *(u32*)KNCardParamSave=chip;
  return ELaunchRomOk;
}

#endif
