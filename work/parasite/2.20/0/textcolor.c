void textcolor(char color) {
  char current_color = *(char*)0x10c420;
  current_color &= 0x70;
  color &= 0x8F;
  current_color |= color;
  *(char*)0x10c420 = current_color;
  *(char*)0x124da8 = current_color;
}
