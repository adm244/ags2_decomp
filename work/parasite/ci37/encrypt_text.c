void encrypt_text(char *s) {
  int i = 0;
  int done = 0;
  while (!done) {
    if (*s == 0)
      done = 1;
    *s = *s + ((char*)0xb2ecc)[i];
    i++;
    if (i > 10)
      i = 0;
    s++;
  }
}
