/*
    nodma.h - can a game read without DMA? For the menu and the settings of Wood Loader

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __NODMA_H__
#define __NODMA_H__

#include <fcntl.h>
#include <unistd.h>

// Only games with a SDK before 5, see DmaOff() of the loader. The version is in front of a fixed value near the start of the
// game, which is never packed. Very old games do not have it there
static bool canTurnDmaOff(const char* aGame)
{
  static unsigned int code[128];
  int f=open(aGame,O_RDONLY);
  if(f<0) return false;
  unsigned int start=0,last=0;
  bool res=lseek(f,0x20,SEEK_SET)==0x20&&read(f,&start,4)==4&&lseek(f,start,SEEK_SET)==(off_t)start;
  for(unsigned int ii=0,found=0;res&&!found&&ii<32;++ii) // 16 KB
  {
    const int size=read(f,code,sizeof(code))/4;
    if(size<=0) {res=ii;break;}
    for(int jj=0;jj<size;++jj)
    {
      if(0xdec00621==code[jj]) {found=1;res=(last>>24)<5;break;}
      last=code[jj];
    }
  }
  close(f);
  return res;
}
#endif
