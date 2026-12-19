void disable_cursor_mode(int modd) {
  int index = modd * 8 + 0x2558;
  ((char *)0xbde58)[index] |= 2;

  for (int uu = 0; uu < *(int *)0xc8644; uu++) {
    for (int ww = 0; ww < *(int *)(*(int *)(0xc99d8 + uu * 4) + 0x3c); ww++) {
      int button_action = *(int *)(*(int *)(0xc99d8 + uu * 4) + ww * 4 + 0x10c) >> 16;
      if (button_action == 1 && *(int *)(*(int *)(*(int *)(0xc99d8 + uu * 4) + ww * 4) + 0x74) == 1 && *(int *)(*(int *)(*(int *)(0xc99d8 + uu * 4) + ww * 4) + 0x7c) == modd) {
        *(int *)(*(int *)(*(int *)(0xc99d8 + uu * 4) + ww * 4)) |= 4;
      }
    }
  }

  if (*(int *)0xcc4cc == modd) {
    find_next_enabled_cursor(modd);
  }
}
