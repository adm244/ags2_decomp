#ifndef _FAKE_TIME_H
#define _FAKE_TIME_H
struct time { int ti_hund, ti_sec, ti_min, ti_hour; };
struct date { unsigned short da_year; unsigned char da_day, da_mon; };
extern void gettime(struct time*);
extern void getdate(struct date*);
extern long time(long*);
#endif
