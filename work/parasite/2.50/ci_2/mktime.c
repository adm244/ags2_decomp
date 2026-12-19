int mktime(int *timeptr) {
  int result;
  __asm__ __volatile__(
    "push   %%ebp\n\t"
    "mov    %%esp,%%ebp\n\t"
    "push   $0x0\n\t"
    "push   $0x12d32c\n\t"
    "push   %1\n\t"
    "call   0x12da94\n\t"  // Call to time1
    "leave\n\t"
    : "=a"(result)
    : "m"(timeptr)
    : "memory"
  );
  return result;
}
