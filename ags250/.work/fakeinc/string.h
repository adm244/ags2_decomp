#ifndef _FAKE_STRING_H
#define _FAKE_STRING_H
#include <stddef.h>
extern char *strcpy(char*,const char*);
extern char *strncpy(char*,const char*,size_t);
extern char *strcat(char*,const char*);
extern int strcmp(const char*,const char*);
extern int strncmp(const char*,const char*,size_t);
extern int strnicmp(const char*,const char*,size_t);
extern int stricmp(const char*,const char*);
extern size_t strlen(const char*);
extern char *strchr(const char*,int);
extern char *strstr(const char*,const char*);
extern void *memcpy(void*,const void*,size_t);
extern void *memset(void*,int,size_t);
extern void *memmove(void*,const void*,size_t);
extern int memcmp(const void*,const void*,size_t);
#endif
