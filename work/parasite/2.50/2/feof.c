int feof(FILE *stream)
{
  int result;
  __asm__ __volatile__(
    "push   %%ebp\n\t"
    "mov    %%esp,%%ebp\n\t"
    "mov    0x8(%%ebp),%%eax\n\t"
    "mov    0x10(%%eax),%%eax\n\t"
    "and    $0x40,%%eax\n\t"
    "mov    %%eax,%%ecx\n\t"
    "leave\n\t"
    "mov    %%ecx,%%eax"
    : "=a"(result)
    : "a"(stream)
    : "ecx", "memory", "cc"
  );
  return result;
}
