/* Device table interface used by Wood (same layout as 2010-2011 devkitARM).
   Written for the Wood port so the source builds with a stock arm-none-eabi GCC. */
#ifndef __iosupp_h__
#define __iosupp_h__
#include <reent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/statvfs.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { STD_IN, STD_OUT, STD_ERR, STD_MAX=16 };
typedef struct { unsigned int device; void* fileStruct; } __handle;
typedef struct { int device; void* dirStruct; } DIR_ITER;
typedef struct {
  const char* name;
  int structSize;
  int (*open_r)(struct _reent*,void*,const char*,int,int);
  int (*close_r)(struct _reent*,int);
  ssize_t (*write_r)(struct _reent*,int,const char*,size_t);
  ssize_t (*read_r)(struct _reent*,int,char*,size_t);
  off_t (*seek_r)(struct _reent*,int,off_t,int);
  int (*fstat_r)(struct _reent*,int,struct stat*);
  int (*stat_r)(struct _reent*,const char*,struct stat*);
  int (*link_r)(struct _reent*,const char*,const char*);
  int (*unlink_r)(struct _reent*,const char*);
  int (*chdir_r)(struct _reent*,const char*);
  int (*rename_r)(struct _reent*,const char*,const char*);
  int (*mkdir_r)(struct _reent*,const char*,int);
  int dirStateSize;
  DIR_ITER* (*diropen_r)(struct _reent*,DIR_ITER*,const char*);
  int (*dirreset_r)(struct _reent*,DIR_ITER*);
  int (*dirnext_r)(struct _reent*,DIR_ITER*,char*,struct stat*);
  int (*dirclose_r)(struct _reent*,DIR_ITER*);
  int (*statvfs_r)(struct _reent*,const char*,struct statvfs*);
  int (*ftruncate_r)(struct _reent*,int,off_t);
  int (*fsync_r)(struct _reent*,int);
  void* deviceData;
  int (*chmod_r)(struct _reent*,const char*,mode_t);
  int (*fchmod_r)(struct _reent*,int,mode_t);
} devoptab_t;
extern const devoptab_t* devoptab_list[];
typedef struct { void (*exit)(int); int (*gettod_r)(struct _reent*,struct timeval*,struct timezone*); } __syscalls_t;
extern __syscalls_t __syscalls;
int AddDevice(const devoptab_t*);
int FindDevice(const char*);
int RemoveDevice(const char*);
void setDefaultDevice(int);
const devoptab_t* GetDeviceOpTab(const char*);
__handle* __get_handle(int fd);
DIR_ITER* diropen(const char*);
int dirreset(DIR_ITER*);
int dirnext(DIR_ITER*,char*,struct stat*);
int dirclose(DIR_ITER*);
#ifdef __cplusplus
}
#endif
#endif
