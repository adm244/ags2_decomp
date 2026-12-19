/* unresolved external at 0x3f338 */
int makecol(int r, int g, int b, int p);

void wremap(const unsigned char *src, void *bmp, int p)
{
  unsigned char map[256];
  int i;
  int total;
  int rem, quo;
  int col;
  unsigned char newcol;

  /* build colour map */
  for (i = 0; i <= 0xff; ++i) {
    unsigned char r = src[i * 4 + 2];
    unsigned char g = src[i * 4 + 1];
    unsigned char b = src[i * 4 + 0];
    col = makecol(r, g, b, p);
    map[i] = (unsigned char)col;
  }

  if (*(int *)0xb54bc > 0)
    map[0] = 0;

  /* total = width * height (width at +0, height at +4) */
  total = ((int *)bmp)[0] * ((int *)bmp)[1];

  for (i = 0; i < total; ++i) {
    /* division by total (as in the original code) */
    rem = i % total;
    quo = i / total;

    col = getpixel(bmp, rem, quo);
    newcol = map[col];
    putpixel(bmp, rem, quo, newcol);
  }
}
