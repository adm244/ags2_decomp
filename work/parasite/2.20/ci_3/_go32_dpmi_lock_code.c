unsigned long _go32_dpmi_lock_code(unsigned long segment, unsigned long offset, unsigned long length) {
  unsigned long base_addr;
  unsigned long linear_addr;
  unsigned long result = 0xFFFFFFFF;

  __asm__ __volatile__("push %%ebp\n\t"
                       "mov %%esp, %%ebp\n\t"
                       "sub $0x10, %%esp\n\t"
                       "push %%esi\n\t"
                       "push %%ebx\n\t"
                       "mov %2, %%esi\n\t"
                       "lea -0x10(%%ebp), %%eax\n\t"
                       "push %%eax\n\t"
                       "mov %%cs, %%ax\n\t"
                       "cwde\n\t"
                       "push %%eax\n\t"
                       "call 0x98c8c\n\t"  // __dpmi_get_segment_base_address
                       "add $0x8, %%esp\n\t"
                       "cmp $0xFFFFFFFF, %%eax\n\t"
                       "je 0f\n\t"
                       "push $0xC\n\t"
                       "push $0x0\n\t"
                       "lea -0xC(%%ebp), %%ebx\n\t"
                       "push %%ebx\n\t"
                       "call 0x94f78\n\t"  // memset
                       "mov -0x10(%%ebp), %%edx\n\t"
                       "add %1, %%edx\n\t"
                       "mov %%edx, -0x4(%%ebp)\n\t"
                       "mov %%esi, -0x8(%%ebp)\n\t"
                       "push %%ebx\n\t"
                       "call 0x98b88\n\t"  // __dpmi_lock_linear_region
                       "cmp $0xFFFFFFFF, %%eax\n\t"
                       "je 0f\n\t"
                       "xor %%eax, %%eax\n\t"
                       "jmp 1f\n\t"
                       "0:\n\t"
                       "mov $0xFFFFFFFF, %%eax\n\t"
                       "1:\n\t"
                       "lea -0x18(%%ebp), %%esp\n\t"
                       "pop %%ebx\n\t"
                       "pop %%esi\n\t"
                       "leave\n\t"
                       "ret"
                       : "=a"(result)
                       : "g"(offset), "g"(length)
                       : "memory", "cc");

  return result;
}
