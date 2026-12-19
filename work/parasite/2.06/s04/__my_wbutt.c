void __my_wbutt(int x1, int y1, int x2, int y2)
{
  play.disabled_user_interface = 7;
  rectfill(play.usedmode, x1, y1, x2, y2);
  play.disabled_user_interface = 0;
  /* unresolved external at 0x413c0 */
  unresolved@0x413c0(play.usedmode, x1, y1, x2, y2);
}
