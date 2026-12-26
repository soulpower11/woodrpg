/*
    cheatundo.cpp - original code of a game at the places where its cheats write. The in-game menu puts it back when
    a cheat is turned off or a state with other cheats is loaded.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include <nds.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <vector>
#include <algorithm>
#include "systemfilenames.h"
#include "cheatundo.h"
#include "../../../akloader/patches/rts/rts.h"

namespace
{
struct SWrite {u32 address,width,value,pos;};
typedef std::vector<SRtsUndo> TUndo;

bool Read(int aFile,u32 aPos,void* aTo,u32 aSize) {return lseek(aFile,aPos,SEEK_SET)==(off_t)aPos&&read(aFile,aTo,aSize)==(ssize_t)aSize;}

// Codes that write to a fixed place. The order of the list is the same as in cheats.c of the in-game menu
void Parse(const u8* aData,u32 aSize,std::vector<SWrite>& aList)
{
  #define WORD(p) (*(const u32*)(aData+(p)))
  u32 pos=0;
  while(pos<aSize&&aData[pos]) ++pos;
  pos=(pos+4)&~3;
  if(pos+40>aSize) return;
  const u32 all=WORD(pos)&0x0fffffff;
  pos+=36;
  for(u32 ii=0;ii<all&&pos+4<=aSize;)
  {
    u32 items=1;
    if((WORD(pos)>>28)&1)
    {
      items=WORD(pos)&0x00ffffff;
      pos+=4;
      for(u32 jj=0;jj<2;++jj) {while(pos<aSize&&aData[pos]) ++pos;++pos;}
      pos=(pos+3)&~3;
      ++ii;
    }
    for(;items&&pos+4<=aSize;--items,++ii)
    {
      const u32 next=pos+((WORD(pos)&0x00ffffff)+1)*4;
      u32 code=pos+4;
      for(u32 jj=0;jj<2;++jj) {while(code<aSize&&aData[code]) ++code;++code;}
      code=(code+3)&~3;
      if(code+4<=aSize&&next<=aSize)
      {
        u32 lines=WORD(code)>>1;
        code+=4;
        bool moved=false; //offset register is used
        for(;lines&&code+8<=next;--lines,code+=8)
        {
          const u32 first=WORD(code),second=WORD(code+4),type=first>>28,address=first&0x0fffffff;
          if(type<=2)
          {
            const u32 width=type==0?4:type==1?2:1;
            if(!moved&&!(address&(width-1)))
            {
              SWrite w={address,width,type==0?second:type==1?second&0xffff:second&0xff,pos};
              aList.push_back(w);
            }
          }
          else if(0xb==type||0xd3==(first>>24)||0xdc==(first>>24)) moved=true;
          else if(0xd2==(first>>24)) moved=false;
          else if(0xe==type) //data
          {
            const u32 skip=(second+7)>>3;
            if(skip>=lines) break;
            if(!moved&&!(address&3)) for(u32 jj=0;jj+4<=second;jj+=4)
            {
              SWrite w={address+jj,4,WORD(code+8+jj),pos};
              aList.push_back(w);
            }
            lines-=skip;code+=skip*8;
          }
        }
      }
      pos=next;
    }
  }
  #undef WORD
}

// Reads a program, unpacks it in place. aPacked - size in the file, 0 - it is not packed
u8* ReadProgram(int aFile,u32 aOffset,u32 aSize,u32 aPacked,u32& aResult)
{
  u32 extra=0,header=0;
  if(aPacked)
  {
    if(aPacked<8||aPacked>aSize) return NULL;
    u32 tail[2];
    if(!Read(aFile,aOffset+aPacked-8,tail,8)) return NULL;
    header=tail[0];extra=tail[1];
    if(!extra) aPacked=0;
  }
  if(aSize+extra>0x280000) return NULL;
  u8* data=(u8*)malloc(aSize+extra+4);
  if(!data) return NULL;
  if(!Read(aFile,aOffset,data,aSize)) {free(data);return NULL;}
  aResult=aSize;
  if(!aPacked) return data;
  const u32 packed=header&0x00ffffff,skip=header>>24;
  if(packed>aPacked||skip>packed) {free(data);return NULL;}
  const u32 end=aPacked-packed;
  s32 from=aPacked-skip,to=aPacked+extra;
  bool ok=true;
  while(ok&&to>(s32)end&&from>(s32)end)
  {
    const u32 flags=data[--from];
    for(u32 bit=0x80;bit&&from>(s32)end&&to>(s32)end;bit>>=1)
    {
      if(flags&bit)
      {
        if(from-2<(s32)end) {ok=false;break;}
        const u32 value=(data[from-1]<<8)|data[from-2];
        from-=2;
        u32 length=(value>>12)+3;
        const u32 distance=(value&0xfff)+3;
        for(;length&&to>(s32)end;--length)
        {
          --to;
          if(to+distance>=aPacked+extra) {ok=false;break;}
          data[to]=data[to+distance];
        }
        if(!ok) break;
      }
      else data[--to]=data[--from];
    }
  }
  if(!ok) {free(data);return NULL;}
  aResult=aPacked+extra;
  return data;
}

// Remembers what is in the program at the places of cheats
void Compare(const u8* aData,u32 aStart,u32 aSize,u32 aSkip,bool anOverlay,const std::vector<SWrite>& aList,TUndo& aResult)
{
  for(size_t ii=0;ii<aList.size()&&aResult.size()<RTS_UNDO_COUNT;++ii)
  {
    const SWrite& w=aList[ii];
    if(w.address<aStart+aSkip||w.address+w.width>aStart+aSize||w.address>=0x02400000) continue;
    const u32 pos=w.address-aStart;
    u32 original=0;
    memcpy(&original,aData+pos,w.width);
    if(original==w.value) continue;
    SRtsUndo u={w.address|(w.width==4?0:w.width<<28),w.value,original,w.pos,0};
    if(anOverlay)
    {
      // other programs can be at the same place, one more word shows if it is this one
      const u32 check=(pos&~3)+8;
      if(check+4>aSize) continue;
      u.address|=RTS_UNDO_CHECK;
      memcpy(&u.check,aData+check,4);
    }
    aResult.push_back(u);
  }
}

void Collect(int aRom,const std::vector<SWrite>& aList,TUndo& aResult)
{
  u32 header[0x58/4];
  if(!Read(aRom,0,header,sizeof(header))) return;
  const u32 offset=header[0x20/4],start=header[0x28/4],size=header[0x2c/4];
  if(start<0x02000000||size<0x4000||size>0x380000) return;
  // place of the packed end is in the parameters of the program, they are in the first part
  u32 packed=0;
  {
    const u32 part=0x1000;
    std::vector<u32> data(part/4);
    if(Read(aRom,offset,&data[0],part))
      for(u32 ii=8;ii+1<part/4;++ii) if(0xdec00621==data[ii]&&0x2106c0de==data[ii+1]) {if(data[ii-2]>start) packed=data[ii-2]-start;break;}
  }
  u32 result;
  u8* data=ReadProgram(aRom,offset,size,packed,result);
  if(data)
  {
    Compare(data,start,result,0x800,false,aList,aResult);
    free(data);
  }
  const u32 table=header[0x50/4],count=header[0x54/4]/32,fat=header[0x48/4];
  if(!table||count>1000) return;
  std::vector<u32> overlays(count*8);
  if(!count||!Read(aRom,table,&overlays[0],count*32)) return;
  for(u32 ii=0;ii<count;++ii)
  {
    const u32* o=&overlays[ii*8];
    bool used=false;
    for(size_t jj=0;jj<aList.size()&&!used;++jj) used=aList[jj].address>=o[1]&&aList[jj].address<o[1]+o[2];
    if(!used) continue;
    u32 place[2];
    if(!Read(aRom,fat+o[6]*8,place,8)||place[1]<=place[0]) continue;
    const u32 length=place[1]-place[0],pack=((o[7]>>24)&1)?(o[7]&0x00ffffff):0;
    u8* data=ReadProgram(aRom,place[0],pack?std::min(length,pack):length,pack,result);
    if(!data) continue;
    Compare(data,o[1],std::min(result,o[2]),0,true,aList,aResult);
    free(data);
  }
}
}

bool WriteCheatUndo(int aFile,const std::string& aRomPath,u32 aCheatOffset,u32 aCheatSize)
{
  union {SRtsUndoHeader h;u32 sector[128];} head;
  if(!Read(aFile,RTS_UNDO_SECTOR*512,&head,512)) return false;
  int cheats=aCheatSize?open(SFN_CHEATS,O_RDONLY):-1;
  int rom=cheats<0?-1:open(aRomPath.c_str(),O_RDONLY);
  SRtsUndoHeader key;
  memset(&key,0,sizeof(key));
  key.magic=RTS_UNDO_MAGIC;
  if(rom>=0)
  {
    key.cheatFile=lseek(cheats,0,SEEK_END);
    key.cheatStart=aCheatOffset;key.cheatSize=aCheatSize;
    key.romSize=lseek(rom,0,SEEK_END);
    Read(rom,0x15c,&key.romCrc,4);
  }
  key.count=head.h.count;
  const bool same=0==memcmp(&key,&head.h,sizeof(key))&&head.h.count<=RTS_UNDO_COUNT;
  TUndo undo;
  std::vector<u8> data;
  if(rom>=0&&aCheatSize<0x100000)
  {
    data.resize((aCheatSize+7)&~3);
    if(!Read(cheats,aCheatOffset,&data[0],aCheatSize)) data.clear();
  }
  if(same&&key.count)
  {
    undo.resize(key.count);
    for(u32 ii=0,left=key.count;left;++ii)
    {
      const u32 part=std::min<u32>(left,RTS_UNDO_IN_SECTOR);
      if(!Read(aFile,(RTS_UNDO_SECTOR+1+ii)*512,&undo[ii*RTS_UNDO_IN_SECTOR],part*sizeof(SRtsUndo))) {undo.clear();break;}
      left-=part;
    }
  }
  else if(!same&&data.size())
  {
    std::vector<SWrite> list;
    Parse(&data[0],aCheatSize,list);
    if(list.size()) Collect(rom,list,undo);
  }
  if(cheats>=0) close(cheats);
  if(rom>=0) close(rom);
  // which cheats are on now
  for(size_t ii=0;ii<undo.size();++ii)
  {
    const u32 pos=undo[ii].pos&~RTS_UNDO_ON;
    undo[ii].pos=pos|((pos+4<=data.size()&&(*(const u32*)&data[pos]>>24))?RTS_UNDO_ON:0);
  }
  for(size_t ii=0,sector=0;ii<undo.size();ii+=RTS_UNDO_IN_SECTOR,++sector)
  {
    union {SRtsUndo undo[RTS_UNDO_IN_SECTOR];u32 sector[128];} part;
    memset(&part,0,sizeof(part));
    memcpy(part.undo,&undo[ii],std::min<u32>(undo.size()-ii,RTS_UNDO_IN_SECTOR)*sizeof(SRtsUndo));
    const u32 pos=(RTS_UNDO_SECTOR+1+sector)*512;
    if(lseek(aFile,pos,SEEK_SET)!=(off_t)pos||write(aFile,&part,512)!=512) return false;
  }
  if(same&&undo.size()==key.count) return true;
  memset(&head,0,sizeof(head));
  key.count=undo.size();
  head.h=key;
  return lseek(aFile,RTS_UNDO_SECTOR*512,SEEK_SET)==RTS_UNDO_SECTOR*512&&write(aFile,&head,512)==512;
}
