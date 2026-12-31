/*
    engine7.c - save states, side of arm7. It is stopped here while arm9 works, and copies its memory.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/
#include "draw.h"

static void copy(u32* to,const u32* from,const u32* end) {while(from<end) *to++=*from++;}

static u32 spi(u32 control,u32 data)
{
  while(R16(0x40001c0)&0x80) ;
  R16(0x40001c0)=control;
  R16(0x40001c2)=data;
  while(R16(0x40001c0)&0x80) ;
  return R16(0x40001c2)&0xff;
}

static u32 touchRead(u32 command)
{
  spi(0x8a01,command);
  const u32 high=spi(0x8a01,0);
  return ((high<<8)|spi(0x8201,0))>>3;
}

static s32 scale(s32 raw,const u8* p,u32 axis) //calibration of the console, as the sdk keeps it
{
  const s32 a1=*(const u16*)(p+axis*2),a2=*(const u16*)(p+6+axis*2),s1=p[4+axis],s2=p[10+axis];
  if(a1==a2) return 0;
  s32 v=(raw-a1)*(s2-s1),d=a2-a1,n=0;
  if(d<0) {d=-d;v=-v;}
  if(v<0) {n=1;v=-v;}
  u32 q=0; //no library for division
  for(s32 ii=12;ii>=0;--ii) if(v>=(d<<ii)) {v-=d<<ii;q|=1<<ii;}
  return (n?-(s32)q:(s32)q)+s1-1;
}

static void input(void)
{
  const u32 ext=R16(0x4000136);
  u32 touch=~0u;
  if(!(ext&0x40))
  {
    const u8* p=(const u8*)0x27ffcd8;
    const s32 x=scale(touchRead(0xd1),p,0),y=scale(touchRead(0x91),p,1);
    touchRead(0xd0);
    if(!(R16(0x4000136)&0x40)&&x>=0&&x<256&&y>=0&&y<192) touch=x|(y<<8);
  }
  share.keys=~ext&3;share.touch=touch;
}

static u32 power(u32 reg,u32 value)
{
  spi(0x8802,reg);
  return spi(0x8002,value);
}

static void light(void)
{
  const u32 v=power(0x84,0);
  if(v&0x40) power(4,((v&3)+1)&3); //ds lite: next level
  else power(0,power(0x80,0)^0x0c); //first ds: on or off
}

// Clock, after resident7.c of DSInGameMenu (zlib license)
#define RTC R8(0x4000138)
static void rtcDelay(void) {for(volatile u32 ii=0;ii<16;++ii) ;}
static u32 rtcClock(u32 bit,u32 write)
{
  const u32 data=write?0x10|(bit&1):0;
  RTC=0x64|data;rtcDelay();
  RTC=0x66|data;rtcDelay();
  return RTC&1;
}
static u32 bcd(u32 v) {return (v&15)+(v>>4)*10;}
static void clock(void)
{
  share.date=share.time=0;
  const u8 saved=RTC;
  if(saved&4) return; //the game is using it
  RTC=0x62;rtcDelay();
  RTC=0x66;rtcDelay();
  for(s32 bit=7;bit>=0;--bit) rtcClock(0x65>>bit,1);
  u8 d[7];
  for(u32 ii=0;ii<7;++ii)
  {
    u32 v=0;
    for(u32 bit=0;bit<8;++bit) v|=rtcClock(0,0)<<bit;
    d[ii]=v;
  }
  RTC=0x62;rtcDelay();
  RTC=saved;
  share.date=bcd(d[2]&0x3f)|(bcd(d[1]&0x1f)<<8)|(bcd(d[0])<<16);
  share.time=bcd(d[5]&0x7f)|(bcd(d[4]&0x3f)<<8)|0x10000;
}

// ---- sounds without end: streams (music) and loops. The game starts them once. Their address, length and speed can not be
// read, so they are found when a state is saved.

#define SOUND(ch,reg) (0x4000400+(ch)*16+(reg))
#define CAPTURE(ii) R8(0x4000508+(ii))
#define COPY_SIZE WORK_SIZE //memory of the game is kept in WORK

// Time since the start of the engine, in 512 cycles. That is one sample of a capture with the timer -256
static u32 time,timeFirst;
static u16 timeLast;
static bool timeGame;  //timers 2 and 3 are not free: the clock of the sdk (timer 0, 64 cycles) is read
static bool timeOn;    //they are free
static bool timeAny;   //one of both
static u16 timers[4][2]; //of the game, at the start of the engine

static void timeStart(void)
{
  if(timeGame) {timeLast=R16(0x4000100);return;}
  R16(0x400010a)=0;R16(0x400010e)=0;
  R16(0x4000108)=0xfe00;R16(0x400010c)=0;
  R16(0x400010e)=0x84;R16(0x400010a)=0x80;
  timeLast=0;
}
static u32 timeNow(void)
{
  if(timeGame)
  {
    const u16 gone=(R16(0x4000100)-timeLast)&~7;
    timeLast+=gone;
    return time+=gone>>3;
  }
  const u16 now=R16(0x400010c);
  time+=(u16)(now-timeLast);
  timeLast=now;
  return time;
}

static u32 rest;
static u32 divide(u32 a,u32 b) //rest: the remainder
{
  u32 q=0;
  rest=0;
  for(s32 ii=31;ii>=0;--ii)
  {
    rest=(rest<<1)|((a>>ii)&1);
    if(rest>=b) {rest-=b;q|=1u<<ii;}
  }
  return q;
}

static u32 position(u32 from,u32 all) //of time 0 in a loop which starts at that time, unit is 2 cycles. all: length of the loop
{
  divide(from,all);
  for(u32 ii=0;ii<8;++ii) {rest<<=1;if(rest>=all) rest-=all;}
  return all-rest;
}

static bool inMemory(u32 address,u32 size) {return address>=0x2004000&&address+size<=0x23fc000&&(address+size<=RTS_X||address>=RTS_X+RTS_X_SIZE);}

static SLoop* loopAdd(u32 ch)
{
  SRegs7* r=&share.regs7;
  if(r->loops>=LOOPS) return 0;
  SLoop* l=r->loop+r->loops;
  l->point=0;l->wait=0;l->channel=ch;l->capture=0;
  return l;
}

// The sdk plays its music and effects with a table of all channels in memory of arm7
static const u8* sdkChannels(void)
{
  for(const u8* p=(const u8*)0x37f8000;p<(const u8*)0x3810000-16*0x54;p+=4)
  {
    u32 ii=0;
    while(ii<16&&p[ii*0x54]==ii) ++ii;
    if(ii==16) return p;
  }
  return 0;
}

// engine.s: the clock of the sdk starts at the end, together with this place of the sound
extern struct {u32 sound,timer,flags,capture,echo[2],timers[2],data[4];} resume;

// The game works on the parts of a capture in turn (2, or 4 in rooms of Zelda Spirit Tracks), called by an alarm of the sdk. Its values
// are exact, unlike the measured ones of the state: they can be wrong for good once a state has been made of a loaded one.
static bool captureAlarm(SLoop* l) //size 0: not known yet
{
  SRegs7* r=&share.regs7;
  // The game counts the parts itself. arm9 has looked for this, see echoParts
  const u32* m=(const u32*)share.from;
  if(!m||m[l->channel>>1]!=l->address||(l->size&&m[2]!=l->size*4)) return false;
  const u32 parts=divide(m[2],m[3]);
  const u32 samples=(m[2]>>2)*(((r->capture>>(l->channel>>1)*8)&8)?4:2);
  // 0: on, 1: first time, 3: period, 5: OSAlarm (6: argument, 8: next time, 12: its period, 14: its start)
  for(const u32* p=(const u32*)0x37f8000;p<(const u32*)0x3810000-16;++p)
  {
    const u32 period=p[3],loop=period*parts;
    if(!(p[0]&1)||p[12]!=period||(p[2]|p[4]|p[13])||p[6]!=(p[0]&0xff00)||loop-1>=0x8000||(period&(period-1))) continue;
    const u32 timer=divide(loop*32,samples);
    if(rest||timer>0xffff||(l->size&&(u16)(l->timer+timer+16)>32)) continue;
    l->size=m[2]>>2;l->timer=-timer;
    // The alarm is late if it had to ring while the menu was loaded. It has to ring at once then, see main7
    u32 part=m[4],now=r->timer[0][0];
    const u32 next=p[8]&0xffff;
    if(((next-now)&0xffff)>period&&now<next) now=0xffff;
    // too close to the next one: both would be one
    if(((now-p[14])&(period-1))+0x200>=period&&now>=0x200) now-=0x200;
    if(((next-now)&0xffff)>period) {r->timer[1][0]=0xffff;++part;}
    r->timer[0][0]=now;
    // it can be on the way to arm9 as well
    for(u32 ii=0;ii<share.regs9.fifoCount;++ii) if(share.regs9.fifo[ii]>>6==p[6]) ++part;
    // It never notices if an alarm was lost, so its number decides
    l->wait=((p[1]+((now-p[14])&(period-1))+(part-1)*period)&(loop-1))>>3;
    resume.data[1]=(loop>>3)-1;
    return true;
  }
  return false;
}

// The game captures the sound and plays it again with channel 1 or 3 (echo)
static bool captureFind(u32 ch)
{
  const u32 unit=ch>>1,address=R32(0x4000510+unit*8)&0x7fffffc,other=(R32(0x4000518-unit*8)&0x7fffffc)-address;
  if((CAPTURE(unit)&0x84)!=0x80||!inMemory(address,COPY_SIZE)) return false;
  SLoop* l=loopAdd(ch);
  if(!l) return false;
  l->address=address;l->size=0;l->capture=1;
  if(captureAlarm(l)) {++share.regs7.loops;return true;}
  if(!timeOn) return false;
  u32* p=(u32*)address;
  volatile u32* first=p;
  copy(WORK,p,p+COPY_SIZE/4);
  enum {MARK=0x5a3cc3a5};
  for(u32 ii=0;ii<COPY_SIZE/4;++ii) p[ii]=MARK;
  const u32 start=timeNow();
  // time between the starts of the loop. Some are wrong on a console, so four have to be the same one after another
  u32 begin=0,end=0,count=0,last=0,now;
  do
  {
    now=timeNow();
    if(*first==MARK) continue;
    *first=MARK;
    if(end)
    {
      const u32 length=now-end;
      if(length+4-last>8) {begin=end;count=0;}
      ++count;
      last=length;
    }
    end=now;
  }
  while(count<4&&now-start<0x18000);
  u32 size=1;
  while(size<COPY_SIZE/4&&p[size]!=MARK&&size*4!=other) ++size; //both can be side by side
  copy(p,WORK,WORK+COPY_SIZE/4);
  if(count<2||size==COPY_SIZE/4) return false;
  const u32 wide=(CAPTURE(unit)&8)?4:2,samples=size*wide*count;
  l->size=size;
  const u32 timer=divide((end-begin)*256+samples/2,samples);
  l->timer=-timer;
  // The game changes the sound in the memory in time with a timer. 4 words are written at once
  l->wait=position(begin-((timer*wide)>>6),size*wide*timer)>>8;
  ++share.regs7.loops;
  return true;
}

static void soundFind(void) //size: channels which have to be measured
{
  SRegs7* r=&share.regs7;
  const u8* sdk=sdkChannels();
  u32 measure=0;
  r->loops=0;
  for(u32 ch=0;ch<16;++ch)
  {
    const u32 cnt=R32(SOUND(ch,0)),format=(cnt>>29)&3;
    if((cnt&0x98000000)!=0x88000000||format==3) continue; //only the ones that play again and again
    if(sdk&&(sdk[ch*0x54+3]&1))
    {
      const u8* p=sdk+ch*0x54;
      const u32 address=*(const u32*)(p+0x44);
      if(p[0x38]==format&&p[0x39]==1&&address-0x2000000<0x400000)
      {
        SLoop* l=loopAdd(ch);
        if(!l) continue;
        l->address=address;l->size=*(const u32*)(p+0x40);
        l->point=*(const u16*)(p+0x3e);l->timer=-*(const u16*)(p+0x26);
        ++r->loops;
        continue;
      }
    }
    if((ch==1||ch==3)&&(captureFind(ch)||(CAPTURE(ch>>1)&0x80))) continue;
    if(timeOn&&format<2) measure|=1<<ch;
  }
  share.size=measure;
}

/*
data: memory for the capture. It is long enough for all, so arm7 may be slower than the sound: it often is on a console.
Memory is full of soundCode() now: position of each sample. The channel plays it, loud and alone, and the result is
captured. It is followed until the loop is known: where it goes back, to which place, and how long it takes.
*/
static bool near(s32 a,s32 b) {a-=b;return a>=-3&&a<=3;}
static void soundMeasure(u32 ch,const volatile signed char* data)
{
  const u32 unit=ch==1; //the other channel gives the timer
  const u32 wide=(R32(SOUND(ch,0))>>29)&1; //16 bits
  SLoop* l=loopAdd(ch);
  if(!l) return;
  // channel 1 was measured with the timer of 3, both together are nearly always left and right of the same music
  const SLoop* left=0;
  if(ch==3) for(const SLoop* p=share.regs7.loop;p<l;++p) if(p->channel==1) left=p;
  if(left) R16(SOUND(3,8))=left->timer;
  for(u32 ii=0;ii<16;++ii) R8(SOUND(ii,0))=0;
  R8(SOUND(ch,1))=0;R8(SOUND(ch,2))=unit?127:0;R8(SOUND(ch,0))=127;
  R16(0x4000500)=0x8000;
  R16(0x4000508)=0;
  R32(0x4000510+unit*8)=(u32)data;R16(0x4000514+unit*8)=SOUND_SIZE/4;
  R16(SOUND(unit?3:1,8))=0xff00;
  CAPTURE(unit)=0x8c; //8 bits, once
  const u32 start=timeNow();
  s32 last=0x7fff;
  u32 pos=0,state=0,group=0,place=0,sent=0; //state: samples of this group, 8 - place is known
  u32 end=0,begin=0,mark=0,markTime=0,endTime=0,count=0;
  bool wrapped=false;
  while(1)
  {
    const u32 now=timeNow()-start;
    if(pos>=(place?SOUND_SIZE-128:0x4000)) return; //too long, or it plays something else
    if(pos+128>now) continue;
    if(count&&(end-begin)*count>=0x1000) break;
    const s32 v=data[pos++];
    if(near(v,last)) continue;
    last=v;
    ++sent;
    if(state==8)
    {
      ++place;
      if(near(v,soundCode(place)))
      {
        if(place==mark) {endTime=pos;++count;}
        continue;
      }
      if(begin&&place!=end) return;
      end=place;wrapped=true;sent=0;
      state=0;
    }
    if(v<0) {state=0;group=0;}
    else if(!state) continue;
    const u32 bits=(v<0?-v:v)>>3;
    if((bits^state)&1) {state=0;continue;}
    group=(group<<3)|(bits>>1);
    if(++state<8) continue;
    place=((group*SOUND_UNMIX)&0xffffff)*8+7;
    if(place>=0x400000) {state=0;continue;}
    if(!wrapped) continue;
    const u32 from=place-sent;
    if(!mark) {begin=from+1;mark=place;markTime=pos;}
    else if(begin!=from+1) return;
    else {endTime=pos;++count;}
  }
  --begin;
  // the end is seen some samples later if they are the same by chance. Loops start at whole words
  const u32 late=begin&(wide?1:3);
  begin-=late;end-=late;
  const u32 samples=end-begin,bytes=samples<<wide,address=0x2000000+(begin<<wide);
  if(end<=begin||((bytes|address)&3)) return;
  const u32 timer=divide((endTime-markTime)*256+samples*count/2,samples*count);
  const u32 all=samples*timer;
  // where it was when the engine started: timers of the game are of that time
  divide((mark-begin)*timer+position(start+markTime,all),all);
  l->address=address;l->size=bytes>>2;l->timer=-timer;l->wait=left?left->wait:rest>>8;
  ++share.regs7.loops;
}

// all: false - only the captures, everything else still plays
static void soundStart(bool all)
{
  SRegs7* r=&share.regs7;
  R16(0x4000508)=0;
  u32 most=0,started=0;
  const SLoop* both=0;
  if(all) for(u32 ii=0;ii<16;++ii) for(u32 jj=0;jj<3;++jj) R8(SOUND(ii,jj))=r->sound[ii]>>(jj*8);
  const u32 loops=r->loops>LOOPS?0:r->loops;
  for(u32 ii=0;ii<loops;++ii)
  {
    SLoop* l=r->loop+ii;
    if(!all&&!l->capture) continue;
    if(l->capture)
    {
      // left and right have to stay together
      if(both&&(u16)(l->timer-both->timer+16)<=32) {l->timer=both->timer;l->wait=both->wait;} else captureAlarm(l);
      both=l;
      R32(0x4000510+(l->channel>>1)*8)=l->address;R16(0x4000514+(l->channel>>1)*8)=l->size;
      // The game can mix the echo into its own capture again (rooms in Zelda Spirit Tracks). Nobody made it lower in the menu, so it
      // got louder each time: it starts with silence, and not before the game runs
      if(!all)
      {
        for(u32 jj=l->size;jj--;) R32(l->address+jj*4)=0;
        resume.capture=r->capture;
        resume.echo[l->channel>>1]=r->sound[l->channel]|0x80000000;
      }
    }
    R32(SOUND(l->channel,0))=r->sound[l->channel]&0x7fffffff;
    R32(SOUND(l->channel,4))=l->address;
    R16(SOUND(l->channel,8))=l->timer;R16(SOUND(l->channel,10))=l->point;
    R32(SOUND(l->channel,12))=l->size;
    if(l->wait>most) most=l->wait;
  }
  timeStart();
  resume.data[0]=most;resume.flags=0x78;
  if(timeGame) {resume.data[0]=most*8+(all?timeLast:0);resume.data[1]<<=3;resume.timer=0x4000100;resume.flags=0x18;}
  if(!all) return;
  const u32 start=timeNow();
  for(u32 now=0;now<most||started!=(1u<<loops)-1;now=timeNow()-start)
  {
    u32 capture=0; //left and right start at the same time, so nothing else is done between them
    for(u32 ii=0;ii<loops;++ii)
    {
      const SLoop* l=r->loop+ii;
      if((started&(1<<ii))||now+l->wait<most) continue;
      started|=1<<ii;
      R32(SOUND(l->channel,0))=r->sound[l->channel]|0x80000000;
      if(l->capture) capture|=0xff<<(l->channel>>1)*8;
    }
    if(capture) R16(0x4000508)|=r->capture&capture;
  }
}

static void timersLoad(u32 count)
{
  for(u32 ii=0;ii<count;++ii)
  {
    R16(0x4000102+ii*4)=0;
    R16(0x4000100+ii*4)=share.regs7.timer[ii][0];
    R16(0x4000102+ii*4)=share.regs7.timer[ii][1];
    R16(0x4000100+ii*4)=0; //reload value of the sdk, can not be read
  }
}

/*
A game fills the parts of a stream in turn, called by an alarm of the sdk, and counts them itself. Alarms are lost in the menu, but
the sound goes on: later the game would write to the part which is played. So each alarm is moved to the time when the sound is at
the place again where it was at the next alarm. Works for streams of 2, 4 or 8 parts.
*/
static void later(u32* p,s32 move) {*(long long __attribute__((aligned(4),may_alias))*)p+=move;}
static bool inArm7(const u32* p) {return (u32)p>=0x37f8000&&(u32)p<0x3810000-64&&!((u32)p&3);}
static void alarmsMove(void)
{
  enum {FIRE=3,BEFORE=5,AFTER=6,NODES=32}; //OSAlarm: function, argument, tag, time (2), before, after, period (2), start (2)
  u32* list=0;
  // The clock of the game goes on from the time when arm7 stopped. It must not end twice before the game runs: memory at the place of
  // the engine still has to come back from the card, 125 ms are enough for this. arm9 knows the time before the engine and the exact one
  const u32 all=timeNow()-timeFirst+(share.to>>3); //in units of 8 ticks
  const s32 fine=(short)(share.time-all*8);
  const u32 entry=(R16(0x4000100)-all*8-fine)&0xffff;
  share.regs7.timer[0][0]=entry;
  timersLoad(1);
  R32(0x4000214)=8;
  for(u32* p=(u32*)0x37f8000;p<(u32*)0x3810000-16;++p)
  {
    // sound alarm: on and number, first time (2), period (2), OSAlarm
    const u32 period=p[3];
    if((p[0]&0xffff00ff)!=1||p[12]!=period||(p[2]|p[4]|p[13])||period-0x100>=0xbf00||((p[6]^p[0])&0xffffff00)||(p[6]&0xff)>7) continue;
    u32* a=p+5;
    s32 next=(a[FIRE]-entry)&0xffff; //at the start of the menu
    if((u32)next>period) next-=0x10000;
    divide(all,period);
    s32 wait=next-(s32)(rest*8)-fine;
    while(wait<(s32)share.to) wait+=period*8; //it would be lost before that, memory comes back from the card
    const s32 move=wait-next;
    later(a+FIRE,move);later(a+FIRE+6,move);
    list=a;
  }
  if(!list) return;
  // the list of the sdk is in order of the time
  for(u32 ii=0;ii<NODES&&inArm7((u32*)list[BEFORE]);++ii) list=(u32*)list[BEFORE];
  u32* node[NODES];
  u32 count=0;
  for(u32* a=list;a&&count<NODES;a=(u32*)a[AFTER]) {if(!inArm7(a)) return;node[count++]=a;}
  const u32 first=(u32)node[0],last=(u32)node[count-1];
  for(u32 ii=1;ii<count;++ii) for(u32 jj=ii;jj;--jj)
  {
    u32 *a=node[jj-1],*b=node[jj];
    if((s32)(b[FIRE]-a[FIRE])>=0) break;
    node[jj-1]=b;node[jj]=a;
  }
  u32* queue=0;
  for(u32* p=(u32*)0x37f8000;p<(u32*)0x3810000-1&&!queue;++p)
  {
    if(p[0]!=first||p[1]!=last) continue;
    queue=p;
    for(u32 ii=0;ii<count;++ii) if(p==node[ii]+BEFORE) queue=0;
  }
  if(queue)
  {
    for(u32 ii=0;ii<count;++ii)
    {
      node[ii][BEFORE]=ii?(u32)node[ii-1]:0;
      node[ii][AFTER]=ii+1<count?(u32)node[ii+1]:0;
    }
    queue[0]=(u32)node[0];queue[1]=(u32)node[count-1];
  }
  if(timers[1][1]&0x80) //the sdk looks at the list then
  {
    R16(0x4000106)=0;
    R16(0x4000104)=0xffff;
    R16(0x4000106)=timers[1][1];
  }
}

void main7(void)
{
  SRegs7* r=&share.regs7;
  for(u32 ii=0;ii<4;++ii) {timers[ii][0]=R16(0x4000100+ii*4);timers[ii][1]=R16(0x4000102+ii*4);}
  // A timer of the sdk can have ended already, but its interrupt can not be set again: go back to the time before it
  const u32 flags=R32(0x4000214);
  if(flags&0x10) timers[1][0]=0xffff;
  if((flags&8)&&(timers[0][1]&0x80)) {time=(timers[0][0]+1)>>3;timers[0][0]=0xffff;}
  for(u32 ii=0;ii<16;++ii) r->sound[ii]=R32(0x4000400+ii*16);
  for(u32 ii=0;ii<4;++ii) {r->timer[ii][0]=timers[ii][0];r->timer[ii][1]=timers[ii][1];}
  r->capture=R16(0x4000508);
  timeFirst=time;
  timeOn=!((timers[2][1]|timers[3][1])&0x80);
  timeGame=!timeOn&&(timers[0][1]&0x83)==0x81;
  timeAny=timeOn||timeGame;
  if(timeAny) timeStart();
  const u16 soundCnt=R16(0x4000500);
  const u16 spiCnt=R16(0x40001c0);
  R16(0x4000500)=soundCnt&~0x7f;
  const u32 count=fifoTake(r->fifo);
  r->fifoCount=count;
  share.ready=1;
  while(1)
  {
    const u32 cmd=share.cmd;
    timeNow(); //only reads if there is no clock
    if(cmd==CMD_NONE) continue;
    if(cmd==CMD_COPY) copy((u32*)share.to,(const u32*)share.from,(const u32*)(share.from+share.size));
    else if(cmd==CMD_REGS_SAVE)
    {
      copy(r->cpu,banks7,banks7+23);
      copy(r->context,context7,context7+10);
      r->ie=R32(0x4000210);r->ime=R32(0x4000208);
      r->soundCnt=soundCnt;r->bias=R16(0x4000504);r->power=R16(0x4000304);
      r->ipc=R16(0x4000180);r->fifoCnt=FIFO_CNT;r->disp=R16(0x4000004);r->spi=spiCnt;
    }
    else if(cmd==CMD_REGS_LOAD)
    {
      copy(banks7,r->cpu,r->cpu+23);
      copy(context7,r->context,r->context+10);
      // Sounds end here, the game starts next ones as usual. The ones without end start again later
      R16(0x4000508)=0;
      for(u32 ii=0;ii<16;++ii) R32(SOUND(ii,0))=r->sound[ii]&0x7fffffff;
      R16(0x4000504)=r->bias;R16(0x4000304)=r->power;
      R16(0x4000180)=r->ipc&0x4f00;FIFO_CNT=(r->fifoCnt&0x8404)|8;
      R16(0x4000004)=r->disp&0xffb8;R16(0x40001c0)=r->spi&~0x80;
      R32(0x4000210)=r->ie;R32(0x4000208)=r->ime;
    }
    else if(cmd==CMD_INPUT) input();
    else if(cmd==CMD_CLOCK) clock();
    else if(cmd==CMD_LIGHT) light();
    else if(cmd==CMD_ECHO)
    {
      // captures of the state or of the running game
      share.from=share.to=0;
      for(u32 ii=0;ii<2;++ii) if(CAPTURE(ii)&0x80) (&share.from)[ii]=R32(0x4000510+ii*8)&0x7fffffc;
      for(u32 ii=0;ii<r->loops&&ii<LOOPS;++ii) if(r->loop[ii].capture) (&share.from)[r->loop[ii].channel>>1]=r->loop[ii].address;
    }
    else if(cmd==CMD_SOUND_FIND) soundFind();
    else if(cmd==CMD_SOUND_MEASURE)
    {
      soundMeasure(share.from,(const volatile signed char*)share.to);
      R16(0x4000508)=0; //it would write in memory of the game
    }
    else break;
    share.cmd=CMD_NONE;
  }
  const bool loaded=share.size&RESUME_LOADED;
  R16(0x40001c0)=(loaded?r->spi:spiCnt)&~0x80;
  // Time goes on in the menu too: the game would lose alarms, and with them the half of a capture it has to work on
  const u32 all=share.size;
  if(!all&&timeAny&&share.from)
  {
    if(timeGame) r->loops=0; //other sounds than captures do not matter here
    if(!r->loops) for(u32 ch=1;ch<4;ch+=2)
    {
      SLoop* l=loopAdd(ch);
      l->address=((const u32*)share.from)[ch>>1];l->size=0;l->capture=1;
      if(captureAlarm(l)) ++r->loops;
    }
    share.size=r->loops;
  }
  if(share.size) soundStart(all);
  else if(timeAny&&share.to) alarmsMove();
  if(resume.data[1]) for(u32 ii=0;ii<2;++ii) {if(ii||!timeGame) R16(0x4000102+ii*4)=0;resume.data[2+ii]=r->timer[ii][0]|(r->timer[ii][1]<<16);if(loaded) resume.timers[ii]=r->timer[2+ii][0]|(r->timer[2+ii][1]<<16);}
  else if(!timeGame&&(timeOn||share.size)) {R16(0x400010a)=0;R16(0x400010e)=0;}
  R32(0x4000214)=resume.flags; //0 if soundStart was not needed
  if(share.size&&!resume.data[1]) timersLoad(loaded?4:2);
  fifoGive(share.regs9.fifo,share.regs9.fifoCount);
  resume.sound=loaded?r->soundCnt:soundCnt; //the game does not run yet, see engine.s
  R16(0x4000500)=resume.sound&~0x7f;
  share.ready=0;
  share.cmd=CMD_NONE;
}
