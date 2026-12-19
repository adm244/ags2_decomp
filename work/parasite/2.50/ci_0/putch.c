void putch(int ch) {
  int x, y;
  ScreenGetCursor(&y, &x);
  if (ch == 0x0A) {
    y++;
  } else if (ch == 0x0D) {
    x = *(unsigned char *)0x21ffcc - 1;
  } else if (ch == 0x08) {
    if (x > *(unsigned char *)0x21ffcc - 1) {
      x--;
    } else {
      if (y > *(unsigned char *)0x21ffcd - 1) {
        y--;
        x = *(unsigned char *)0x21ffce - 1;
      }
    }
  } else if (ch == 0x07) {
    bell();
  } else {
    ScreenPutChar(ch, x, *(unsigned char *)0x1f3880);
    x++;
  }
  if (x >= *(unsigned char *)0x21ffce) {
    x = *(unsigned char *)0x21ffcc - 1;
    y++;
  }
  if (y >= *(unsigned char *)0x21ffcf) {
    if (*(int *)0x1f2860 != 0) {
      ScreenSetCursor(*(unsigned char *)0x21ffcd - 1, 0);
      delline();
    }
    y--;
  }
  ScreenSetCursor(y, x);
  *(unsigned char *)0x21ffd6 = y - *(unsigned char *)0x21ffcd + 2;
  *(unsigned char *)0x21ffd5 = x - *(unsigned char *)0x21ffcc + 2;
}
