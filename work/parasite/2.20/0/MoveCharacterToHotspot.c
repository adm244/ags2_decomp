void MoveCharacterToHotspot(int ch, int hs)
{
  if ((hs < 0) | (hs > 0x13)) {
    ((void (*)())0xfb30)((char *)0x1a451);
    return;
  }
  if (*(short *)(0xaf20c + 0x23c4 + hs * 4) <= 0)
    return;
  {
    short x = *(short *)(0xaf20c + 0x23c4 + hs * 4);
    short y = *(short *)(0xaf20c + 0x23c6 + hs * 4);
    walk_character(ch, x, y, 0, 0);
  }
  {
    void *ptr = (void *)(0xb5264 + (ch << 6) + 0x3c);
    do_main_cycle(2, ptr);
  }
}
