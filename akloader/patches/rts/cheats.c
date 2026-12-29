/*
    cheats.c - list of cheats in the game. It is read from usrcheat.dat, selection is written there on OK.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "ui.h"

// Items of the list in WORK: place in the file and flags
#define F_FOLDER   0x80000000u
#define F_INSIDE   0x40000000u
#define F_ON       0x20000000u
#define F_CHANGED  0x10000000u
#define F_OPEN     0x08000000u
#define F_ONE      0x04000000u // only one of the folder
#define F_WAS      0x02000000u // on when the window was opened
#define POS(v) ((v)&0x01ffffffu)
#define ITEMS (WORK_SIZE/4-160)
#define ROWS 9

#define map (*(union {SRtsCheats c;u32 sector[128];}*)(WORK+ITEMS)) //only needed here
static u32 pageSector;
#define page (driver+128) //free in the menu, the first half is for cheatsUndo
static u32 count;

#ifdef CARD_READONLY
// The data is in the table of the game, and nothing can be written. What is on is after the table of cheats, at the end of its memory:
// count and places, backwards. So the choice is there until the game ends
#define CHOICE_MAGIC 0x43484f49
#undef readCard
#define readCard(s,p) readSector(RTS_CHEAT_DATA+(s)-((info.cheatStart>>9)&~31),p)
static u32 place(u32 sector) {return sector;}
#else
static u32 place(u32 sector) //of usrcheat.dat on the card
{
  u32 ii=map.c.runs;
  while(--ii&&sector<map.c.run[ii].file) ;
  return map.c.run[ii].card+sector-map.c.run[ii].file;
}
#endif

static u32 byte(u32 pos)
{
  if(pos>=info.cheatSize) return 0;
  pos+=info.cheatStart;
  if((pos>>9)!=pageSector) {pageSector=pos>>9;readCard(place(pageSector),page);}
  return ((const u8*)page)[pos&511];
}

static u32 word(u32 pos)
{
  if(!((pos+info.cheatStart)&3)&&byte(pos)+1) return page[((pos+info.cheatStart)&511)>>2];
  return byte(pos)|(byte(pos+1)<<8)|(byte(pos+2)<<16)|(byte(pos+3)<<24);
}

static u32 skip(u32 pos) {while(byte(pos)) ++pos;return pos+1;}
static u32 align(u32 pos) {return (pos+3)&~3;}

static void parse(void)
{
  u32 pos=align(skip(0));
  const u32 all=word(pos)&0x0fffffff;
  pos+=36;count=0;
  for(u32 ii=0;ii<all&&pos<info.cheatSize&&count<ITEMS;)
  {
    u32 items=1,inside=0,header=word(pos);
    if((header>>28)&1)
    {
      items=header&0x00ffffff;inside=F_INSIDE;
      WORK[count++]=pos|F_FOLDER|((header>>24)==0x11?F_ONE:0);
      pos=align(skip(skip(pos+4)));
      ++ii;
    }
    for(;items&&pos<info.cheatSize&&count<ITEMS;--items,++ii)
    {
      header=word(pos);
      WORK[count++]=pos|inside|((header>>24)?F_ON:0);
      pos+=((header&0x00ffffff)+1)*4;
    }
  }
}

// next row that is visible, or -1
static s32 step(s32 ii,s32 way)
{
  while(1)
  {
    ii+=way;
    if(ii<0||ii>=(s32)count) return -1;
    if(!(WORK[ii]&F_INSIDE)) return ii;
    s32 jj=ii;
    while(!(WORK[jj]&F_FOLDER)) --jj;
    if(WORK[jj]&F_OPEN) return ii;
  }
}

static void select(s32 ii)
{
  const u32 v=WORK[ii];
  if(v&F_FOLDER) {WORK[ii]=v^F_OPEN;return;}
  if((v&F_INSIDE)&&!(v&F_ON))
  {
    s32 jj=ii;
    while(!(WORK[jj]&F_FOLDER)) --jj;
    if(WORK[jj]&F_ONE) while(++jj<(s32)count&&(WORK[jj]&F_INSIDE)) if(WORK[jj]&F_ON) WORK[jj]=(WORK[jj]&~F_ON)|F_CHANGED;
  }
  WORK[ii]=(v^F_ON)|F_CHANGED;
}

static void draw(s32 top,s32 on)
{
  s32 ii=top;
  fill(SCREEN,2,25,252,ROWS*15,theme.formBody);
  for(s32 row=0;row<ROWS&&ii>=0;++row,ii=step(ii,1))
  {
    char* const name=(char*)(WORK+ITEMS+128); //64 bytes, for one row or note
    const s32 y=26+row*15,x=(WORK[ii]&F_INSIDE)?28:17;
    const u32 v=WORK[ii],color=ii==on?theme.listHigh:theme.listText;
    if(ii==on) bar(2,y-1,252,15,theme.listBar1,theme.listBar2,100);
    u32 jj=0;
    for(;jj<64-1;++jj) if(!(name[jj]=byte(POS(v)+4+jj))) break;
    name[jj]=0;
    text(x+2,y+1,name,color,252);
    if(v&F_FOLDER)
    {
      frame(5,y+2,9,9,color);
      fill(SCREEN,5,y+6,9,1,color);
      if(!(v&F_OPEN)) fill(SCREEN,9,y+2,1,9,color);
    }
    else if(v&F_ON) fill(SCREEN,x-9,y+4,5,5,color);
  }
}

#ifdef CARD_READONLY
static const SConfig* config;
static void choiceRead(const SConfig* c)
{
  const u32* list=(const u32*)c->cheatsEnd;
  if(list[-1]!=CHOICE_MAGIC) return;
  for(u32 ii=0;ii<count;++ii)
  {
    if(WORK[ii]&F_FOLDER) continue;
    WORK[ii]&=~F_ON;
    for(u32 jj=0;jj<list[-2];++jj) if(list[-3-(s32)jj]==POS(WORK[ii])) WORK[ii]|=F_ON;
  }
}

// The code is not there now, the stub brings it back and then puts the changes there. True: the address is in it
static bool undoCode(u32 a,const SRtsUndo* u,u32 width)
{
  if(a<RTS_X||a>=RTS_X+RTS_CODE_SECTORS*512) return false;
  SChanges* c=config->changes;
  for(u32 ii=0;ii<c->count;++ii)
  {
    if(c->word[ii].address!=(a&~3)) continue;
    const u32 move=(a&3)*8,mask=(width==0?~0u:width==2?0xffff:0xff)<<move;
    if(!((c->word[ii].value^(u->value<<move))&mask)) c->word[ii].value=(c->word[ii].value&~mask)|((u->original<<move)&mask);
  }
  return true;
}
#endif

typedef union {SRtsUndo undo[RTS_UNDO_IN_SECTOR];u32 sector[128];} UUndo;

// Puts the original code back where cheats that are off have changed it. fromList: selection of the list is written first
void cheatsUndo(bool fromList)
{
  UUndo* const part=(UUndo*)driver; //free in the menu and after sessionApply
  readSector(RTS_UNDO_SECTOR,part->sector);
  const SRtsUndoHeader* h=(const SRtsUndoHeader*)part->sector;
  if(!info.cheatSize||h->magic!=RTS_UNDO_MAGIC||h->cheatStart!=info.cheatStart||h->cheatSize!=info.cheatSize) return;
  for(u32 left=h->count,sector=RTS_UNDO_SECTOR+1;left&&left<=RTS_UNDO_COUNT;++sector)
  {
    bool changed=false;
    readSector(sector,part->sector);
    for(u32 ii=0;ii<RTS_UNDO_IN_SECTOR&&left;++ii,--left)
    {
      SRtsUndo* u=part->undo+ii;
      bool was=!fromList; //a cheat that was off has changed nothing: the game itself can have the same value there
      if(fromList)
      {
        for(u32 jj=0;jj<count;++jj) if(!(WORK[jj]&F_FOLDER)&&POS(WORK[jj])==(u->pos&~RTS_UNDO_ON))
        {
          const u32 pos=POS(WORK[jj])|((WORK[jj]&F_ON)?RTS_UNDO_ON:0);
          if(pos!=u->pos) {u->pos=pos;changed=true;}
          was=WORK[jj]&F_WAS;
          break;
        }
      }
      if(!was) continue;
      const u32 a=u->address&0x0fffffff,width=(u->address>>28)&3;
#ifdef CARD_READONLY
      if((u->pos&RTS_UNDO_ON)||undoCode(a,u,width)) continue;
#else
      if((u->pos&RTS_UNDO_ON)||(a>=RTS_X&&a<RTS_X+RTS_X_SIZE)) continue;
#endif
      if((u->address&RTS_UNDO_CHECK)&&R32((a&~3)+8)!=u->check) continue;
      if(width==0) {if(R32(a)==u->value) R32(a)=u->original;}
      else if(width==2) {if(R16(a)==u->value) R16(a)=u->original;}
      else if(R8(a)==u->value) R8(a)=u->original;
    }
    if(changed) writeSector(sector,part->sector);
  }
  flush();
}

// Name and note of a cheat, for example the keys it needs
static void showNote(s32 ii)
{
  static SButton b[]={{"\1 OK",KEY_A},{"\2 Back",KEY_B}};
  char* const s=(char*)(WORK+ITEMS+128);
  u32 pos=POS(WORK[ii])+4;
  s32 y=28;
  window(0,7,256,178,"Info",false);
  for(u32 part=0;part<2;++part,++pos,y+=6)
  {
    while(byte(pos)&&y<156)
    {
      // words which fit into the line
      u32 length=0,fit=0;
      while(length<64-1)
      {
        const u32 c=byte(pos+length);
        if(!c||c=='\n') {fit=length;break;}
        s[length]=c;s[length+1]=0;
        if(textWidth(s)>238) {if(!fit) fit=length;break;}
        ++length;
        if(c==' ') fit=length;
      }
      if(length==64-1&&!fit) fit=length;
      s[fit]=0;
      text(9,y,s,theme.formText,252);
      y+=13;pos+=fit;
      if(byte(pos)=='\n') ++pos;
    }
    while(byte(pos)) ++pos;
    if(!part&&!byte(pos+1)) text(9,y+6,"No more information.",theme.formText,252);
  }
  flush();
  buttonsPlace(b,2,256,163);
  do input(); while(!buttonHit(b,2));
}

static void writeSelection(void)
{
#ifdef CARD_READONLY
  return;
#endif
  for(u32 ii=0;ii<count;++ii)
  {
    if(!(WORK[ii]&F_CHANGED)) continue;
    const u32 pos=POS(WORK[ii]);
    byte(pos);
    // upper byte of the header
    byte(pos+3);
    ((u8*)page)[(pos+3+info.cheatStart)&511]=(WORK[ii]&F_ON)?1:0;
    writeCard(place(pageSector),page);
    WORK[ii]&=~F_CHANGED;
  }
  flush();
}

// Same changes of codes as in LoadARCodeTable of the loader (patches_ar.cpp). false - no place for all
static bool makeTable(const SConfig* c)
{
  static const u32 types[]={0xe0833004,0xe1833004,0xe0033004,0xe0233004,0xe1a03413,0xe1a03433,0xe1a03733,0xe1a03533,0xe0030493};
  u32* to=(u32*)c->cheats;
  u32* end=(u32*)c->cheatsEnd-2;
#ifdef CARD_READONLY
  u32* const list=(u32*)c->cheatsEnd;
  u32 chosen=0;
  end-=2;
  list[-1]=0;
#endif
  bool res=true;
  for(u32 ii=0;ii<count;++ii)
  {
    if((WORK[ii]&(F_ON|F_FOLDER))!=F_ON) continue;
    u32 pos=align(skip(skip(POS(WORK[ii])+4))),lines=word(pos)>>1,type=0,left=0;
    bool custom=false;
    pos+=4;
#ifdef CARD_READONLY
    if(to+lines*2>=end) {res=false;continue;}
    --end;
    list[-3-(s32)chosen++]=POS(WORK[ii]);
#else
    if(to+lines*2>end) {res=false;continue;}
#endif
    for(;lines;--lines,pos+=8)
    {
      u32 code=word(pos);
      const u32 value=word(pos+4);
      if(code==0x023fe424)
      {
        left=1;
        for(u32 jj=0;jj<9;++jj) if(types[jj]==value) type=jj;
      }
      else if(code==0xd4000000) code|=type;
      else if(code==0xe0000000) {if(custom) code=0xc2000000;}
      else if(code==0x023fe074&&value==0x012fff11) {left=1;custom=true;}
      else if(code==0x023fe074&&value==0xe3520003) {left=1;custom=false;}
      if(left) {--left;continue;}
      *to++=code;*to++=value;
    }
  }
  *to++=0xcf000000;*to=0;
#ifdef CARD_READONLY
  list[-2]=chosen;list[-1]=CHOICE_MAGIC;
#endif
  return res;
}

u32 cheatsOpen(SConfig* c)
{
  static SButton b[]={{"\5 Deselect all",KEY_L,true},{"\4 Info",KEY_Y},{"\3 OK",KEY_X},{"\2 Cancel",KEY_B}};
  if(!info.cheatSize&&info.cheatStart==RTS_CHEATS_OFF) return 2;
  if(!info.cheatSize||!c->cheats) return 1;
#ifdef CARD_READONLY
  config=c;
#else
  readSector(RTS_CHEAT_SECTOR,map.sector);
  if(!map.c.runs) return 1;
#endif
  pageSector=~0u;
  window(0,7,256,178,"Cheats",false);
  text(8,28,"Reading...",theme.formText,256);
  parse();
  if(!count) return 1;
  for(u32 ii=0;ii<count;++ii) if((WORK[ii]&(F_ON|F_FOLDER))==F_ON) WORK[ii]|=F_WAS;
#ifdef CARD_READONLY
  choiceRead(c);
#endif
  s32 top=0,on=0;
  bool again=true; //whole window
  while(1)
  {
    if(again) {window(0,7,256,178,"Cheats",false);buttonsPlace(b,4,256,163);again=false;}
    // the row must be visible
    s32 last=top;
    for(s32 ii=1;ii<ROWS;++ii) {const s32 n=step(last,1);if(n<0) break;last=n;}
    if(on<top) top=on;
    while(on>last) {top=step(top,1);last=step(last,1);}
    draw(top,on);
    flush();
    u32 key=0;
    while(1)
    {
      input();
      s32 n=-1;
      if(pressed&KEY_DOWN) {n=step(on,1);if(n<0) n=0;}
      if(pressed&KEY_UP) {n=step(on,-1);if(n<0) n=step(count,-1);}
      if(pressed&KEY_RIGHT) for(n=on;n>=0;) {n=step(n,1);if(n>=0&&(WORK[n]&F_FOLDER)) break;}
      if(pressed&KEY_LEFT) {for(n=on;n>0;) {n=step(n,-1);if(n>=0&&(WORK[n]&F_FOLDER)) break;} if(n<0) n=0;}
      if(n>=0) {on=n;break;}
      if(pressed&KEY_A) {select(on);break;}
      if(touchX>=2&&touchY>=25&&touchY<25+ROWS*15)
      {
        s32 ii=top;
        for(s32 y=touchY-25;y>=15&&ii>=0;y-=15) ii=step(ii,1);
        if(ii>=0) {on=ii;select(on);break;}
      }
      key=buttonHit(b,4);
      if(key) break;
    }
    if(key==KEY_B) return 0;
    if(key==KEY_Y) {showNote(on);again=true;}
    if(key==KEY_L) for(u32 ii=0;ii<count;++ii) if((WORK[ii]&(F_ON|F_FOLDER))==F_ON) WORK[ii]=(WORK[ii]&~F_ON)|F_CHANGED;
    if(key==KEY_X) break;
  }
  writeSelection();
  const bool all=makeTable(c);
  cheatsUndo(true);
  if(!all) {message("Cheats","Too many cheats, some are left out.");waitFrames(90);}
  return 0;
}
