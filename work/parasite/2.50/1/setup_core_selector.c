void setup_core_selector() {
  unsigned int selector;
  __asm__("push ebp\n\t"
          "mov ebp, esp");
  __asm__("push 0x1\n\t"
          "call 0x12e050\n\t"  // __dpmi_allocate_ldt_descriptors
          "add esp, 0x4");
  __asm__("cmp eax, 0xffffffff\n\t"
          "jne 0f\n\t"
          "mov WORD PTR ds:0x234fbe, 0x0\n\t"
          "leave\n\t"
          "ret\n"
          "0:\n\t"
          "mov ds:0x234fbe, ax");
  selector = 0;
  __asm__("mov selector, ax");
  __asm__("push 0xffffffff\n\t"
          "and eax, 0xffff\n\t"
          "push eax\n\t"
          "call 0x12e0b0\n\t"  // __dpmi_set_segment_limit
          "leave");
}
