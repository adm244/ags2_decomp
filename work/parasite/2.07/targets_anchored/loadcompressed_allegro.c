long loadcompressed_allegro(FILE *fpp, BITMAP **bimpp, color *pall, long ooo) {
  fseek(fpp, ooo, SEEK_SET);
  BITMAP *bim = *bimpp;
  /* unresolved external at 0x3cc5c */
  __asm__ __volatile__ ("push %0; call 0x3cc5c" : : "r"(bim));
  short widd, hitt;
  fread(&widd, 2, 1, fpp);
  fread(&hitt, 2, 1, fpp);
  /* unresolved external at 0x3cc44 */
  __asm__ __volatile__ ("push %1; push %0; call 0x3cc44" : "=r"(bim) : "r"(widd), "0"(hitt));
  *bimpp = bim;
  int ii;
  for (ii = 0; ii < hitt; ii++) {
    cunpackbitl(&bim->line[ii][0], widd, fpp);
  }
  fseek(fpp, 768, SEEK_CUR);  // skip palette
  long toret = ftell(fpp);
  return toret;
}
