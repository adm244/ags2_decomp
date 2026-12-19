int wgettextheight(char *text, int fontnum) {
  int i = 0;
  int highest = 0;
  int te = 0;
  while (i < strlen(text)) {
    te = fontnum + 15;
    te = fontnum + *(short*)te;
    te = fontnum + *(short*)(te + (((unsigned char)text[i]) * 2));
    if (highest < *(short*)(te + 2)) {
      highest = *(short*)(te + 2);
    }
    i++;
  }
  return highest * wtext_height_multiplier;
}
