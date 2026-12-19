void fputstring(char* sss, FILE* ddd) {
  int b = 0;
  while (sss[b] != 0) {
    fputc(sss[b], ddd);
    b++;
  }
  fputc(0, ddd);
}
