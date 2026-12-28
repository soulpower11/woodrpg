/*
    kernelfile.h - finds the boot file of Wood under any name

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#ifndef __KERNELFILE_H__
#define __KERNELFILE_H__

// The usual boot file of a card can be another menu, which starts Wood from a file with another name. So all boot files of Wood have a
// label with the name of the card in the last 32 bytes, see blocksds/label.py. It is never encrypted, and there can be files for more cards
#if defined(KERNEL_ID)

#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/iosupport.h>
#include <sys/stat.h>

#define KERNEL_ID_TEXT_(x) #x
#define KERNEL_ID_TEXT(x) KERNEL_ID_TEXT_(x)

static inline bool isWoodFile(const char* aName)
{
  static const char label[33]="Wood R.P.G. for " KERNEL_ID_TEXT(KERNEL_ID); //the rest is 0
  char text[32];
  int fd=open(aName,O_RDONLY);
  if(fd<0) return false;
  struct stat st;
  bool res=fstat(fd,&st)==0&&st.st_size>0x10000&&lseek(fd,st.st_size-32,SEEK_SET)>=0&&read(fd,text,32)==32&&!memcmp(text,label,32);
  close(fd);
  return res;
}

// The usual names come first, then wood.nds, then the other files in the root. NULL: no file has the label
static inline const char* findWoodFile(const char* aFirst,const char* aSecond)
{
  static char name[6+256*3];
  static bool done=false,found=false;
  if(done) return found?name:NULL;
  done=true;
  const char* const names[]={aFirst,aSecond,"fat0:/wood.nds"};
  for(size_t ii=0;ii<3&&!found;++ii) if(names[ii]) {strcpy(name,names[ii]);found=isWoodFile(name);}
  if(found) return name;
  strcpy(name,"fat0:/");
  DIR_ITER* dir=diropen("fat0:/");
  if(!dir) return NULL;
  struct stat st;
  while(!found&&dirnext(dir,name+6,&st)==0)
  {
    const char* extension=strrchr(name,'.');
    if((st.st_mode&S_IFDIR)||st.st_size>0x800000||!extension) continue; //no games: the largest boot file has 7 MB
    if(strcasecmp(extension,".nds")&&strcasecmp(extension,".dat")&&strcasecmp(extension,".sc")) continue;
    found=isWoodFile(name);
  }
  dirclose(dir);
  return found?name:NULL;
}
#endif

#endif
