void __dpmi_unlock_linear_region(void *region) {
  unsigned short cx, bx, di, si;
  unsigned short result;

  cx = *(unsigned short *)((char *)region + 0x8);
  bx = *(unsigned short *)((char *)region + 0xA);
  di = *(unsigned short *)((char *)region + 0x4);
  si = *(unsigned short *)((char *)region + 0x6);

  __asm__ __volatile__(
    "mov ax, 0x601\n"
    "int 0x31\n"
    "jae 1f\n"
    "mov WORD PTR ds:0x13a290, ax\n"
    "mov eax, 0xffffffff\n"
    "jmp 2f\n"
    "1:\n"
    "xor eax, eax\n"
    "2:\n"
    : "=a"(result)
    : "c"(cx), "b"(bx), "D"(di), "S"(si)
  );

  return result;
}
