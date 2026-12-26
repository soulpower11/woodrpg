/*
    gxsync.h - 3d after a program that was stopped while it was drawing

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#ifndef __GXSYNC_H__
#define __GXSYNC_H__

#define GXSYNC_REG(a) (*(volatile unsigned int*)(0x4000000+(a)))

static inline __attribute__((always_inline)) void gxSyncWait(void)
{
  for(unsigned int ii=0;ii<0x20000&&(GXSYNC_REG(0x600)&0x8000000);++ii) ;
}

/*
A command can have up to 32 parameters. If the program is stopped between them, the first parameters of the next program
are taken for the missing ones. From then on all matrices are wrong and nothing of 3d is visible, until power off.
Geometry must have power. Interrupts of the queue are off after it, current matrices are changed.
*/
static inline __attribute__((always_inline)) void gxSync(void)
{
  GXSYNC_REG(0x600)=0x8000; //errors, no interrupts
  for(unsigned int ii=0;ii<128;++ii) GXSYNC_REG(0x400)=0; //missing parameters, then commands that do nothing. The sdk does the same
  gxSyncWait();
  // It may not be enough if registers of commands were used. One parameter more is sent until a command is seen to work
  for(unsigned int ii=0;ii<40;++ii)
  {
    GXSYNC_REG(0x440)=0;GXSYNC_REG(0x454)=0;
    GXSYNC_REG(0x440)=1;GXSYNC_REG(0x454)=0;
    GXSYNC_REG(0x46c)=0x1000;GXSYNC_REG(0x46c)=0x1000;GXSYNC_REG(0x46c)=0x2000; //scale, last value is different
    gxSyncWait();
    if(GXSYNC_REG(0x668)==0x2000) break;
    GXSYNC_REG(0x46c)=0x1000;
  }
  GXSYNC_REG(0x454)=0;
}

static inline __attribute__((always_inline)) unsigned int gxSyncVertex(unsigned int ii)
{
  // a short line near the corner of the screen: a flat polygon is counted from both sides
  GXSYNC_REG(0x48c)=0xf010f000+(ii&1)*0x40;GXSYNC_REG(0x48c)=0xf010;
  gxSyncWait();
  for(ii=0;ii<64;++ii) GXSYNC_REG(0x604);
  return GXSYNC_REG(0x604)&0xfff;
}

/*
The program can also be stopped between the vertices of a polygon. 3d of a real console hangs when the next list of
polygons starts then (emulators do not do it): the picture never changes again, and the game waits for ever. So the last
polygon has to be complete. Kind of the list can not be read, but polygons in memory are counted while vertices are sent.
The first polygons have vertices of the program, they are often outside of the screen and not counted then.
Both current matrices must be 1. Interrupts of the queue are off.
Returns 0x80|kind of the list|vertices the last polygon had<<2, or 0 if it is not known. The number of a strip is only
0 or 1: number of vertices is odd in a strip of quads.
*/
static inline __attribute__((always_inline)) unsigned int gxSyncList(int canSwap)
{
  for(;;canSwap=0)
  {
    unsigned int first=0,last=GXSYNC_REG(0x604)&0xfff;
    for(unsigned int ii=1;ii<=12;++ii) //12: nothing changes for any kind if they are not counted
    {
      const unsigned int count=gxSyncVertex(ii);
      if(count==last) continue;
      last=count;
      if(ii<4) continue;
      if(!first) {first=ii;continue;}
      const unsigned int size=ii-first; //1 and 2 - strips, 3 - triangles, 4 - quads
      if(size>4) return 0;
      if(size==3) return 0x80|(6-first)<<2; //first: 4 - 6
      if(size==4) return 0x81|(-first&3)<<2;
      return 0x81+size+(size==2?(first&1)<<2:0);
    }
    // memory for polygons is full
    if(!canSwap) return 0;
    GXSYNC_REG(0x540)=0;
    for(unsigned int ii=0;ii<8;++ii) gxSyncWait();
  }
}

// The program goes on in the middle of such a list. A strip always gets a complete polygon: vertices of the last one are
// a part of the next one, and nearly always the program was not in the middle of it
static inline __attribute__((always_inline)) void gxSyncListStart(unsigned int list)
{
  if(!(list&0x80)) return;
  GXSYNC_REG(0x500)=list&3;
  unsigned int count=(list>>2)&3;
  if(list&2) count=(list&1)?4+(count&1):3;
  for(;count;--count) {GXSYNC_REG(0x48c)=0xf010f000;GXSYNC_REG(0x48c)=0xf010;}
  gxSyncWait();
}
#endif
