/* devkitARM style directory functions */
#ifndef __WOOD_SYS_DIR_H__
#define __WOOD_SYS_DIR_H__

#include <sys/stat.h>
#include <dirent.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef DIR DIR_ITER;
DIR_ITER* diropen(const char* path);
int dirnext(DIR_ITER* dir,char* filename,struct stat* st); // fat attributes are in WOOD_ATTR(st)
int dirclose(DIR_ITER* dir);

#ifdef __cplusplus
}
#endif

#define st_fat_attributes st_rdev

#endif
