#if defined(CARD_dstt)
#include "card_dstt.h"
#elif defined(CARD_ezp)
#include "card_ezp.h"
#elif defined(CARD_dspico)
#include "card_dspico.h"
#elif defined(CARD_edge)
#include "card_edge.h"
#elif defined(CARD_ncard)
#include "card_ncard.h"
#elif defined(CARD_ak2)
#include "card_ak2.h"
#elif defined(CARD_r4ds)
#include "card_r4ds.h"
#else
#include "card_ace3dsp.h"
#endif
#include "rts.h"

#include "config.h"
#include <stdbool.h>

enum {CMD_NONE,CMD_COPY,CMD_REGS_SAVE,CMD_REGS_LOAD,CMD_RESUME,CMD_INPUT,CMD_CLOCK,CMD_LIGHT,CMD_ECHO,CMD_SOUND_FIND,CMD_SOUND_MEASURE};
enum {RESUME_LOADED=1,RESUME_SOUND=2}; //size of CMD_RESUME


// A sound without end that has to be started again after a load. wait: position in the loop as time, unit is 512 cycles
typedef struct {u32 address,size;u16 point,timer;u32 wait:24,channel:4,capture:1;} SLoop;
#define LOOPS 12

typedef struct
{
  u32 cpu[23],context[10];
  u32 sound[16];
  u32 ie,ime,vcount;
  u16 soundCnt,bias,power,ipc,fifoCnt,disp,spi,capture;
  u16 timer[4][2];
  u32 fifoCount,fifo[16];     //messages for arm7
  u32 loops;SLoop loop[LOOPS];
} SRegs7;

typedef struct
{
  u32 cpu[23];
  u32 io[64];
  u8 vram[12];
  u32 banks,exmem;
  u32 fifoCount,fifo[16];     //messages for arm9
} SRegs9;

typedef struct
{
  volatile u32 cmd,ready;     //ready: arm7 is in the engine
  volatile u32 from,to,size;
  u32 back;                   //code of the stub for the end of arm7
  volatile u32 keys,touch,date,time;  //X, Y in keys; touch: x|y<<8, -1 - no touch
  union {SRegs7 regs7;u32 sector7[128];};
  union {SRegs9 regs9;u32 sector9[128];};
} SShare;
// Caches of arm9 do not see what arm7 writes, so arm9 takes it from the mirror of main memory
_Static_assert(sizeof(SRegs7)<=512,"one sector");
extern SShare shareData;
#ifdef __ARM_ARCH_4T__
#define share shareData
#else
#define share (*(SShare*)((u32)&shareData+0x400000))
#endif
extern u32 banks9[23],banks7[23],context7[10];

// Description of a capture in the game: address left and right, size, size of a part, number of the part. 2, 4 or 8 parts
static inline bool echoParts(const u32* m)
{
  u32 size=m[3],parts=1;
  do {size*=2;parts*=2;} while(size<m[2]&&parts<8);
  return size&&size==m[2]&&m[4]<parts;
}

#define FIFO_CNT R16(0x4000184)
static inline u32 fifoTake(u32* p)
{
  u32 count=0;
  while(!(FIFO_CNT&0x100)&&count<16) p[count++]=R32(0x4100000);
  return count;
}
static inline void fifoGive(const u32* p,u32 count)
{
  for(u32 ii=0;ii<count&&ii<16;++ii)
  {
    while(FIFO_CNT&2) ;
    R32(0x4000188)=p[ii];
  }
}

// To find what a channel plays: value of sample ii (upper 8 bits) when memory is full of positions, see soundMeasure.
// 8 samples are a group. The first one is negative, each has 3 bits of the number of the group. Neighbours always differ.
// The number is mixed, so the first samples of a loop are different from what is after its end
#define SOUND_SIZE  0x28000 // memory for the capture, one byte for a sample
#define SOUND_MIX   0x9e3779
#define SOUND_UNMIX 0xb382c9
static inline s32 soundPart(u32 group,u32 part)
{
  const s32 v=(((group*SOUND_MIX>>(21-part*3))&7)<<4)|((part&1)<<3)|4;
  return part?v:-v;
}
static inline s32 soundCode(u32 ii) {return soundPart(ii>>3,ii&7);}
