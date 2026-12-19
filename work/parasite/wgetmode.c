int wgetmode() {
  set_mouse_cursor(16, 0xc2480, 0xc2480);
  return (unsigned char)play.usedmode;
}
