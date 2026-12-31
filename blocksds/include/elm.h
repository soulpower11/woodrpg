/* Filesystem calls of Wood on top of BlocksDS (libnds + FatFs). See blocksds/arm9/filesystem.c */
#ifndef __ELM_H__
#define __ELM_H__

#include <stdint.h>
#include <sys/stat.h>
#include <sys/dir.h>

#ifdef __cplusplus
extern "C" {
#endif

int ELM_Mount(void); // bit 0 is set on error
void ELM_Unmount(void);
#ifndef __cplusplus
#include <stdbool.h>
#endif
const char* cardAddedDriver(bool aUsed); // name of the driver a program has added to Wood, or NULL
bool cardUseOwnDriver(void); // before the start of a game, false if the driver of Wood does not work on this card
int ELM_ClusterSizeFromDisk(int disk,uint32_t* size);
int ELM_ClustersFromDisk(int disk,uint32_t* clusters);
int ELM_FreeClustersFromDisk(int disk,uint32_t* clusters);
int ELM_SectorsPerClusterFromHandle(int fildes,uint32_t* per);
// first call: cluster=1, returns next cluster or 0
uint32_t ELM_GetFAT(int fildes,uint32_t cluster,uint32_t* sector);
void ELM_FindPlace(uint32_t size); // the next new file comes in one piece if the card has a place for it

static inline void NandFast(void) {}
static inline void NandFlush(void) {}

#ifdef __cplusplus
}
#endif

#define MAX_FILENAME_LENGTH 768 // 256 UCS-2 characters encoded into UTF-8 can use up to 768 UTF-8 chars

#endif
