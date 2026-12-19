void NewControl(void *control) {
  *(unsigned int *)((char *)control + 0x20) = 0x1e214;
  *(char *)((char *)control + 0x1c) = 0x1;
  *(char *)((char *)control + 0x1d) = 0x1;
  __asm__("jmp 0x1e154");  // Direct jump to the return point
}
