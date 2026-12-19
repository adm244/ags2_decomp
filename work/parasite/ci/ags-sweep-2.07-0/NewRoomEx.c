void NewRoomEx(int nrnum, int newx, int newy) {
  int sx = newx >> 0x1f;
  int sy = newy >> 0x1f;
  char sign = sx | sy;
  
  if (sign) {
    quit("!NewRoomEx: invalid co-ordinates specified (x/y was <0)");
  }
  
  new_room_pos = 0;
  playerchar->x = newx;
  playerchar->y = newy;
  NewRoom(nrnum);
}
