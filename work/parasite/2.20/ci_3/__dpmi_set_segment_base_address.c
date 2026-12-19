int __dpmi_set_segment_base_address(unsigned int segment, unsigned short selector, unsigned short value) {
  unsigned int result;
  __asm__ __volatile__(
    "push %%ebp\n\t"
    "mov %%esp, %%ebp\n\t"
    "push %%ebx\n\t"
    "mov %2, %%ebx\n\t"
    "mov %1, %%dx\n\t"
    "mov %0, %%cx\n\t"
    "mov $0x7, %%ax\n\t"
    "int $0x31\n\t"
    "jae 1f\n\t"
    "mov %%ax, %3\n\t"
    "mov $0xffffffff, %%eax\n\t"
    "jmp 2f\n"
    "1:\n\t"
    "xor %%eax, %%eax\n"
    "2:\n\t"
    "pop %%ebx\n\t"
    "mov %%ebp, %%esp\n\t"
    "pop %%ebp"
    : "=c"(selector), "=d"(value), "=b"(segment), "=m"(*((volatile unsigned short *)0x13a290)), "=a"(result)
    : "0"(selector), "1"(value), "2"(segment)
    : "memory", "cc"
  );
  return result;
}
