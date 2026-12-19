void wsetrgb(int index, int red, int green, int blue, unsigned char *pal) {
  pal[index * 4] = red;
  pal[index * 4 + 1] = green;
  pal[index * 4 + 2] = blue;
}
