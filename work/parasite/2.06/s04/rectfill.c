void rectfill(void *dst, int width, int height, int color, int pitch) {
  int vtable_offset;
  void (*draw_func)(void *, int, int, int, int);

  // Save registers and set up stack frame
  __asm__ __volatile__ (
    "push %%ebp\n\t"
    "mov %%esp, %%ebp\n\t"
    "sub $4, %%esp\n\t"
    "push %%edi\n\t"
    "push %%esi\n\t"
    "push %%ebx\n\t"
    "mov 0xc(%%ebp), %%ebx\n\t"
    "mov 0x10(%%ebp), %%esi\n\t"
    "mov 0x14(%%ebp), %%edi\n\t"
    "mov 0x8(%%ebp), %%edx\n\t"
    "mov 0x1c(%%edx), %%eax\n\t"
    "push 0x1c(%%ebp)\n\t"
    "push 0x18(%%ebp)\n\t"
    "push %%edi\n\t"
    "push %%esi\n\t"
    "push %%ebx\n\t"
    "push 0x8(%%ebp)\n\t"
    "mov 0x28(%%eax), %%edx\n\t"
    "mov %%edx, -4(%%ebp)\n\t"
    "mov -4(%%ebp), %%edx\n\t"
    "call *%%edx\n\t"
    "add $0x18, %%esp\n\t"
    "lea -0x10(%%ebp), %%esp\n\t"
    "pop %%ebx\n\t"
    "pop %%esi\n\t"
    "pop %%edi\n\t"
    "leave\n\t"
    :
    : "a" (dst), "b" (width), "S" (height), "D" (color), "d" (pitch)
    : "memory"
  );
}
