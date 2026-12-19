int strnicmp(const char *s1, const char *s2, int n) {
  int i;
  for (i = 0; i < n; i++) {
    char c1 = s1[i];
    char c2 = s2[i];
    if (c1 == 0)
      break;
    if (c1 != c2) {
      char t1 = c1 & 0xFF;
      char t2 = c2 & 0xFF;
      if ((t1 | t2) != (t1 & t2)) {
        return (t1 - t2);
      }
    }
  }
  if (i == n)
    return 0;
  if (s1[i] == 0 && s2[i] == 0)
    return 0;
  if (s1[i] == 0)
    return -1;
  return 1;
}
