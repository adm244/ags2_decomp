void RemoveWalkableArea(int area_number) {
  if ((area_number <= 0) | (area_number > 15)) {
    quit("!RemoveWalkableArea: invalid area number specified (1-15).");
  }
  play.score = play.score & ~(1 << (area_number - 1));
  /* unresolved external at 0x7f8c */
}
