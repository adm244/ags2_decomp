int wgettextwidth(const char *text, const char *font)
{
  int width = 0;
  int i = 0;
  int offset;

  while (1) {
    int len = strlen(text);
    if (i >= len) break;

    offset = (int)font + 0xf;
    offset += *(short *)offset;

    int ch = (signed char)text[i];
    int char_width = *(short *)(offset + ch * 2);
    offset += char_width;

    width += *(short *)offset;
    i++;
  }

  width = width * *(int *)0xb54ac;
  return width;
}
