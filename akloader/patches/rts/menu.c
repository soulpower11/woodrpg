/*
    menu.c - in-game menu, looks like the menu of Wood: bitmaps, colors and positions of its skin are in the state file

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "ui.h"
#include "font.h"
#ifdef CARD_READONLY
#include "nand.h"
#endif

u32 pressed,held;
s32 touchX,touchY; //-1 - no new touch
static u32 repeat;
static u32 line[128];
static SConfig* config;

// ---- drawing

static u32 fontIndex(u32 c)
{
  if(c>=1&&c<=5) return c-1;
  if(c>=32&&c<127) return c-32+5;
  if(c>=160&&c<256) return c-160+100;
  if(c==0x2193) return 196; //arrow down
  return '?'-32+5;
}

static u32 nextChar(const char** p)
{
  const u8* s=(const u8*)*p;
  u32 c=*s++;
  if(c>=0xc0)
  {
    u32 count=c>=0xf0?3:c>=0xe0?2:1;
    c&=0x3f>>count;
    while(count--&&(*s&0xc0)==0x80) c=(c<<6)|(*s++&0x3f);
  }
  *p=(const char*)s;
  return c;
}

u32 textWidth(const char* s)
{
  u32 w=0;
  while(*s) w+=font[fontIndex(nextChar(&s))].width;
  return w;
}

void textTo(u16* screen,s32 x,s32 y,const char* s,u32 color,s32 right)
{
  color|=0x8000;
  while(*s)
  {
    const u32 ii=fontIndex(nextChar(&s));
    const s32 w=font[ii].width;
    if(x+w>right) return;
    for(s32 yy=0;yy<FONT_HEIGHT;++yy)
    {
      if(y+yy<0||y+yy>=192) continue;
      u32 bits=font[ii].row[yy];
      u16* p=screen+(y+yy)*256+x;
      for(;bits;bits=(bits<<1)&0xffff,++p) if(bits&0x8000) *p=color;
    }
    x+=w;
  }
}

void text(s32 x,s32 y,const char* s,u32 color,s32 right) {textTo(SCREEN,x,y,s,color,right);}

void fill(u16* screen,s32 x,s32 y,s32 w,s32 h,u32 color)
{
  color|=0x8000;
  for(;h>0;--h,++y) for(s32 ii=0;ii<w;++ii) screen[y*256+x+ii]=color;
}

void frame(s32 x,s32 y,s32 w,s32 h,u32 color)
{
  fill(SCREEN,x,y,w,1,color);fill(SCREEN,x,y+h-1,w,1,color);
  fill(SCREEN,x,y,1,h,color);fill(SCREEN,x+w-1,y,1,h,color);
}

static u32 blend(u32 a,u32 b,u32 opacity) //b over a
{
  u32 res=0x8000;
  for(u32 ii=0;ii<15;ii+=5) res|=((((a>>ii)&31)*(100-opacity)+((b>>ii)&31)*opacity)*41>>12)<<ii;
  return res;
}

static bool ready; //background is drawn already

// one line of the background is one sector
void background(s32 x,s32 y,s32 w,s32 h)
{
  if(ready) return;
  const SRtsImage* im=&theme.image[ERtsLower];
  for(;h>0;--h,++y)
  {
    if(im->sector) readSector(RTS_THEME_SECTOR+im->sector+y,line);
    const u16* p=(const u16*)line;
    u16* to=SCREEN+y*256;
    if(!im->sector) fill(SCREEN,x,y,w,1,theme.formBody);
    else if(w==256) for(s32 ii=0;ii<128;++ii) ((u32*)to)[ii]=line[ii]|0x80008000;
    else for(s32 ii=x;ii<x+w;++ii) to[ii]=p[ii]|0x8000;
  }
}

// bitmap from the file, pixels without the upper bit are transparent
static void imageFromFile(u32 id,s32 x,s32 y,s32 height)
{
  const SRtsImage* im=&theme.image[id];
  u32 pos=256,sector=RTS_THEME_SECTOR+im->sector;
  if(!im->sector) return;
  if(height>im->h) height=im->h;
  for(s32 yy=y;yy<y+height;++yy) for(s32 xx=x;xx<x+im->w;++xx)
  {
    if(pos==256) {readSector(sector++,line);pos=0;}
    const u32 c=((const u16*)line)[pos++];
    if((c&0x8000)&&xx>=0&&xx<256&&yy>=0&&yy<192) SCREEN[yy*256+xx]=c;
  }
}

static u16* cached[ERtsImages];

static void imagesLoad(void)
{
  static const u8 list[]={ERtsFolder,ERtsLight,ERtsButton3,ERtsButton4,ERtsTitleL,ERtsTitleR,ERtsSpinL,ERtsSpinR};
  u16* to=SPARE_C;
  for(u32 ii=0;ii<ERtsImages;++ii) cached[ii]=0;
  for(u32 jj=0;jj<sizeof(list);++jj)
  {
    const SRtsImage* im=&theme.image[list[jj]];
    const u32 size=im->w*im->h;
    if(!im->sector||to+size+256>SPARE_C+0x4000) continue;
    cached[list[jj]]=to;
    for(u32 ii=0;ii*256<size;++ii) {readSector(RTS_THEME_SECTOR+im->sector+ii,line);for(u32 kk=0;kk<128;++kk) ((u32*)to)[ii*128+kk]=line[kk];}
    to+=(size+1)&~1;
  }
  // progress bar is wide and drawn while the card is used for the state
  const SRtsImage* im=&theme.image[ERtsBar];
#ifdef CARD_READONLY
  const u32 most=0x1800; //then the page for nand.c
#else
  const u32 most=0x1c00;
#endif
  if(im->sector&&im->w*im->h<=(s32)most)
  {
    cached[ERtsBar]=SPARE_D;
    for(u32 ii=0;ii*256<(u32)(im->w*im->h);++ii) {readSector(RTS_THEME_SECTOR+im->sector+ii,line);for(u32 kk=0;kk<128;++kk) ((u32*)SPARE_D)[ii*128+kk]=line[kk];}
  }
}

static void image(u32 id,s32 x,s32 y,u32 from,u32 height)
{
  const u16* p=cached[id];
  const s32 w=theme.image[id].w;
  if(!p) return;
  p+=from*w;
  for(;height;--height,++y) for(s32 xx=0;xx<w;++xx,++p) if((*p&0x8000)&&x+xx>=0&&x+xx<256&&y>=0&&y<192) SCREEN[y*256+x+xx]=*p;
}

static bool inWindow;

// bitmaps of some themes are transparent, so the old text has to be removed first
void button(const SButton* b,bool down)
{
  const u32 id=b->wide?ERtsButton4:ERtsButton3,w=buttonWidth(b);
  const u32 h=theme.image[id].h/2;
  if(cached[id])
  {
    if(inWindow) fill(SCREEN,b->x,b->y,w,h,theme.formBody);
    else background(b->x,b->y,w,h);
    image(id,b->x,b->y,down?h:0,h);
  }
  else {fill(SCREEN,b->x,b->y,w,18,theme.spinNormal);frame(b->x,b->y,w,18,theme.formFrame);}
  text(b->x+((s32)(w-textWidth(b->text))>>1)+down,b->y+4+down,b->text,theme.buttonText,b->x+w);
}

u32 buttonWidth(const SButton* b) {return b->wide?76:56;}

// buttons in a row, the last one is at the right
void buttonsPlace(SButton* b,u32 count,s32 right,s32 y)
{
  u32 all=0;
  for(u32 ii=0;ii<count;++ii) all+=buttonWidth(b+ii)+4;
  const u32 gap=all>256?3:4;
  while(count--) {right-=buttonWidth(b+count)+gap;b[count].x=right;b[count].y=y;button(b+count,false);}
}

u32 buttonHit(const SButton* b,u32 count) //key of the button, by touch or key
{
  for(;count--;++b)
  {
    const bool touch=touchX>=b->x&&touchX<b->x+(s32)buttonWidth(b)&&touchY>=b->y&&touchY<b->y+18;
    if(touch||(pressed&b->key))
    {
      button(b,true);waitFrames(2);button(b,false);
      return b->key;
    }
  }
  return 0;
}

static void titleBar(u16* screen,s32 x,s32 y,s32 w) {for(u32 ii=0;ii<16;++ii) fill(screen,x,y+ii,w,1,theme.title[ii]);}

void window(s32 x,s32 y,s32 w,s32 h,const char* title,bool center)
{
  const s32 l=cached[ERtsTitleL]?theme.image[ERtsTitleL].w:0,r=cached[ERtsTitleR]?theme.image[ERtsTitleR].w:0;
  inWindow=true;
  titleBar(SCREEN,x+l,y,w-l-r);
  image(ERtsTitleL,x,y,0,16);
  image(ERtsTitleR,x+w-r,y,0,16);
  text(center?x+((s32)(w-textWidth(title))>>1):x+8,y+3,title,theme.formTitle,x+w);
  fill(SCREEN,x,y+16,w,h-16,theme.formBody);
  frame(x,y+16,w,h-16,theme.formFrame);
}

void bar(s32 x,s32 y,s32 w,s32 h,u32 c1,u32 c2,u32 opacity)
{
  for(s32 yy=y;yy<y+h;++yy) for(s32 xx=x;xx<x+w;++xx) SCREEN[yy*256+xx]=blend(SCREEN[yy*256+xx],((yy-y)&1)?c1:c2,opacity);
}

// ---- texts with a number

static char* put(char* to,const char* s) {while((*to=*s++)) ++to;return to;}
static char* put2(char* to,u32 v) {*to++='0'+((v*205)>>11);*to++='0'+v-((v*205)>>11)*10;*to=0;return to;}

static const char* slotText(const char* s,u32 slot)
{
  static char res[80];
  char* to=res;
  for(;*s;++s)
  {
    if(slot==RTS_QUICK_SLOT&&s[1]=='l'&&s[2]=='o'&&s[3]=='t'&&s[4]==' '&&s[5]=='%') {to=put(to,*s=='S'?"Quick save":"quick save");s+=5;}
    else *to++=*s=='%'?'1'+slot:*s;
  }
  *to=0;
  return res;
}

static const char* dateText(const UHeader* h)
{
  static char res[24];
  char* to=res;
  if(!(h->h.time>>16)) return "Saved";
  to=put2(to,h->h.date&0xff);*to++='/';
  to=put2(to,(h->h.date>>8)&0xff);to=put(to,"/20");
  to=put2(to,(h->h.date>>16)&0xff);to=put(to,"  ");
  to=put2(to,(h->h.time>>8)&0xff);*to++=':';
  put2(to,h->h.time&0xff);
  return res;
}

// ---- input

void input(void)
{
  waitFrames(1);
  arm7(CMD_INPUT,0,0,0);
  const u32 now=(~R16(0x4000130)&0x3ff)|(share.keys<<10);
  pressed=now&~held;
  if(now&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT))
  {
    if(now==held) {if(++repeat>=15) {repeat=11;pressed|=now&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT);}}
    else repeat=0;
  }
  held=now;
  static bool touching;
  const u32 t=share.touch;
  touchX=touchY=-1;
  if(t!=~0u&&!touching) {touchX=t&0xff;touchY=t>>8;}
  touching=t!=~0u;
  if(pressed&KEY_R) arm7(CMD_LIGHT,0,0,0); //the same key as in Wood
}

static bool inside(s32 x,s32 y,s32 w,s32 h) {return touchX>=x&&touchX<x+w&&touchY>=y&&touchY<y+h;}

// ---- progress

static s32 progressDone;
#define PROGRESS_X 14
#define PROGRESS_Y 64

static void progressText(const char* s)
{
  const SRtsImage* im=&theme.image[ERtsProgress];
  const s32 w=im->sector?im->w:226,h=im->sector?im->h:60;
  if(im->sector) imageFromFile(ERtsProgress,PROGRESS_X,PROGRESS_Y,im->h);
  else {fill(SCREEN,PROGRESS_X,PROGRESS_Y,w,h,theme.formBody);frame(PROGRESS_X,PROGRESS_Y,w,h,theme.formFrame);}
  // at the left as in the menu: some themes have a picture at the right of this line
  text(PROGRESS_X+20,PROGRESS_Y+h-24,s,theme.formText,256);
}

static void caption(const char* s)
{
  titleBar(TOP,0,176,256);
  textTo(TOP,8,179,s,theme.formTitle,256);
}

void progressStart(const char* s,const char* top,u32 slot)
{
  progressText(s);
  caption(slotText(top,slot));
  progressDone=0;
  flush();
}

void progress(u32 done,u32 all)
{
  const u16* p=cached[ERtsBar];
  const s32 w=p?theme.image[ERtsBar].w:216,h=p?theme.image[ERtsBar].h:12;
  s32 to=0; //w*done/all, all is 72
  for(s32 rest=w*done;rest>=(s32)all;rest-=all) ++to;
  for(;progressDone<to&&progressDone<w;++progressDone) for(s32 y=0;y<h;++y)
  {
    const u32 c=p?p[y*w+progressDone]:theme.spinFocus|0x8000;
    if(c&0x8000) SCREEN[(PROGRESS_Y+9+y)*256+PROGRESS_X+4+progressDone]=c;
  }
}

void progressEnd(const char* s,const char* top,u32 slot)
{
  progressText(s);
  caption(slotText(top,slot));
  progressDone=0;
  progress(72,72);
  flush();
  waitFrames(20);
}

void message(const char* title,const char* s)
{
  window(32,60,192,56,title,false);
  text(32+((s32)(192-textWidth(s))>>1),60+28,s,theme.formText,224);
  flush();
}

// ---- main window

static bool valid(u32 slot) {return headerValid(&headers[slot],config);}

static void thumbsLoad(void)
{
  for(u32 ii=0;ii<RTS_SLOTS;++ii) if(valid(ii)&&headers[ii].h.picture)
    for(u32 jj=0;jj<RTS_THUMB_SECTORS;++jj)
    {
#ifdef CARD_READONLY
      readSector(slotSector+RTS_S_THUMB+jj,line);
#else
      readSector(RTS_SLOT_SECTOR+ii*RTS_SLOT_SECTORS+RTS_S_PICTURE+RTS_PICTURE_SECTORS+jj,line);
#endif
      for(u32 kk=0;kk<128;++kk) ((u32*)THUMBS)[(ii*RTS_THUMB_SECTORS+jj)*128+kk]=line[kk];
    }
}

// The slot for quick keys is the first row. Four rows are visible, the list scrolls
#define ROWS 4
#define ROW_H 33
static u32 listTop;
static u32 rowOf(u32 slot) {return slots<=RTS_QUICK_SLOT?slot:slot==RTS_QUICK_SLOT?0:slot+1;}
static u32 slotOf(u32 row) {return slots<=RTS_QUICK_SLOT?row:row?row-1:RTS_QUICK_SLOT;}

static void row(u32 slot)
{
  const u32 at=rowOf(slot)-listTop;
  if(at>=ROWS) return;
  const s32 y=19+at*ROW_H;
  const bool on=slot==config->slot,full=valid(slot),scrolls=slots>ROWS;
  const u32 color=on?theme.mainHigh:theme.mainText;
  background(0,y,256,ROW_H);
  if(on) bar(2,y,scrolls?246:252,ROW_H,theme.mainBar1,theme.mainBar2,theme.mainOpacity);
  if(scrolls)
  {
    const s32 h=ROWS*ROW_H-4,size=h*ROWS/RTS_SLOTS,from=21+(h-size)*listTop; //one row more at most, there is no function for division
    for(s32 yy=y;yy<y+ROW_H;++yy)
    {
      if(yy>=from&&yy<from+size) fill(SCREEN,250,yy,4,1,theme.mainText);
      else if(yy>=21&&yy<21+h) fill(SCREEN,252,yy,1,1,theme.mainText);
    }
  }
  if(full&&headers[slot].h.picture)
  {
    const u16* p=THUMBS+slot*RTS_THUMB_SECTORS*256;
    for(s32 yy=0;yy<RTS_THUMB_H;++yy) for(u32 xx=0;xx<RTS_THUMB_W;++xx) SCREEN[(y+2+yy)*256+4+xx]=*p++;
  }
  else frame(4,y+2,RTS_THUMB_W,RTS_THUMB_H,color);
#ifdef CARD_READONLY
  if(states.magic!=RTS_MAGIC)
  {
    const bool none=states.magic==RTS_STATES_NONE;
    text(48,y+5,none?"No space for save states":"Save states are turned off",color,248);
    text(48,y+16,none?"They need 11 MB on the card":"Press Save to turn them on",color,248);
    return;
  }
#endif
  text(48,y+5,slotText("Slot %",slot),color,248);
  text(48,y+16,full?dateText(&headers[slot]):headers[slot].h.magic==RTS_MAGIC?"Of another card or version":"Empty",color,248);
}

// Makes the selected slot visible, returns true if the list has moved
static bool scroll(void)
{
  const u32 at=rowOf(config->slot),old=listTop;
  if(at<listTop) listTop=at;
  if(at>=listTop+ROWS) listTop=at-ROWS+1;
  return old!=listTop;
}

static u32 pictureSector,pictureY=176;

// Reads the rest of the picture. A new key stops it, so the menu does not wait for the card
static void pictureMore(bool all)
{
  for(;pictureY<176;++pictureY)
  {
    if(!all&&(~R16(0x4000130)&0x3ff)!=(held&0x3ff)) return;
    readSector(pictureSector+pictureY,line);
    u32* to=(u32*)(TOP+pictureY*256);
    for(u32 x=0;x<128;++x) to[x]=line[x]|0x80008000;
  }
}

static void picture(const UHeader* h,u32 sector)
{
  pictureSector=sector;
  pictureY=0;
  if(!h->h.picture) {pictureY=176;fill(TOP,0,0,256,176,theme.formBody);textTo(TOP,82,82,"No picture",theme.formText,256);}
}

static void preview(void)
{
  const u32 slot=config->slot;
  const bool full=valid(slot);
#ifdef CARD_READONLY
  if(!full)
  {
    caption(states.magic==RTS_MAGIC?slotText("Slot % is empty",0):states.magic==RTS_STATES_NONE?"No space for save states":"Save states are turned off");
    if(!now.h.picture) picture(&now,0);
    return;
  }
#endif
  titleBar(TOP,0,176,256);
  const char* name=slotText(full?"Slot %":"Slot % is empty",slot);
  textTo(TOP,8,179,name,theme.formTitle,256);
  if(full) textTo(TOP,24+textWidth(name),179,dateText(&headers[slot]),theme.formTitle,256);
#ifdef CARD_READONLY
  picture(headers,slotSector+(states.block>>9));
#else
  picture(full?&headers[slot]:&now,full?RTS_SLOT_SECTOR+slot*RTS_SLOT_SECTORS+RTS_S_PICTURE:RTS_NOW_SECTOR);
#endif
}

static SButton mainButtons[]={{"\1 Load",KEY_A},{"\3 Save",KEY_X},{"\4 Delete",KEY_Y},{"\2 Back",KEY_B}};

static void home(void)
{
  inWindow=false;
  background(0,0,256,192);
  ready=true;
  if(cached[ERtsFolder]) image(ERtsFolder,theme.upX,theme.upY,0,theme.image[ERtsFolder].h);
  if(cached[ERtsLight]) image(ERtsLight,theme.lightX,theme.lightY,0,theme.image[ERtsLight].h);
  text(theme.folderX,theme.folderY,info.name,theme.folderColor,theme.lightX-2);
  scroll();
  for(u32 ii=0;ii<slots;++ii) row(ii);
  if(theme.startText) text(theme.startX+((theme.startW-(s32)textWidth("START"))>>1),theme.startY+4,"START",theme.startColor,256);
  buttonsPlace(mainButtons,4,256,152);
  ready=false;
}

static SButton yesNo[]={{"\1 Yes",KEY_A},{"\2 No",KEY_B}};
bool ask(const char* title,const char* first,const char* second,SButton* b,u32 count,u32* key);

#ifdef CARD_READONLY
void menuDraw(void) {thumbsLoad();home();}

enum {LINES_X=16,LINES_W=224};
static void lines(const char* title,s32 y,s32 h,const char* const* s,u32 count,SButton* b)
{
  window(LINES_X,y,LINES_W,h,title,false);
  for(u32 ii=0;ii<count;++ii,++s) text(LINES_X+((s32)(LINES_W-textWidth(*s))>>1),y+22+ii*13,*s,theme.formText,LINES_X+LINES_W);
  buttonsPlace(b,2,LINES_X+LINES_W-4,y+h-22);
}

static bool askLines(const char* title,const char* const* s,u32 count,SButton* b)
{
  lines(title,44,48+count*13,s,count,b);
  u32 key;
  do {input();key=buttonHit(b,2);} while(!key);
  return key==KEY_A;
}

// Before a state is saved. The choice is kept in the state, so it needs no write of its own
static bool askSave(void)
{
  static SButton b[]={{"\1 Save",KEY_A},{"\2 Cancel",KEY_B}};
  static const char* const s[]={"This writes to the flash memory of the card.","Do not power off until it is saved.","Each save wears the flash a little."};
  static const char again[]="Don't show this again";
  static const u8 tick[]={5,6,7,6,5,4,3};
  enum {Y=34,LINE=Y+71,BOX=11,GAP=6,SIGN=9};
  bool hide=saveHide;
  u32 key;
  if(states.warning==2||(!states.warning&&hide)) return !valid(0)||ask("Save","Replace slot 1?",dateText(headers),yesNo,2,&key);
  lines("Save",Y,114,s,3,b);
  const s32 all=BOX+GAP+SIGN+GAP+textWidth(again),x=LINES_X+((LINES_W-all)>>1);
  if(!states.warning)
  {
    fill(SCREEN,LINES_X+8,Y+65,LINES_W-16,1,theme.formFrame);
    text(x+BOX+GAP,LINE+1,"\3",theme.formText,256);
    text(x+BOX+GAP+SIGN+GAP,LINE,again,theme.formText,256);
  }
  do
  {
    if(!states.warning)
    {
      fill(SCREEN,x,LINE,BOX,BOX,0x7fff);
      frame(x,LINE,BOX,BOX,theme.formText);
      for(u32 ii=0;hide&&ii<sizeof(tick);++ii) fill(SCREEN,x+2+ii,LINE+tick[ii]-1,1,2,theme.formText);
    }
    input();
    if((pressed&KEY_X)||inside(x-4,LINE-4,all+8,BOX+8)) hide=!hide;
    key=buttonHit(b,2);
  } while(!key);
  if(key!=KEY_A) return false;
  if(!states.warning) saveHide=hide;
  return true;
}
#endif

bool ask(const char* title,const char* first,const char* second,SButton* b,u32 count,u32* key)
{
  const s32 w=count>2?224:192,x=(256-w)/2,y=56,h=74;
  window(x,y,w,h,title,false);
  text(x+((s32)(w-textWidth(first))>>1),y+23,first,theme.formText,x+w);
  text(x+((s32)(w-textWidth(second))>>1),y+35,second,theme.formText,x+w);
  buttonsPlace(b,count,x+w-4,y+h-22);
  do {input();*key=buttonHit(b,count);} while(!*key);
  return *key==KEY_A;
}

#ifndef CARD_READONLY
static SButton exitButtons[]={{"\4 Save first",KEY_Y,true},{"\1 Yes",KEY_A},{"\2 No",KEY_B}};
#endif

// ---- settings

#ifdef CARD_READONLY
void keysApply(SConfig* c) {} //there is nothing to choose
#else
static const u32 keysMenu[]={0x1fcfb,0x1fcf7,0x1fc7f},keysSave[]={0x1fbfb,0},keysLoad[]={0x1f7fb,0};
void keysApply(SConfig* c)
{
  if(settings.menu>2) settings.menu=0;
  c->keyMenu=keysMenu[settings.menu];
  c->keySave=keysSave[settings.save&1];
  c->keyLoad=keysLoad[settings.load&1];
}

static void settingsWindow(void)
{
  // written like the keys for reset in the settings of Wood
  static const char* const names[4]={"Open menu","Quick save","Quick load","Ask before replacing"};
  static const char* const values[4][3]={{"l-r-select","l-r-start","l-r-\xe2\x86\x93"},{"select-x","off"},{"select-y","off"},{"on","off"}};
  static const u8 counts[4]={3,2,2,2};
  static SButton b[]={{"\1 OK",KEY_A},{"\2 Cancel",KEY_B}};
  u8 v[4]={settings.menu,settings.save,settings.load,settings.ask};
  const s32 y=33,sw=theme.spinWidth>90?theme.spinWidth:105,x=248-sw+2;
  s32 row=0;
  window(2,y,252,125,"In-game menu",true);
  buttonsPlace(b,2,250,y+103);
  while(1)
  {
    for(s32 ii=0;ii<4;++ii)
    {
      const s32 yy=y+20+ii*20,l=cached[ERtsSpinL]?theme.image[ERtsSpinL].w:16,r=cached[ERtsSpinR]?theme.image[ERtsSpinR].w:16;
      const char* s=values[ii][v[ii]];
      text(8,yy+4,names[ii],theme.formText,x);
      if(cached[ERtsSpinL]) image(ERtsSpinL,x,yy,0,theme.image[ERtsSpinL].h);
      else text(x+4,yy+4,"<",theme.formText,256);
      fill(SCREEN,x+l,yy,sw-l-r,18,ii==row?theme.spinFocus:theme.spinNormal);
      frame(x+l,yy,sw-l-r,18,theme.spinFrame);
      text(x+((sw-(s32)textWidth(s))>>1),yy+4,s,ii==row?theme.spinHigh:theme.spinText,x+sw);
      if(cached[ERtsSpinR]) image(ERtsSpinR,x+sw-r,yy,0,theme.image[ERtsSpinR].h);
      else text(x+sw-r+4,yy+4,">",theme.formText,256);
    }
    input();
    s32 change=0;
    if(pressed&KEY_DOWN) row=(row+1)&3;
    if(pressed&KEY_UP) row=(row-1)&3;
    if(pressed&KEY_LEFT) change=-1;
    if(pressed&KEY_RIGHT) change=1;
    for(s32 ii=0;ii<4;++ii) if(inside(x,y+20+ii*20,sw,18)) {row=ii;change=touchX<x+(sw>>1)?-1:1;}
    if(change)
    {
      s32 n=v[row]+change;
      if(n<0) n=counts[row]-1;
      if(n>=counts[row]) n=0;
      v[row]=n;
    }
    const u32 key=buttonHit(b,2);
    if(key==KEY_B) return;
    if(key==KEY_A) break;
  }
  settings.menu=v[0];settings.save=v[1];settings.load=v[2];settings.ask=v[3];
  writeCard(info.settingsCard,settingsSector.sector);
  flush();
}

#endif

// ---- START

#ifdef CARD_READONLY
static const char* const startItems[]={"Cheats","Reset","Exit"};
enum {ECheats,EReset,EExit,EItems,ESettings};
#else
static const char* const startItems[]={"Cheats","Settings","Reset","Exit"};
enum {ECheats,ESettings,EReset,EExit,EItems};
#endif

static s32 startMenu(void) //-1 - closed
{
  const SRtsImage* im=&theme.image[ERtsMenu];
  const s32 x=theme.menuX,y=theme.menuY,w=im->sector?im->w:80,h=theme.itemH>8?theme.itemH:12;
  const s32 left=x+theme.barLeft,width=theme.itemW?theme.itemW:w-2*theme.barLeft;
  s32 on=0;
  while(1)
  {
    if(im->sector)
    {
      // transparent places keep what is below, so the list is drawn again first time only
      imageFromFile(ERtsMenu,x,y,192-y);
    }
    else {fill(SCREEN,x,y,w,theme.itemY*2+EItems*h,theme.formBody);frame(x,y,w,theme.itemY*2+EItems*h,theme.formFrame);}
    for(s32 ii=0;ii<EItems;++ii)
    {
      const s32 yy=y+theme.itemY+ii*h;
      if(im->sector&&width<w-2*theme.barLeft-4) background(left,yy-2,width,h);
      if(ii==on) fill(SCREEN,left,yy-2,width,h,theme.popBar);
      text(x+theme.itemX,yy,startItems[ii],ii==on?theme.popHigh:theme.popText,256);
    }
    while(1)
    {
      input();
      if(pressed&(KEY_B|KEY_START)) return -1;
      if(pressed&KEY_A) return on;
      if(pressed&KEY_DOWN) {on=on==EItems-1?0:on+1;break;}
      if(pressed&KEY_UP) {on=on?on-1:EItems-1;break;}
      if(touchX>=0)
      {
        for(s32 ii=0;ii<EItems;++ii) if(inside(left,y+theme.itemY+ii*h-2,width,h)) return ii;
        return -1;
      }
    }
  }
}

#ifndef CARD_READONLY
// quick keys: picture of the game or of the slot
void quickStart(SConfig* c,bool save)
{
  config=c;
  if(!save&&valid(c->slot)) preview();
  else picture(&now,RTS_NOW_SECTOR);
  pictureMore(true);
}
#endif

void uiStart(void) {imagesLoad();background(0,0,256,192);flush();}

u32 menu(SConfig* c)
{
  config=c;
  listTop=0;
  held=0x3ff;touchX=touchY=-1; //keys which opened the menu do nothing
  thumbsLoad();
  home();
  preview();
  while(1)
  {
    pictureMore(false);
    flush();
    input();
    u32 slot=c->slot;
    u32 at=rowOf(slot);
    if(pressed&KEY_DOWN) at=at+1==slots?0:at+1;
    if(pressed&KEY_UP) at=at?at-1:slots-1;
    if(touchX>=0&&touchY>=19&&touchY<19+ROWS*ROW_H)
    {
      if(slots>ROWS&&touchX>=240) at=touchY<19+ROWS*ROW_H/2?0:slots-1; //scroll bar
      else for(u32 ii=0;ii<ROWS;++ii) if(inside(0,19+ii*ROW_H,256,ROW_H)) at=listTop+ii;
    }
    slot=slotOf(at);
    if(slot!=c->slot)
    {
      const u32 old=c->slot;
      c->slot=slot;
      if(scroll()) for(u32 ii=0;ii<slots;++ii) row(ii);
      else {row(old);row(slot);}
      preview();
      continue;
    }
    if(inside(theme.lightX,theme.lightY,16,16)) arm7(CMD_LIGHT,0,0,0);
    u32 key=buttonHit(mainButtons,4);
    if(key==KEY_B||(pressed&KEY_L)) return MENU_BACK;
#ifdef CARD_READONLY
    if((key==KEY_X||key==KEY_A)&&!states.magic)
    {
      static const char* const s[]={"Save states are turned off.","Turn them on for this game and reset it?","Unsaved progress is lost."};
      if(askLines("Save states",s,3,yesNo)) return MENU_TURN_ON;
    }
    else if(states.magic!=RTS_MAGIC) ;
    else if(key==KEY_X&&askSave()) {home();return MENU_SAVE;}
    else if(key==KEY_A&&valid(0))
    {
      // it can be older than the save of the game
      const char* const s[]={"Load slot 1?",dateText(headers),"You saved in the game after this state.","The next save in the game may not work."};
      const u32 sum=headers[0].h.saveSum?saveMemorySum(c):0;
      if(sum&&sum!=headers[0].h.saveSum?askLines("Load",s,4,yesNo):ask("Load",s[0],s[1],yesNo,2,&key)) {home();return MENU_LOAD;}
    }
    else if(key==KEY_Y&&valid(0)&&ask("Delete",slotText("Delete slot %?",0),dateText(headers),yesNo,2,&key))
    {
      message("Delete","Deleting, do not power off");
      if(!stateDelete(c)) {message("Delete","It could not be deleted.");waitFrames(90);}
      if(!valid(0)) pictureAgain();
      preview();
      key=KEY_Y;
    }
#else
    if(key==KEY_X&&(!valid(slot)||settings.ask||ask("Save",slotText("Replace slot %?",slot),dateText(&headers[slot]),yesNo,2,&key))) {home();return MENU_SAVE;}
    if(key==KEY_A&&valid(slot)&&ask("Load",slotText("Load slot %?",slot),dateText(&headers[slot]),yesNo,2,&key)) {home();return MENU_LOAD;}
    if(key==KEY_Y&&headers[slot].h.magic&&ask("Delete",slotText("Delete slot %?",slot),valid(slot)?dateText(&headers[slot]):"",yesNo,2,&key))
    {
      for(u32 ii=0;ii<128;++ii) headers[slot].sector[ii]=0;
      writeSector(RTS_SLOT_SECTOR+slot*RTS_SLOT_SECTORS,headers[slot].sector);
      preview();
      key=KEY_Y;
    }
#endif
    if((pressed&KEY_START)||inside(theme.startX,theme.startY,theme.startW,theme.startH))
    {
      const s32 item=startMenu();
      if(item>=0) home();
      if(item==ECheats)
      {
        const u32 no=cheatsOpen(c);
        if(no) {message("Cheats",no==2?"Cheats are turned off.":"No cheats for this game.");waitFrames(70);}
      }
#ifndef CARD_READONLY
      else if(item==ESettings) settingsWindow();
#endif
      else if(item==EReset)
      {
        if(ask("Reset","Reset the game?","Unsaved progress is lost.",yesNo,2,&key)) return MENU_RESTART;
      }
      else if(item==EExit)
      {
#ifdef CARD_READONLY
        if(ask("Exit","Exit the game?","Unsaved progress is lost.",yesNo,2,&key)) return MENU_EXIT;
#else
        ask("Exit","Exit the game? Unsaved progress is lost.",slotText("Save first uses slot %.",slot),exitButtons,3,&key);
        if(key==KEY_A) return MENU_EXIT;
        if(key==KEY_Y) {home();return MENU_SAVE_EXIT;}
#endif
      }
      home();
    }
    else if(key) home();
  }
}
