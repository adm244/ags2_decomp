void set_scan_lines_and_8x10_font(int mode) {
  char scan_lines = 0x30;
  char font_height = 0x12;
  char mode_byte = mode;
  int regs[13];

  regs[0] = mode_byte;
  __dpmi_int(0x10, regs);

  if (game.options[0x21ffd2 - 0xb67ee] != 0x7) {
    regs[0] = 0x3;
  } else {
    regs[0] = 0x7;
  }

  regs[0] = (regs[0] << 8) | mode_byte;
  __dpmi_int(0x10, regs);

  load_8x10_font();
}
