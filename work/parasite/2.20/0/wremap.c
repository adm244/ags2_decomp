void wremap(void *palette, struct { int width, height; } *dimensions, char *output) {
  int index = 0;
  char buffer[256];

  if (index > 0xFF) {
    return;
  }

  while (index <= 0xFF) {
    int offset = index * 4;
    char r = ((char *)palette)[offset + 2];
    char g = ((char *)palette)[offset + 1];
    char b = ((char *)palette)[offset];

    int result = /* unresolved external at 0x4a9a8 */ (b, g, r, dimensions);
    buffer[index] = (char)result;
    index++;
  }

  if (0xa60c0 == 0) {
    buffer[0] = 0;
  }

  index = 0;
  int total_pixels = dimensions->width * dimensions->height;

  while (index < total_pixels) {
    int x = index % dimensions->width;
    int y = index / dimensions->width;

    int color_index = /* unresolved external at 0x25368 */ (x, y, dimensions);
    int final_color = buffer[color_index];

    /* unresolved external at 0x25334 */ (x, y, final_color, dimensions, output);
    index++;
  }
}
