long loadcompressed_allegro(FILE *fpp, BITMAP **bimpp, color *pall, long ooo) {
  fseek(fpp, ooo, SEEK_SET);
  BITMAP *bim = *bimpp;
  /* unresolved external at 0x482cc */
  __asm__ __volatile__ ("push %0; call 0x482cc; add esp, 4" : : "r"(bim));
  short widd, hitt;
  /* unresolved external at 0x9447c */
  __asm__ __volatile__ ("push %1; push $1; push $2; lea eax, [%0]; push eax; call 0x9447c; add esp, 10" : "=m"(widd) : "r"(fpp));
  /* unresolved external at 0x9447c */
  __asm__ __volatile__ ("push %1; push $1; push $2; lea eax, [%0]; push eax; call 0x9447c; add esp, 10" : "=m"(hitt) : "r"(fpp));
  /* unresolved external at 0x47a28 */
  __asm__ __volatile__ ("push %1; push %2; push $8; call 0x47a28; add esp, 12" : "=a"(bim) : "r"(hitt), "r"(widd));
  *bimpp = bim;
  int ii;
  for (ii = 0; ii < hitt; ii++) {
    cunpackbitl(&bim->line[ii][0], widd, fpp);
  }
  /* unresolved external at 0x94664 */
  __asm__ __volatile__ ("push $1; push $768; push %0; call 0x94664; add esp, 12" : : "r"(fpp));
  /* unresolved external at 0x94df4 */
  long toret;
  __asm__ __volatile__ ("push %1; call 0x94df4; add esp, 4; mov [%0], eax" : "=m"(toret) : "r"(fpp));
  return toret;
}
