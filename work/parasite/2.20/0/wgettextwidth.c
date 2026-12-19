int wgettextwidth(int font, int text) {
  int width = 0;
  int char_index = 0;

  while (1) {
    int temp = /* unresolved external at 0x94be0 */(font);
    if (char_index >= temp)
      break;

    int adjusted_text = text + 0xf;
    int* ptr = (int*)adjusted_text;
    int offset = *(short*)ptr;
    ptr = (int*)(text + offset);
    int char_width = *(short*)ptr;
    text += char_width;
    width += *(short*)text;
    char_index++;
  }

  return width * 0xa60b4;
}
