int feof(FILE *stream)
{
  int result;
  
  __asm__ __volatile__(
    "push   %%ebp\n\t"
    "mov    %%esp, %%ebp\n\t"
    "mov    %%eax, DWORD PTR [%%ebp+0x8]\n\t"
    "mov    %%eax, DWORD PTR [%%eax+0x10]\n\t"
    "and    %%eax, $0x40\n\t"
    "leave\n\t"
    : "=a"(result)
    : "a"(stream)
    : "memory", "cc"
  );
  
  return result;
}
