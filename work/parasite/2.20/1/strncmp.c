int strncmp(const char *s1, const char *s2, int n) {
  const char *esi = s1;
  const char *ebx = s2;
  int ecx = n;

  goto LABEL_9640f;

  for (;;) {
    char dl = *esi;
    char al = *ebx;
    ebx++;
    if (dl != al) {
      return (unsigned char)dl - (unsigned char)*(ebx - 1);
    }
    esi++;
    if (dl == 0) {
      break;
    }
    ecx--;
LABEL_9640f:
    if (ecx == 0) {
      break;
    }
  }
  return 0;
}
