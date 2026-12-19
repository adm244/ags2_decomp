int wgettextheight(char* text, int font) {
  int maxh = 0;
  int i = 0;
  while (i < get_text_length(text)) {
    int foffs = font + 15;
    foffs += *(short*)foffs;
    foffs += *(short*)(foffs + ((unsigned char)text[i]) * 2);
    if (maxh < *(short*)(foffs + 2)) {
      maxh = *(short*)(foffs + 2);
    }
    i++;
  }
  return maxh * wtext_height_multiplier;
}
