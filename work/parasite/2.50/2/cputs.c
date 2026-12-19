void cputs(const char *str) {
  unsigned char cursor_x, cursor_y;
  unsigned short cursor_state;
  int x, y, i, j, k, l, m, n, o, p, q, r, s, t, u, v, w, x_pos, y_pos;
  unsigned char *screen_buffer;

  cursor_state = *(unsigned char *)0x1f3880 << 8;
  ScreenGetCursor(&cursor_x, &cursor_y);

  y = cursor_y;
  x = cursor_x;
  screen_buffer = (unsigned char *)0x1f2868 + (y * *(unsigned char *)0x21ffd4 + x) * 2;

  while (*str) {
    if (*str == '\n') {
      y++;
      x = 0;
      screen_buffer = (unsigned char *)0x1f2868 + (y * *(unsigned char *)0x21ffd4 + x) * 2;
    } else if (*str == '\r') {
      x = 0;
      y = *(unsigned char *)0x21ffcc - 1;
      screen_buffer = (unsigned char *)0x1f2868 + (y * *(unsigned char *)0x21ffd4 + x) * 2;
    } else if (*str == '\b') {
      if (y > 0) {
        y--;
        screen_buffer -= 2;
      } else {
        x--;
        if (x < 0) {
          x = *(unsigned char *)0x21ffcd - 1;
          y--;
          screen_buffer -= 2;
        }
        screen_buffer -= 2;
      }
    } else if (*str == '\a') {
      bell();
    } else {
      cursor_state |= *str;
      __dosmemput(&cursor_state, 2, screen_buffer);
      screen_buffer += 2;
      x++;
    }

    if (x >= *(unsigned char *)0x21ffce) {
      y = *(unsigned char *)0x21ffcc - 1;
      x = 0;
      screen_buffer = (unsigned char *)0x1f2868 + (y * *(unsigned char *)0x21ffd4 + x) * 2;
    }

    if (y >= *(unsigned char *)0x21ffcf) {
      if (*(unsigned char *)0x1f2860) {
        ScreenSetCursor(0, *(unsigned char *)0x21ffcd - 1);
        delline();
      }
      y--;
      screen_buffer -= *(unsigned char *)0x21ffd4 * 2;
    }

    str++;
  }

  ScreenSetCursor(x, y);
  *(unsigned char *)0x21ffd6 = x - *(unsigned char *)0x21ffcd + 2;
  *(unsigned char *)0x21ffd5 = y - *(unsigned char *)0x21ffcc + 2;
}
