int __dpmi_free_ldt_descriptor(unsigned int selector) {
  unsigned int eax;
  unsigned short ax;

  ax = 0x1;
  __asm__ __volatile__ ("int $0x31" : "=a"(ax) : "a"(ax));
  if (ax >= 0) {
    eax = 0;
  } else {
    *(unsigned short *)0x13a290 = ax;
    eax = 0xffffffff;
  }
  return eax;
}
