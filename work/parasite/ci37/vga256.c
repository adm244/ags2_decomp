void vga256() {
  set_pallete_range();
  init_screen(0x56474120, 0x140, 0xc8, 0x140, 0xc8);
  get_our_pallette();
}
