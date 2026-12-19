unsigned char _getpixel(int bmp, int x, int y) {
  unsigned char pixel;
  unsigned short *fs;

  bmp_read_line(bmp, y);
  fs = (unsigned short *)((char *)bmp + 0x3C);
  pixel = ((unsigned char *)fs)[x];

  return pixel;
}
