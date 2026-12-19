unsigned int __dpmi_allocate_ldt_descriptors(unsigned int count) {
  unsigned int result = 0xFFFFFFFF;
  unsigned short selector = 0;
  __asm__ __volatile__(
    "int $0x31\n\t"
    "jae 1f\n\t"
    "mov %w0, %%ax\n\t"
    "mov %%ax, %1\n\t"
    "mov $0xFFFFFFFF, %0\n\t"
    "jmp 2f\n"
    "1:\n\t"
    "movzx %w0, %%ax\n"
    "2:"
    : "=&a" (result), "=m" (selector)
    : "c" (count)
    : "memory"
  );
  return result;
}
