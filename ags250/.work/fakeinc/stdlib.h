#ifndef _FAKE_STDLIB_H
#define _FAKE_STDLIB_H
#include <stddef.h>
extern void *malloc(size_t);
extern void *calloc(size_t,size_t);
extern void *realloc(void*,size_t);
extern void free(void*);
extern int atoi(const char*);
extern long atol(const char*);
extern char *getenv(const char*);
extern void exit(int);
extern int system(const char*);
extern int rand(void);
extern void srand(unsigned);
extern void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#endif
