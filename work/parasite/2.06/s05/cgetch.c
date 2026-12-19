int cgetch()
{
  int chr;

  chr = getch();
  if (chr == 0)
  {
    chr = getch();
    chr += 0x12c;  // 300 in hex
  }
  return chr;
}
