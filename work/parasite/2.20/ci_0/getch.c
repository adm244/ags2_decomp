int getch() {
  int result;
  char buffer[0x34];

  if (game.options[0] == 0) {
    __dpmi_int(0x21, buffer);
    result = buffer[0] & 0xFF;
  } else {
    result = 0;
    game.options[0] = 0;
  }

  return result;
}
