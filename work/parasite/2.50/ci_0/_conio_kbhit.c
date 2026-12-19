int _conio_kbhit()
{
  if (game.options[0] != 0) {
    return 1;
  }
  return kbhit();
}
