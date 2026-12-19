void Display(char *texx, ...) {
  char displbuf[340];
  va_list ap;

  va_start(ap, texx);
  vsprintf(displbuf, texx, ap);
  va_end(ap);

  if (game.options[OPT_ALWAYSSPCH] == 0) {
    int x = (scrnwid / 2) + (scrnwid / 4);
    /* unresolved external at 0x11554 */
    unresolved_11554(-1, -1, x, displbuf, 1, 0);
  } else {
    /* unresolved external at 0x11dcc */
    unresolved_11dcc(displbuf, 1, game.playercharacter);
  }
}
