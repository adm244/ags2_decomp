void RestoreWalkableArea(int area_number) {
  if ((area_number <= 0) | (area_number > 15)) {
    quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  }
  play.score = (play.score & ~(1 << (area_number + 0x438))) | (1 << (area_number + 0x438));
  /* unresolved external at 0x7f8c */
}
