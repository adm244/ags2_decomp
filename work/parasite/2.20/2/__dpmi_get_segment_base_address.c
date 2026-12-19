unsigned long __dpmi_get_segment_base_address(unsigned int selector, void *address) {
  unsigned int ax;
  __asm__ volatile (
    "mov %%ax, %w0\n\t"
    "int $0x31\n\t"
    "jae 1f\n\t"
    "mov %w0, %w1\n\t"
    "movl $0xffffffff, %%eax\n\t"
    "jmp 2f\n\t"
    "1:\n\t"
    "mov %%edx, (%%edi)\n\t"
    "mov %%ecx, 2(%%edi)\n\t"
    "xor %%eax, %%eax\n\t"
    "2:"
    : "=r"(ax)
    : "m"(ds:0x13a290)
  );

  if (ax != 0xFFFF) {
    ((unsigned long *)address)[0] = edx;
    ((unsigned short *)address)[2] = cx;
    return 0;
  }
  return 0xFFFFFFFF;
}
