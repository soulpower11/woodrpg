#pragma once
#include <stddef.h>
extern "C" {size_t strlen(const char*);int strcmp(const char*,const char*);char* strcpy(char*,const char*);char* strncat(char*,const char*,size_t);char* strcat(char*,const char*);
char* strrchr(const char*,int);char* strstr(const char*,const char*);void* memcpy(void*,const void*,size_t);void* memset(void*,int,size_t);int memcmp(const void*,const void*,size_t);void* memmove(void*,const void*,size_t);}
