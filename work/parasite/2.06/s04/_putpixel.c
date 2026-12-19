void _putpixel(int edi, int ebx, int esi, int eax) {
  char al;
  __asm__ __volatile__ (
    "mov %%eax, %0\n\t"
    : "=m"(al)
    : "a"(eax)
  );
  bmp_write_line(esi, edi);
  __asm__ __volatile__ (
    "mov %0, %%dl\n\t"
    "mov %%fs:(%%edi,%%ebx,1), %%dl\n\t"
    :
    : "m"(al), "D"(edi), "b"(ebx)
    : "memory"
  );
}
