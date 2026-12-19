int wgettextheight(const char *text, int font) {
  int max_height = 0;
  int char_index = 0;

  while (char_index < strlen(text)) {
    int char_width = (font + 0xf) & 0xffff;
    int char_offset = ((text[char_index] << 1) + char_width) & 0xffff;
    int char_height = ((font + char_offset) & 0xffff) + 2;

    if (char_height > max_height) {
      max_height = char_height;
    }

    char_index++;
  }

  return max_height * 0xb54ac;
}
