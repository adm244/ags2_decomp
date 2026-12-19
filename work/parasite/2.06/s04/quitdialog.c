int quitdialog() {
  char buffer1[16];
  char buffer2[16];

  /* unresolved external at 0x1f264 */
  __asm__ __volatile__ ("push 0x25\n\tcall 0x1f264\n\tadd esp, 4");
  strcpy(buffer1, "");  // Placeholder for the unresolved function's result

  /* unresolved external at 0x1f264 */
  __asm__ __volatile__ ("push 0x26\n\tcall 0x1f264\n\tadd esp, 4");
  strcpy(buffer2, "");  // Placeholder for the unresolved function's result

  /* unresolved external at 0x1f264 */
  __asm__ __volatile__ (
    "lea eax, [ebp - 0x20]\n\t"
    "push eax\n\t"
    "lea eax, [ebp - 0x10]\n\t"
    "push eax\n\t"
    "push 0x36\n\t"
    "call 0x1f264\n\t"
    "add esp, 4"
  );

  int result = myscimessagebox(buffer1, buffer2, 0x36);
  return result;
}
