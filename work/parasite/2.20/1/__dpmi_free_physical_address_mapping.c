unsigned int __dpmi_free_physical_address_mapping(void *mapping) {
  unsigned short selector, segment;
  unsigned int result = 0xFFFFFFFF;

  selector = *(unsigned short *)((char *)mapping + 0x8);
  segment = *(unsigned short *)((char *)mapping + 0xA);

  __asm__ __volatile__(
    "mov ax, 0x801\n"
    "int 0x31\n"
    "jae 1f\n"
    "mov WORD PTR ds:0x13a290, ax\n"
    "jmp 2f\n"
    "1:\n"
    "xor eax, eax\n"
    "2:\n"
    : "=a"(result)
    : "c"(selector), "b"(segment)
    : "ax", "memory"
  );

  return result;
}
