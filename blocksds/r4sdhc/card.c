/* R4 SDHC, N5 and clones, program for the controller: commands of the DS, and the way to the boot file on the memory card
   B0 card info   B8 chip id   B9 + BA read a sector   BB + BC write a sector   B4 file for B6, address of its directory entry
   in bytes   B5 the same as sector*16+number, for all places   B6 + B7 read 512 bytes of the file */
typedef unsigned char u8; typedef unsigned int u16; typedef unsigned long u32;
#define INFO 0xb56801f4 /* Wood: addresses are sectors */
/* own program, answer if the last byte of the question is 57: number of the version, hardware (0: B). For A it is in bus_a.asm */
#if defined(CARD_C)
#define VERSION 0x574f040c
#elif defined(CARD_D) /* N5, this program drives the memory card */
#define VERSION 0x574f0461
#else
#define VERSION 0x574f0400
#endif
extern __data u8 cmd[5],req[6];
extern void say(u32 word);
#ifdef CARD_A
extern void boot(void),receive(void),busy(void),done(void),done_bytes(void),take(void);
#define PIECES 300
#define done_direct done_bytes                  /* the sector is always in the buffer */
__xdata __at(0x0000) u8 first[5];               /* the hardware puts each command here, the start program leaves the first one */
__xdata __at(0x000c) u8 given[512];             /* sector from the DS */
__xdata __at(0x023c) u8 kind;                   /* from the start program, 3: the memory card takes numbers of sectors, otherwise bytes */
__xdata __at(0x6d90) u8 buf[512];
__xdata __at(0x6f90) u8 ask[5];                 /* command for the memory card */
__xdata __at(0x6f98) u8 reply[5];
__xdata __at(0x6fc0) u32 from[PIECES];          /* pieces of the file: number of its first sector, and where it is */
__xdata __at(0x7470) u32 where[PIECES];
#else
extern void boot(void),receive(void),busy(void),done(void),done_bytes(void),take(void);
#ifdef CARD_D
extern __data u8 open;                          /* 0 - nothing, 1 - the memory card gives one sector after the other, 2 - it takes them */
extern void start(u8 n); extern u8 fetch(void),store(void); /* 0: not done */
#define done_direct done_bytes                  /* the sector is always in the buffer */
__xdata __at(0x0001) u8 kind;                   /* from the start program, 1: the memory card takes numbers of sectors, otherwise bytes */
#else
extern void done_direct(void),fetch(void),store(void);
#endif
#define PIECES 500
__xdata __at(0x0800) u8 buf[512];
__xdata __at(0x0e04) u8 first[5];               /* the start program leaves the command here that it could not answer */
__xdata __at(0x1000) u32 from[PIECES];          /* pieces of the file: number of its first sector, and where it is */
__xdata __at(0x1800) u32 where[PIECES];
#endif
static __xdata u16 pieces;
static __xdata u32 base,fat,data,next,rootsec;   /* next: the sector after the last one */
static __xdata u8 last,per,big;                  /* last: 0 - nothing yet, 1 - read, 2 - write */
static __xdata u32 fatsize,rootcl;

static u32 le32(u16 at) {u32 r=0;u8 i;__xdata u8* p=buf+at+4;for(i=0;i<4;++i) r=r<<8|*--p;return r;}
static u16 le16(u16 at) {return buf[at]|(u16)buf[at+1]<<8;}
#ifdef CARD_A
/* the hardware talks with the memory card and moves the data by itself, addresses in the memory are halved */
__sfr __at(0x88) GO;                            /* 08 read a sector  18 write a sector  a0 command  02 look if the memory card is busy */
__sfr __at(0x89) STATE;                         /* read: 10 sector done, 20 command done   write: 04, 08 take them back, 02 new command */
__sfr __at(0x8a) CARD;                          /* 10 not busy, 20 no answer, 40 data is wrong */
__sfr __at(0x8d) ASK;
__sfr __at(0x8e) LENGTH;
__sfr __at(0x8f) PLACE;
__sfr __at(0xad) PORT;
static u8 command(u8 n)
{
  u8 k; STATE|=0x02;
  for(k=100;k;--k)
  {
    CARD|=0x20; ask[0]=n|0x40; ASK=0x37; ASK=0xc8; GO|=0xa0;
    while(!(STATE&0x20)) ;
    STATE|=0x08; if(!(CARD&0x20)) return 1;
  }
  return 0;
}
static void address(u32 s) {if(kind!=3) s<<=9;ask[1]=s>>24;ask[2]=s>>16;ask[3]=s>>8;ask[4]=s;}
/* a memory card can be busy for a long time (250 ms) when a write ends. It takes no command then */
static void wait(void)
{
  u32 n; GO|=0x02; for(n=2000000;n&&!(CARD&0x10);--n) ; GO&=0xfd;
}
static void stop(void)
{
  u8 k; if(!last) return;
  for(k=50;k;--k) {ask[1]=ask[2]=ask[3]=ask[4]=0;if(command(12)&&reply[0]==12) break;}
  if(last==2) wait(); last=0;
}
static void move(void) {PLACE=0x36;PLACE=0xc8;LENGTH=0;LENGTH=0xff;}
static void get(u32 s,u8 how)
{
  u8 k,armed=0; how;
  if(last==2) stop();
  for(k=8;k;)
  {
    if(last&&s==next) {move();GO|=0x08;}        /* the memory card goes on by itself */
    else
    {
      stop(); address(s); if(!armed) {move();GO|=0x08;armed=1;} last=1;
      if(!command(18)) {last=2;stop();continue;} /* without an answer there is no data: again, as long as it takes */
    }
    while(!(STATE&0x10)) ;
    STATE|=0x04; armed=0; next=s+1; if(!(CARD&0x40)) return;
    stop(); --k;                                /* once more */
  }
}
static void store(void)
{
  STATE|=0x04; move(); GO|=0x18; PORT&=0x0f;
  while(!(STATE&0x10)) ;
  GO|=0x02; while(!(CARD&0x10)) ;
  GO&=0xfd; STATE|=0x04;
}
#elif defined(CARD_D)
static void address(u32 s) {if(kind!=1) s<<=9;req[0]=s>>24;req[1]=s>>16;req[2]=s>>8;req[3]=s;}
static void get(u32 s,u8 how)
{
  how;
  do if(open!=1||s!=next) {address(s);start(18);} while(!fetch());
  next=s+1;
}
#else
static void address(u32 s) {req[0]=s>>24;req[1]=s>>16;req[2]=s>>8;req[3]=s;}
static void get(u32 s,u8 how) /* 3: for the DS, 4: to the buffer */
{
  address(s); req[4]=how;
  /* after a change between reading and writing the worker starts anew twice: the sector after it does not follow */
  if(last==2) {req[5]=1;next=0xffffffff;} else {req[5]=last&&s==next?2:3;next=s+1;}
  fetch(); last=1;
}
#endif
static void put(u32 s)
{
  u16 i;
  if(!s||s==base) return;                       /* never the partition table or the first sector of the partition */
  if(s>=fat&&s-fat<fatsize) {for(i=0;i<512&&buf[i]==0xff;++i) ;if(i==512) return;} /* no answer from the DS, not a file table */
#ifdef CARD_A
  if(last!=2||s!=next) do {stop();address(s);last=2;} while(!command(25));
  next=s+1; store();
#elif defined(CARD_D)
  do if(open!=2||s!=next) {address(s);start(25);} while(!store());
  next=s+1;
#else
  address(s); req[4]=0;
  if(last!=2) {req[5]=0;next=0xffffffff;} else {req[5]=s==next?1:2;next=s+1;}
  store(); last=2;
#endif
}
static u32 sector(u32 cluster)
{
  u8 k; cluster-=2; for(k=per;k>1;k>>=1) cluster<<=1; return data+cluster;
}
static u32 follow(u32 c) /* next cluster, 0 at the end. The buffer has the sector 'at' of the file table */
{
  static __xdata u32 at; __xdata static u32 s; u16 o;
  if(!c) {at=0;return 0;}
  if(big) {s=fat+(c>>7);o=((u16)c&127)<<2;} else {s=fat+(c>>8);o=((u16)c&255)<<1;}
  if(s!=at) {get(s,4);at=s;}
  c=big?le32(o)&0xfffffff:le16(o);
  if(c<2||(big?c>=0xffffff0:c>=0xfff0)) return 0;
  return c;
}
/* the buffer has the directory entry */
static void map(u16 o)
{
  u32 c=le16(o+26)|(big?(u32)le16(o+20)<<16:0),n=0,e; u16 p=0;
  follow(0);
  while(c)
  {
    from[p]=n; where[p]=sector(c); ++p;
    do {n+=per;e=c+1;c=follow(c);} while(c==e);
    if(p==PIECES-1) break;
  }
  from[p]=n; pieces=p;
}
static __code const u8 name[11]={'_','D','S','_','M','E','N','U','D','A','T'};
static void find(void)
{
  u32 c,s; u8 i,k,n; u16 o;
  get(0,4); base=0;
  if(buf[0]!=0xeb&&buf[0]!=0xe9) {base=le32(454);get(base,4);}
  per=buf[13]; fat=base+le16(14); big=!le16(22); fatsize=big?le32(36):le16(22);
  if(buf[16]==2) fatsize<<=1; rootcl=le32(44); n=le16(17)>>4; data=fat+fatsize+n; c=0;
  if(big) {c=rootcl;s=sector(c);n=per;} else s=data-n;
  for(;;)
  {
    for(k=0;k<n;++k)
    {
      get(s+k,4);
      for(o=0;o<512;o+=32)
      {
        if(!buf[o]) return;
        for(i=0;i<11&&buf[o+i]==name[i];++i) ;
        if(i==11&&!(buf[o+11]&0x18)) {map(o);return;}
      }
    }
    if(!big) return; follow(0); c=follow(c); if(!c) return; s=sector(c);
  }
}
static u32 place(void) {u32 r=cmd[1];r=r<<8|cmd[2];r=r<<8|cmd[3];return r<<8|cmd[4];}
static void piece(u8 how) /* B6: 512 bytes of the file, busy as long as there is nothing */
{
  u32 s=place()>>9; u16 i=0; __xdata u32* f=from+1;
  while(i<pieces&&*f<=s) {++i;++f;}
  if(i==pieces) return;
  get(where[i]+(s-from[i]),how); if(how==3) done_direct(); else done_bytes();
}
void program(void)
{
  u8 i;
  boot(); pieces=0; last=0; for(i=1;i<5;++i) cmd[i]=first[i];
  find(); piece(3);                             /* always B6, its number is not looked at */
  for(;;)
  {
    receive();
    switch(cmd[0])
    {
    case 0xb9: busy(); get(place(),3); done_direct(); break;
    case 0xbb: take();
#ifdef CARD_A
      {u16 k;for(k=0;k<512;++k) buf[k]=given[k];}
#endif
      put(place()); done(); break;
    case 0xb6: busy(); piece(4); break;
    case 0xb5: busy(); get(place()>>4,4);map((u16)(cmd[4]&15)<<5); done(); break;
    case 0xb4: busy(); if(!(cmd[4]&1)) {get(place()>>9,4);map((u16)(cmd[3]&1)<<8|(cmd[4]&0xe0));} done(); break;
#ifndef CARD_A
    case 0xb0: say(cmd[4]==0x57?VERSION:INFO); break;
    case 0xb8: say(0x00000fc2); break;
#endif
    default: busy();
    }
  }
}
