int strlen(const char *str) {
  if (str == 0) {
    return 0;
  }
  int len = 0;
  while (str[len] != 0) {
    len++;
  }
  return len;
}
