void GetLanguageString(int indxx, char *buffr) {
  char *bptr;
  // Call unresolved external at 0x2780c
  __asm__ __volatile__ ("push %%eax\n\tcall 0x2780c\n\tadd $0x4, %%esp\n\tmov %%eax, %%eax" : "=a"(bptr) : "a"(indxx));
  if (bptr == 0) {
    // Call unresolved external at 0x27928 if necessary
    if (*(int *)(buffr + 0x8) == 0) {
      __asm__ __volatile__ ("call 0x27928");
    }
    // Call unresolved external at 0x238a8
    __asm__ __volatile__ ("push %%eax\n\tcall 0x238a8\n\tadd $0x4, %%esp" : : "a"(buffr));
    return;
  }
  // Call readheader
  __asm__ __volatile__ ("push %%eax\n\tcall 0x245e8\n\tadd $0x4, %%esp" : : "a"(bptr));
  strncpy(buffr, bptr, 199);
  buffr[199] = 0;
}
