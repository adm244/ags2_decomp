void wsetrgb(int index, int r, int g, int b, unsigned char *pal) {
  pal[index * 4] = r;
  pal[index * 4 + 1] = g;
  pal[index * 4 + 2] = b;
}
