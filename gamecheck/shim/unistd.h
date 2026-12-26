#pragma once
#include <stddef.h>
typedef long off_t;typedef long ssize_t;
#define SEEK_SET 0
#define SEEK_END 2
extern "C" {int close(int);off_t lseek(int,off_t,int);ssize_t read(int,void*,size_t);}
struct stat {off_t st_size;};extern "C" int fstat(int,struct stat*);
