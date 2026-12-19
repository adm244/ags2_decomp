void set_mouse_cursor(int cursor_id, int x, int y) {
  int max_value = 0x7fffffff;
  int local_value = 0x110;

  /* unresolved external at 0x9c8e0 */
  __asm__ __volatile__(
    "push %%eax\n\t"
    "mov %1, %%eax\n\t"
    "push %%eax\n\t"
    "mov %2, %%eax\n\t"
    "push %%eax\n\t"
    "mov %3, %%eax\n\t"
    "push %%eax\n\t"
    "call 0x9c8e0\n\t"
    "pop %%eax\n\t"
    "pop %%eax\n\t"
    "pop %%eax\n\t"
    "pop %%eax\n\t"
    : "=a" (local_value)
    : "m" (max_value), "m" (y), "m" (x)
    : "edx", "ecx", "memory"
  );

  ((char *)cursor_id)[0] = 0x0;
}
