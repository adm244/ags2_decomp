void wremap(const unsigned char *src, void *bmp, const unsigned char *dst)
{
  unsigned char map[256];
  int i;
  /* build colour map */
  for (i = 0; i <= 0xff; ++i) {
    int r = src[i * 4 + 2];
    int g = src[i * 4 + 1];
    int b = src[i * 4 + 0];
    int idx = ((int (*)(int,int,int,const unsigned char *))0x3f338)(r, g, b, dst);
    map[i] = (unsigned char)idx;
  }
  if (*((int *)0xb54bc) > 0)
    map[0] = 0;

  /* remap bitmap pixels */
  i = 0;
  {
    int width  = ((int *)bmp)[0];
    int height = ((int *)bmp)[1];
    int total  = width * height;
    while (i < total) {
      int x = i % width;
      int y = i / width;
      int col = getpixel(bmp, x, y);
      int newcol = map[col];
      putpixel(bmp, x, y, newcol);
      ++i;
    }
  }
}
