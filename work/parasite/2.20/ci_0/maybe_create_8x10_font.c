void maybe_create_8x10_font() {
  unsigned long dos_mem_handle;
  void *font_data;
  unsigned char temp[0x34];
  unsigned short ax, bx, cx, dx, di, si;

  __asm__ __volatile__ (
    "push %%ebp\n\t"
    "mov %%esp, %%ebp\n\t"
    "sub $0x38, %%esp\n\t"
    "push %%edi\n\t"
    "push %%esi\n\t"
    "push %%ebx\n\t"
    ::
  );

  if (dos_mem_handle != 0xFFFFFFFF) {
    __asm__ __volatile__ (
      "jmp 0xFCE\n\t"
      ::
    );
  }

  __asm__ __volatile__ (
    "lea -0x38(%%ebp), %%eax\n\t"
    "push %%eax\n\t"
    "push $0xA0\n\t"
    "call 0x8B08\n\t"  // __dpmi_allocate_dos_memory
    "mov %%eax, dos_mem_handle\n\t"
    "add $8, %%esp\n\t"
    "cmp $0xFFFFFFFF, %%eax\n\t"
    "je 0xFCE\n\t"
    ::
  );

  font_data = malloc(0xA00);
  if (font_data == NULL) {
    *(unsigned long *)0x13A294 = 0x19;
    __asm__ __volatile__ (
      "push -0x38(%%ebp)\n\t"
      "call 0xDA4\n\t"  // __dpmi_free_dos_memory
      "mov $0xFFFFFFFF, dos_mem_handle\n\t"
      "jmp 0xFCE\n\t"
      ::
    );
  }

  temp[0x23] = 0x3;
  *(unsigned short *)&temp[0x18] = 0x1130;
  __asm__ __volatile__ (
    "lea -0x34(%%ebp), %%eax\n\t"
    "push %%eax\n\t"
    "push $0x10\n\t"
    "call 0xC90\n\t"  // __dpmi_int
    ::
  );

  ax = *(unsigned short *)&temp[0x12];
  ax <<= 4;
  dx = *(unsigned short *)&temp[0x2C];
  si = dx + (ax * 1);
  cx = dos_mem_handle;
  cx <<= 4;
  __asm__ __volatile__ (
    "mov %0, %%gs\n\t"
    :: "m" (*(unsigned short *)0x13A27E)
  );
  di = 0;
  for (si = si + 0; ; ) {
    for (bx = 0; bx <= 7; bx++) {
      __asm__ __volatile__ (
        "mov %%ecx, %%eax\n\t"
        "inc %%ecx\n\t"
        "movb $0x0, %%gs:(%%eax)\n\t"
        "mov %%esi, %%eax\n\t"
        "inc %%esi\n\t"
        "mov %%gs:(%%eax), %%dl\n\t"
        "mov %%ecx, %%eax\n\t"
        "inc %%ecx\n\t"
        "mov %%dl, %%gs:(%%eax)\n\t"
        "inc %%ebx\n\t"
        "cmp $7, %%ebx\n\t"
        "jbe 1f\n\t"
        "mov %%ecx, %%eax\n\t"
        "inc %%ecx\n\t"
        "movb $0x0, %%gs:(%%eax)\n\t"
        "inc %%edi\n\t"
        "cmp $0xFF, %%edi\n\t"
        "jbe 0b\n\t"
        "1:\n\t"
        ::
      );
    }
  }

  __asm__ __volatile__ (
    "lea -0x44(%%ebp), %%esp\n\t"
    "pop %%ebx\n\t"
    "pop %%esi\n\t"
    "pop %%edi\n\t"
    "leave\n\t"
    ::
  );
}
