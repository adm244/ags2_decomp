void NewRoomEx(int nrnum, int newx, int newy) {
  if ((newx < 0) | (newy < 0))
    quit("!NewRoomEx: invalid co-ordinates specified (x/y was <0)");
  new_room_pos = 0;
  playerchar->x = newx;
  playerchar->y = newy;
  ((void (*)(int))0x13ab0)(nrnum);  /* unresolved external at 0x13ab0 */
}
