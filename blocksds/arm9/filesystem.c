/*
    filesystem.c - Wood's filesystem calls on top of BlocksDS

    Paths in Wood start with "fat0:/" and they are also passed to the game loader in this form.
    FatFs in BlocksDS knows the card as "fat:/", the functions wrapped by the linker translate it.
*/

#include <nds.h>
#include <nds/arm9/dldi.h>
#include <fat.h>
#include <utime.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/statvfs.h>
#include <sys/dirent.h>
#include <elm.h>

bool startup(void);
bool isInserted(void);
bool readSectors(u32 sector,u32 numSecs,void* buffer);
bool writeSectors(u32 sector,u32 numSecs,void* buffer);
bool clearStatus(void);
bool shutdown(void);

// A program which starts Wood can put its driver into the place for it (dldi), the menu uses it then. So the menu works on a card with other
// hardware too (CycloDS iEvolution). Without it the driver of Wood is used, and always for games: a dldi driver can not be put into a game
// EZ-Flash Parallel: the place is locked (pack.py), and a driver counts only if it is. The start program in the chip of this card fills every open
// place with a driver which can only read, see libioezp/README.md. N-Card has no place: only the driver of Wood protects the start of the card
static const DLDI_INTERFACE* added(void) {return (const DLDI_INTERFACE*)io_dldi_data;}
static bool own=true;

#if defined(_STORAGE_ezp)
enum {KMark=0x50414f4e}; //"NOAP", from the tool dldinoap
#else
enum {KMark=0xBF8DA5ED};
#endif
static bool isAdded(void) {return added()->magicNumber==(u32)KMark&&added()->ioInterface.ioType!=0x49444c44;} //"DLDI" - empty place
static bool addedStartup(void) {return added()->ioInterface.startup()&&added()->ioInterface.isInserted();}

static bool cardStartup(void)
{
  own=!(isAdded()&&addedStartup());
  return !own||startup();
}

static bool cardIsInserted(void) {return own?isInserted():added()->ioInterface.isInserted();}
static bool cardClearStatus(void) {return own?clearStatus():added()->ioInterface.clearStatus();}

static bool cardReadSectors(sec_t sector,sec_t numSecs,void* buffer)
{
  return own?readSectors(sector,numSecs,buffer):added()->ioInterface.readSectors(sector,numSecs,buffer);
}

static bool cardWriteSectors(sec_t sector,sec_t numSecs,const void* buffer)
{
  return own?writeSectors(sector,numSecs,(void*)buffer):added()->ioInterface.writeSectors(sector,numSecs,buffer);
}

// name of the driver somebody added, NULL if there is none. aUsed: only if the menu uses it
const char* cardAddedDriver(bool aUsed)
{
  static char name[sizeof(added()->friendlyName)+1];
  if(!isAdded()||(aUsed&&own)) return NULL;
  memcpy(name,added()->friendlyName,sizeof(name)-1);
  return name;
}

// Before the start of a game: from here on the driver of Wood is used. false - it is not for this card.
// Some drivers always start without an error, so both have to read the same
bool cardUseOwnDriver(void)
{
  if(own) return true;
  static ALIGN(32) u8 first[512],second[512];
  if(cardReadSectors(0,1,first)&&startup()&&isInserted()&&readSectors(0,1,second)&&!memcmp(first,second,512)&&0xaa55==*(u16*)(first+510)) own=true;
  else addedStartup();
  return own;
}

// driver of the card is a part of the menu, dldi patching is possible but not needed
static const DLDI_INTERFACE cardDriver=
{
  .magicNumber=0xBF8DA5ED,
  .magicString=" Chishm",
  .versionNumber=1,
  .driverSize=9,
  .allocatedSize=9,
  .friendlyName="Wood internal driver",
  .ioInterface=
  {
    .ioType=0x54494c49,
    .features=FEATURE_MEDIUM_CANREAD|FEATURE_MEDIUM_CANWRITE|FEATURE_SLOT_NDS,
    .startup=cardStartup,
    .isInserted=cardIsInserted,
    .readSectors=cardReadSectors,
    .writeSectors=cardWriteSectors,
    .clearStatus=cardClearStatus,
    .shutdown=shutdown
  }
};

// replaces the function of libnds
const DISC_INTERFACE* __wrap_dldiGetInternal(void)
{
  sysSetCardOwner(BUS_OWNER_ARM9);
  return &cardDriver.ioInterface;
}

int ELM_Mount(void)
{
  //64 KB of cache: the table of a folder with many games has to fit, it is read again for every game. Default is the free space of the driver slot, we have none
  return fatInit(16,false)?2:3;
}

void ELM_Unmount(void) {} //files are written through

static const char* fixPath(const char* path,char* buffer,size_t size)
{
  if(path&&!strncasecmp(path,"fat0:",5)&&strlen(path)<size)
  {
    memcpy(buffer,"fat",3);
    strcpy(buffer+3,path+4);
    return buffer;
  }
  return path;
}

// FatFs treats empty path as current directory, menu expects an error
#define FIXED(path,failure) if(!path||!*path) { errno=ENOENT; return failure; } char buffer[MAX_FILENAME_LENGTH+8]; const char* fixed=fixPath(path,buffer,sizeof(buffer))

int __real_open(const char* path,int flags,...);
int __wrap_open(const char* path,int flags,...)
{
  FIXED(path,-1);
  return __real_open(fixed,flags,0666);
}

int __real_stat(const char* path,struct stat* st);
int __wrap_stat(const char* path,struct stat* st)
{
  FIXED(path,-1);
  size_t length=strlen(fixed);
  if(length>5&&'/'==fixed[length-1]) //FatFs does not like "folder/"
  {
    if(fixed!=buffer) strlcpy(buffer,fixed,sizeof(buffer));
    buffer[length-1]=0;
    fixed=buffer;
  }
  else if(length&&length<=5&&!strncmp(fixed,"fat:",4))
  {
    memset(st,0,sizeof(*st));
    st->st_mode=S_IFDIR;
    return 0;
  }
  return __real_stat(fixed,st);
}

DIR* __real_opendir(const char* path);
DIR* __wrap_opendir(const char* path)
{
  FIXED(path,NULL);
  return __real_opendir(fixed);
}

int __real_unlink(const char* path);
int __real_mkdir(const char* path,mode_t mode);
int __wrap_unlink(const char* path)
{
  FIXED(path,-1);
  return __real_unlink(fixed);
}

int __wrap_mkdir(const char* path,mode_t mode)
{
  FIXED(path,-1);
  return __real_mkdir(fixed,mode);
}

int __real_rename(const char* from,const char* to);
int __wrap_rename(const char* from,const char* to)
{
  FIXED(from,-1);
  char buffer2[MAX_FILENAME_LENGTH+8];
  return __real_rename(fixed,fixPath(to,buffer2,sizeof(buffer2)));
}

int __real_utime(const char* path,const struct utimbuf* times);
int __wrap_utime(const char* path,const struct utimbuf* times)
{
  FIXED(path,-1);
  return __real_utime(fixed,times);
}

DIR_ITER* diropen(const char* path)
{
  return opendir(path);
}

int dirnext(DIR_ITER* dir,char* filename,struct stat* st)
{
  struct dirent* entry=readdir(dir);
  if(!entry) return -1;
  strcpy(filename,entry->d_name);
  if(st)
  {
    const struct libnds_dirent* extended=(const struct libnds_dirent*)entry;
    memset(st,0,sizeof(*st));
    st->st_mode=(DT_DIR==entry->d_type)?S_IFDIR:S_IFREG;
    st->st_size=extended->file_size;
    st->st_fat_attributes=extended->fat_attributes;
  }
  return 0;
}

int dirclose(DIR_ITER* dir)
{
  return closedir(dir);
}

static bool diskInfo(struct statvfs* info) {return 0==statvfs("fat:/",info);}

int ELM_ClusterSizeFromDisk(int disk,uint32_t* size)
{
  struct statvfs info;
  if(!diskInfo(&info)) return 0;
  *size=info.f_frsize;
  return 1;
}

int ELM_ClustersFromDisk(int disk,uint32_t* clusters)
{
  struct statvfs info;
  if(!diskInfo(&info)) return 0;
  *clusters=info.f_blocks;
  return 1;
}

int ELM_FreeClustersFromDisk(int disk,uint32_t* clusters)
{
  struct statvfs info;
  if(!diskInfo(&info)) return 0;
  *clusters=info.f_bfree;
  return 1;
}

// ---- cluster chains, used to build maps of big saves

static struct
{
  u32 fatStart,dataStart,perCluster,cached;
  bool fat32,ready;
#if defined(_STORAGE_ncard)
  bool fat12;
#endif
  ALIGN(4) u8 sector[512];
} volume;

static u32 get16(const u8* data) {return data[0]|(data[1]<<8);}
static u32 get32(const u8* data) {return get16(data)|(get16(data+2)<<16);}

static bool readVolume(void)
{
  if(volume.ready) return true;
  u32 start=0;
  u8* data=volume.sector;
  if(!cardReadSectors(0,1,data)) return false;
  if(memcmp(data+0x36,"FAT",3)&&memcmp(data+0x52,"FAT",3)) //partition table
  {
    start=get32(data+0x1c6);
    if(!cardReadSectors(start,1,data)) return false;
    if(memcmp(data+0x36,"FAT",3)&&memcmp(data+0x52,"FAT",3)) return false;
  }
  const u32 reserved=get16(data+14),fats=data[16],root=get16(data+17);
  u32 fatSize=get16(data+22);
  volume.fat32=(0==fatSize);
  if(volume.fat32) fatSize=get32(data+36);
  volume.perCluster=data[13];
  volume.fatStart=start+reserved;
  volume.dataStart=volume.fatStart+fats*fatSize+(root*32+511)/512;
#if defined(_STORAGE_ncard) //uDisk makes big clusters, so there are not many
  const u32 total=get16(data+19)?get16(data+19):get32(data+32);
  volume.fat12=!volume.fat32&&(total-(volume.dataStart-start))/volume.perCluster<4085;
#endif
  volume.cached=0xffffffff;
  volume.ready=true;
  return true;
}

int ELM_SectorsPerClusterFromHandle(int fildes,uint32_t* per)
{
  if(!readVolume()) return 0;
  *per=volume.perCluster;
  return 1;
}

uint32_t ELM_GetFAT(int fildes,uint32_t cluster,uint32_t* sector)
{
  if(!readVolume()) return 0;
  if(1==cluster)
  {
    struct stat st;
    if(fstat(fildes,&st)) return 0;
    cluster=st.st_ino; //first cluster
    volume.cached=0xffffffff; //table could have been changed since last file
  }
#if defined(_STORAGE_ncard)
  else if(volume.fat12)
  {
    u32 value=0;
    for(u32 ii=0;ii<2;++ii) //12 bits, can be in two sectors
    {
      const u32 position=cluster+cluster/2+ii,fatSector=volume.fatStart+position/512;
      if(volume.cached!=fatSector)
      {
        if(!cardReadSectors(fatSector,1,volume.sector)) return 0;
        volume.cached=fatSector;
      }
      value|=volume.sector[position%512]<<(8*ii);
    }
    cluster=(cluster&1)?(value>>4):(value&0xfff);
    if(cluster>=0xff8) return 0;
  }
#endif
  else
  {
    const u32 entry=volume.fat32?4:2,position=cluster*entry,fatSector=volume.fatStart+position/512;
    if(volume.cached!=fatSector)
    {
      if(!cardReadSectors(fatSector,1,volume.sector)) return 0;
      volume.cached=fatSector;
    }
    cluster=volume.fat32?(get32(volume.sector+position%512)&0x0fffffff):get16(volume.sector+position%512);
    if(cluster>=(volume.fat32?0x0ffffff8:0xfff8)) return 0;
  }
  if(cluster<2) return 0;
  *sector=volume.dataStart+(cluster-2)*volume.perCluster;
  return cluster;
}

// ---- place for a big file

// The file system takes the next free cluster after the last one it has used, so a new file fills small holes first
// and comes in many pieces. This looks for the first hole that is big enough and moves the file system to it: files
// without content take the free clusters before it. They are deleted at once, the position stays.
void ELM_FindPlace(uint32_t size)
{
  enum {KSectors=16,KSmall=4,KFiles=10};
  u32 total;
  if(!readVolume()||!ELM_ClustersFromDisk(0,&total)) return;
  const u32 clusterSize=volume.perCluster*512,need=size/clusterSize+(size%clusterSize?1:0),end=total+2;
  if(need<=KSmall) return;
  char name[]="fat:/__rpg/place0.tmp";
  int fd=open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);
  if(fd<0) return;
  struct stat st;
  const bool ok=1==write(fd,name,1)&&!fsync(fd)&&!fstat(fd,&st);
  close(fd);
  const u32 first=ok?st.st_ino:0;
  u8* table=(first>=2&&first<end)?memalign(32,KSectors*512):NULL;
  if(table)
  {
    const u32 entry=volume.fat32?4:2,perBlock=KSectors*512/entry,fatSectors=(end*entry+511)/512;
    u32 block=0xffffffff,run=0,before=0,all=0,best=0,skip=0;
    bool good=true;
    for(u32 ii=1;good&&best<need&&ii<total;++ii)
    {
      const u32 cluster=(first-2+ii)%total+2;
      if(2==cluster) run=0; //begin of the card is not next to its end
      if(cluster/perBlock!=block)
      {
        block=cluster/perBlock;
        const u32 sector=block*KSectors;
        good=cardReadSectors(volume.fatStart+sector,fatSectors-sector<KSectors?fatSectors-sector:KSectors,table);
        if(!good) break;
      }
      const u8* data=table+cluster%perBlock*entry;
      if(volume.fat32?(get32(data)&0x0fffffff):get16(data))
      {
        run=0;
        continue;
      }
      ++all;
      if(!run++) before=all-1;
      if(run>best) //the biggest one if no hole is big enough
      {
        best=run;
        skip=before;
      }
    }
    free(table);
    const u32 step=0x40000000/clusterSize;
    for(u32 ii=0,own=1;good&&skip&&ii<KFiles;++ii,own=0) //first cluster of the first file is there
    {
      name[sizeof(name)-6]='0'+ii;
      const u32 part=skip<step?skip:step;
      fd=open(name,O_WRONLY|O_CREAT,0666);
      if(fd<0) break;
      const off_t last=(off_t)(own+part)*clusterSize-1;
      good=lseek(fd,last,SEEK_SET)==last&&1==write(fd,name,1);
      close(fd);
      skip-=part;
    }
  }
  for(u32 ii=0;ii<KFiles;++ii)
  {
    name[sizeof(name)-6]='0'+ii;
    if(unlink(name)) break;
  }
}
