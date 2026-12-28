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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/iosupport.h>
#include <sys/stat.h>

#define KERNEL_ID_TEXT_(x) #x
#define KERNEL_ID_TEXT(x) KERNEL_ID_TEXT_(x)
#define KERNEL_NAME_SIZE (6+256*3)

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

// woodLocationDspico for dspico
static inline const char* woodPathKey(void)
{
  static char key[]="woodLocation" KERNEL_ID_TEXT(KERNEL_ID);
  if(key[12]>='a') key[12]-='a'-'A';
  return key;
}

// The line "woodLocation<Card> = fat0:/..." of globalsettings.ini. The menu writes it when a launcher tells where Wood is, see main.cpp
static inline bool readWoodPath(char* aName)
{
  const char* key=woodPathKey();
  const size_t keyLength=strlen(key);
  int fd=open("fat0:/__rpg/globalsettings.ini",O_RDONLY);
  if(fd<0) return false;
  struct stat st;
  char* text=(fstat(fd,&st)==0&&st.st_size>0&&st.st_size<0x8000)?(char*)malloc(st.st_size+1):NULL;
  const int size=text?read(fd,text,st.st_size):0;
  close(fd);
  bool res=false;
  if(size>0)
  {
    text[size]=0;
    for(char* line=strtok(text,"\r\n");line&&!res;line=strtok(NULL,"\r\n"))
    {
      line+=strspn(line," \t");
      if(strncmp(line,key,keyLength)) continue;
      line+=keyLength;line+=strspn(line," \t");
      if('='!=*line) continue;
      ++line;line+=strspn(line," \t");
      size_t length=strlen(line);
      while(length&&(' '==line[length-1]||'\t'==line[length-1])) --length;
      if(length<=6||length>=KERNEL_NAME_SIZE||strncmp(line,"fat0:/",6)) break;
      memcpy(aName,line,length);aName[length]=0;
      res=true;
    }
  }
  free(text);
  return res;
}

// Can this be a boot file: extension, and no games, the largest boot file has 7 MB
static inline bool isWoodName(const char* aName,const struct stat* aStat)
{
  const char* extension=strrchr(aName,'.');
  if((aStat->st_mode&S_IFDIR)||aStat->st_size>=0x800000||!extension) return false;
  return !strcasecmp(extension,".nds")||!strcasecmp(extension,".dat")||!strcasecmp(extension,".sc");
}

// The path in globalsettings.ini comes first, then the usual names, wood.nds and the other files in the root.
// NULL: no file has the label
static inline const char* findWoodFile(const char* aFirst,const char* aSecond)
{
  static char name[KERNEL_NAME_SIZE];
  static bool done=false,found=false;
  if(done) return found?name:NULL;
  done=true;
  if(readWoodPath(name)&&isWoodFile(name)) return found=true,name;
  const char* const names[]={aFirst,aSecond,"fat0:/wood.nds"};
  for(size_t ii=0;ii<3&&!found;++ii) if(names[ii]) {strcpy(name,names[ii]);found=isWoodFile(name);}
  if(found) return name;
  strcpy(name,"fat0:/");
  DIR_ITER* dir=diropen("fat0:/");
  if(!dir) return NULL;
  struct stat st;
  while(!found&&dirnext(dir,name+6,&st)==0)
  {
    found=isWoodName(name,&st)&&isWoodFile(name);
  }
  dirclose(dir);
  return found?name:NULL;
}
#endif

#endif
