void setup_screens() {
  unsigned short gs_segment = *(unsigned short *)0x13a27e;
  unsigned short ax;

  __asm__ __volatile__(
    "mov dx, %0\n\t"
    "mov ecx, 0xffff3\n\t"
    "mov gs, dx\n\t"
    "mov ax, word ptr gs:[ecx]\n\t"
    : "=r"(ax)
    : "g"(gs_segment)
  );

  if (ax == 0xfd80) {
    *(unsigned int *)0x13a26c = 0xa0000;
    *(unsigned int *)0x13a268 = 0xa0000;
    return;
  }

  unsigned char al;
  __asm__ __volatile__(
    "mov ecx, 0x449\n\t"
    "mov gs, dx\n\t"
    "mov al, byte ptr gs:[ecx]\n\t"
    : "=a"(al)
  );

  if (al == 0x7) {
    *(unsigned int *)0x13a268 = 0xb0000;
    *(unsigned int *)0x13a26c = 0xb8000;
  } else {
    *(unsigned int *)0x13a268 = 0xb8000;
    *(unsigned int *)0x13a26c = 0xb0000;
  }
}
