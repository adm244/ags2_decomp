unsigned int __dpmi_set_segment_limit(unsigned int selector, unsigned short limit_low, unsigned short limit_high) {
  unsigned int result;
  unsigned short ax, dx, cx;
  __asm__ volatile (
    "push %%ebx\n\t"
    "mov %%ebx, %1\n\t"
    "mov %%dx, %2\n\t"
    "mov %%cx, %3\n\t"
    "mov $0x8, %%ax\n\t"
    "int $0x31\n\t"
    "jae 1f\n\t"
    "mov %%ax, 0x13a290\n\t"
    "mov $0xffffffff, %%eax\n\t"
    "jmp 2f\n"
    "1:\n\t"
    "xor %%eax, %%eax\n"
    "2:\n\t"
    "pop %%ebx"
    : "=a"(result), "+m"(selector), "+m"(limit_low), "+m"(limit_high)
    : "0"(result), "1"(selector), "2"(limit_low), "3"(limit_high)
    : "memory", "cc"
  );
  return result;
}
