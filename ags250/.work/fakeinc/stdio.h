#ifndef _FAKE_STDIO_H
#define _FAKE_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct _FILE FILE;
extern FILE *fopen(const char*,const char*);
extern int fclose(FILE*);
extern size_t fread(void*,size_t,size_t,FILE*);
extern size_t fwrite(const void*,size_t,size_t,FILE*);
extern int fseek(FILE*,long,int);
extern long ftell(FILE*);
extern int feof(FILE*);
extern int fgetc(FILE*);
extern int fputc(int,FILE*);
extern int fprintf(FILE*,const char*,...);
extern int printf(const char*,...);
extern int sprintf(char*,const char*,...);
extern int sscanf(const char*,const char*,...);
extern char *fgets(char*,int,FILE*);
extern int fflush(FILE*);
extern int remove(const char*);
extern int rename(const char*,const char*);
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif
