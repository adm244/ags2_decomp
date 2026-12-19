int wgettextheight(int font, int text) {
  int height = 0;
  int index = 0;

  while (1) {
    int char_width = /* unresolved external at 0x94be0 */(font);
    if (index >= char_width)
      break;

    int temp = text + 0xf;
    int* ptr = (int*)temp;
    short glyph_offset = *(short*)ptr;
    ptr = (int*)(text + glyph_offset);
    char glyph_index = *(char*)ptr;
    ptr = (int*)(text + (int)(unsigned char)glyph_index);
    short glyph_height = *(short*)ptr;

    if (height < glyph_height)
      height = glyph_height;

    index++;
  }

  return height * 42436; // Equivalent to imul with 0xa60b4
}
