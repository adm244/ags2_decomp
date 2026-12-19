#include <dos.h>

void getdate(struct date_time *dt) {
  char buffer[0x34];
  buffer[0x17] = 0x2a;
  __dpmi_int(0x21, &buffer, 0);
  dt->year = *((unsigned short *)&buffer[0x1c]);
  dt->day = buffer[0x1f];
  dt->month = buffer[0x20];
}
