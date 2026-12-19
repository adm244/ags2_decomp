int fix_player_sprite(struct MoveList *cmls) {
  int want_horiz = 1, useloop = -1;
  if (abs(fixtoi(cmls->ypermove[cmls->onstage])) > abs(fixtoi(cmls->xpermove[cmls->onstage])))
    want_horiz = 0;
  if ((want_horiz == 1) & (fixtoi(cmls->xpermove[cmls->onstage]) > 0))
    useloop = 2;
  else if ((want_horiz == 1) & (fixtoi(cmls->xpermove[cmls->onstage]) < 0))
    useloop = 1;
  else if (fixtoi(cmls->ypermove[cmls->onstage]) < 0)
    useloop = 3;
  else
    useloop = 0;
  return useloop;
}
