#pragma once
// Replacement of libnds for the loader in the game check: memory of the console is the memory of the program
#ifndef CHECK_NDS_H
#define CHECK_NDS_H
#include <stdint.h>
#include <stddef.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
typedef int8_t s8;typedef int16_t s16;typedef int32_t s32;typedef int64_t s64;
typedef volatile u8 vu8;typedef volatile u16 vu16;typedef volatile u32 vu32;
#define BIT(n) (1<<(n))
#define ALIGN(m) __attribute__((aligned(m)))
#define MAX_FILENAME_LENGTH 768 // systemfilenames of the loader
#define PACKED __attribute__((packed))
#define ITCM_CODE
#define DTCM_BSS
#define DTCM_DATA
#include <string.h>
#define RGB15(r,g,b) ((r)|((g)<<5)|((b)<<10))
typedef struct
{
  char gameTitle[12];
  char gameCode[4];
  char makercode[2];
  u8 unitCode,deviceType,deviceSize;
  u8 reserved1[9];
  u8 romversion,flags;
  u32 arm9romOffset,arm9executeAddress,arm9destination,arm9binarySize;
  u32 arm7romOffset,arm7executeAddress,arm7destination,arm7binarySize;
  u32 filenameOffset,filenameSize,fatOffset,fatSize;
  u32 arm9overlaySource,arm9overlaySize,arm7overlaySource,arm7overlaySize;
  u32 cardControl13,cardControlBF,bannerOffset;
  u16 secureCRC16,readTimeout;
  u32 unknownRAM1,unknownRAM2,bfPrime1,bfPrime2,romSize,headerSize;
} tNDSHeader;
#define __NDSHeader ((tNDSHeader*)0x27ffe00)
// no second processor: it gives keys for encrypted dumps only, check.cpp reports these
#define FIFO_USER_02 0
#define FIFO_USER_03 1
static inline void fifoSendValue32(int c,u32 v) {(void)c;(void)v;}
static inline int fifoCheckValue32(int c) {(void)c;return 1;}
static inline u32 fifoGetValue32(int c) {(void)c;return 1;}
#ifdef __cplusplus
extern "C"
#endif
u32 swiCRC16(u16 aCrc,void* aData,u32 aSize);
static inline void DC_FlushAll(void) {}
static inline void DC_InvalidateAll(void) {}
static inline void DC_FlushRange(const void* a,u32 b) {(void)a;(void)b;}
static inline void DC_InvalidateRange(const void* a,u32 b) {(void)a;(void)b;}
#endif
