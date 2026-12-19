int wgettextwidth(char *str, char *font) {
  int i = 0;
  int width = 0;
  while (i < get_text_length(str)) {
    char *fontptr = font + 15;
    fontptr = font + *((short*)fontptr);
    fontptr = font + *((short*)(fontptr + ((unsigned char)str[i]) * 2));
    width += *((short*)fontptr);
    i++;
  }
  return width * font_mult[0]; // wait, matching direct memory/global access or matching variable
}
