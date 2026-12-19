int bmp_read_line(void *bmp, int line) {
  int result;
  void *esi;

  esi = *(void **)((char *)bmp + 0x24);
  result = ((int (*)(void *, int))esi)(bmp, line);
  return result;
}
