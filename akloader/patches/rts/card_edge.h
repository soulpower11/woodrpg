/*
    card_edge.h - EDGE
    Card access for save states. Commands are in libioedge/README.md
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
*/

#include "card.h"
#include "../../../libioedge/include/edge_commands.h"
#define EC_TEXT_(x) #x
#define EC_TEXT(x) EC_TEXT_(x)
#ifdef _KERNEL_cyclods
#define CARD_ONE(shift) 1 // always one sector at a time: more is not tested
#define CARD_SLOW true
#else
#define CARD_ONE(shift) CARD_SHIFT(shift)
#define CARD_SLOW (shift!=0) // not SDHC: 25 to 32 ms for each sector. SDHC writes many in one go, 0.3 ms
#endif
#define CARD_ID 6
#define CARD_SHIFT(x) ((u8)(x)) // the upper half is the address of the memory card
#define CARD_PACK 1 // states are compressed, but only if CARD_SLOW
#define CARD_COMPARE 1 // what is on the card already is not written again, only if CARD_SLOW
#define CARD_STREAM 1 // a read stays open between reads of the game, sdState shows it

// 0x40001a0 in a register: the stub has to be small, the compiler would make a number of each address
static inline volatile u32* CARD_BASE(void) {volatile u32* io=(volatile u32*)0x40001a0;asm("":"+r"(io));return io;}

// Sends the command and waits until the card is ready. If this takes over half a second, a write would go on with zeros in the
// sectors behind it: it is stopped and nothing more is written, the console stays there
// cmd - first bytes of the command, value - SD address. In assembler because the stub has to be small
static void __attribute__((naked,noinline)) cardRunSd(u32 cmd,u32 value)
{
  asm(".syntax unified\n"
  "  push {r4-r7,lr}\n"
  "  ldr r3,3f\n"
  "  movs r2,#0x80\n"
  "  strb r2,[r3,#1]\n"
  "  lsrs r2,r1,#16\n"
  "  strb r2,[r3,#12]\n"
  "  lsrs r2,r1,#8\n"
  "  strb r2,[r3,#13]\n"
  "  strb r1,[r3,#14]\n"
  "  movs r2,#0\n"
  "  strb r2,[r3,#15]\n"
  "  lsrs r1,r1,#24\n"      //top byte is in the first word
  "  lsls r1,r1,#24\n"
  "  orrs r0,r1\n"
  "  ldr r4,3f+4\n"
  "  ldr r5,3f+8\n"
  "  ldr r6,3f+12\n"
  "  movs r7,#1\n"
  "  lsls r7,r7,#15\n"
  "0: str r0,[r3,#8]\n"
  "  str r4,[r3,#4]\n"
  "1: ldr r1,[r3,#4]\n"
  "  lsls r1,r1,#8\n"       //data ready
  "  bpl 1b\n"
  "  ldr r1,[r5]\n"
  "2: ldr r2,[r3,#4]\n"
  "  cmp r2,#0\n"           //busy
  "  blt 2b\n"
  "  movs r2,#0\n"
  "  str r2,[r3,#12]\n"     //no address in the commands after it
  "  cmp r0,#" EC_TEXT(EC_STATUS) "\n"
  "  bne 4f\n"
  "  tst r1,r6\n"
  "  bne 5f\n"
  "4: movs r0,#" EC_TEXT(EC_STATUS) "\n"
  "  movs r2,#0xff\n"       //not too often: at full speed about one of 100 writes gets no answer (2 GB card)
  "7: subs r2,#1\n"
  "  bne 7b\n"
  "  subs r7,#1\n"
  "  bne 0b\n"
  "  ldr r0,3f+16\n"
  "  str r0,[r3,#8]\n"
  "  str r4,[r3,#4]\n"
  "6: b 6b\n"
  "5: pop {r4-r7,pc}\n"
  "  .align 2\n"
  "3: .word 0x040001a0,0xa7406000,0x04100010,0x01010101,0x004c0000+(" EC_TEXT(EC_STOP_WRITE) "<<8)+" EC_TEXT(EC_SD) "\n");
}

static void __attribute__((noinline)) cardMove(u32 cmd,u32 romcnt,u32* p)
{
  volatile u32* io=CARD_BASE();
  u32 st;
  ((volatile u8*)io)[1]=0x80;
  io[2]=cmd;
  io[1]=romcnt;
  do
  {
    st=io[1];
    if(st&0x800000)
    {
      if((s32)(romcnt<<1)<0) CARD_DATA=*p++;
      else *p++=CARD_DATA;
    }
  } while(st&0x80000000);
}

static inline void cardReadOpen(u32 sector) {cardRunSd(0x00520200|EC_SD,sector);}
static inline void cardReadData(u32* p) {cardMove(EC_TAKE,0xa1406000,p);}
static inline void cardReadNext(u32 sector) {cardRunSd(0x0600|EC_SD,0);}
static inline void cardReadStop(void) {cardRunSd(0x004c0000|(EC_ANSWER<<8)|EC_SD,0);}

// The memory card itself says that it is ready, state "transfer". p - memory for the answer, 512 bytes. 0 - no memory
static void cardStatus(u32 shift,u32* p)
{
  u32 first;
  do
  {
    cardRunSd(0x004d0100|EC_SD,shift>>16<<16);
#ifdef CARD_STUB
    cardMove(EC_ANSWER,0xa1406000,p);
    first=p[0];
#else
    volatile u32* io=CARD_BASE();
    u32 st,count=0;
    first=0;
    io[2]=EC_ANSWER;
    io[1]=0xa1406000;
    do
    {
      st=io[1];
      if(st&0x800000) {const u32 data=CARD_DATA;if(!count++) first=data;}
    } while(st&0x80000000);
#endif
  } while(((first>>24)&0x1f)!=9);
}

// The card gets the data first, then the command to write it. SDHC: many sectors with CMD25. Others: only CMD24 and
// CMD13 for each sector, with CMD25 some writes do not end there
#ifdef CARD_STUB
static inline void cardWriteAll(u32 sector,u32* p,u32 count,u32 shift)
{
  u32 cmd=CARD_ONE(shift)?(0x00580300|EC_SD):(0x00590300|EC_SD),address=sector<<CARD_SHIFT(shift);
  do
  {
    cardMove(EC_GIVE,0xe1406000,p);
    cardRunSd(cmd,address);
    if(CARD_ONE(shift)) {cardStatus(shift,p);address+=1<<CARD_SHIFT(shift);} //what was at p is written. SDHC counts sectors, others bytes
    else {cmd=0x0700|EC_SD;address=0;}
    p+=128;
  } while(--count);
  if(!CARD_ONE(shift)) cardRunSd(0x004c0000|(EC_STOP_WRITE<<8)|EC_SD,0);
}
#else
static u32 cardWriting,cardShift;
static inline void cardWriteOpen(u32 sector) {cardWriting=0;}
static void cardWriteData(u32 sector,const u32* p)
{
  const u32 one=CARD_ONE(cardShift);
  cardMove(EC_GIVE,0xe1406000,(u32*)p);
  if(cardWriting) cardRunSd(0x0700|EC_SD,0);
  else cardRunSd(one?(0x00580300|EC_SD):(0x00590300|EC_SD),sector);
  if(one) cardStatus(cardShift,0); else cardWriting=1;
}
static inline void cardWriteStop(void)
{
  if(!cardWriting) return;
  cardRunSd(0x004c0000|(EC_STOP_WRITE<<8)|EC_SD,0);
  cardStatus(cardShift,0);
  cardWriting=0;
}
#endif
