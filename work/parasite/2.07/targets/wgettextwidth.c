int wgettextwidth(const char *text, const char *font)
{
  int total = 0;
  int i = 0;
  int cur;
  int len = ((int (*)(const char *))0xa326c)(text);
  while (i < len) {
    cur = (int)(font + 0xf);
    cur = (int)(font + *(short *)cur);
    cur = (int)(font + *(short *)(cur + ((signed char)text[i]) * 2));
    total += *(short *)cur;
    i++;
  }
  total = total * *(int *)0xb54ac;
  return total;
}
