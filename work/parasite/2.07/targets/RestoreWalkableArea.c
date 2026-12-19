void RestoreWalkableArea(int area)
{
  if ((area <= 0) | (area > 0xf))
  {
    quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  }
  ((unsigned char *)&play.score)[area + 0x438] = 1;
  ((void (*)())0x7f8c)();
}
