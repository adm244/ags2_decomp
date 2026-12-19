void InterfaceOff(int ifn) {
  if ((ifn < 0) | (ifn > game.numiface))
    quit("!InterfaceOff: invalid GUI specified");
  if (game.iface[ifn].on == 0)
    return;
  game.iface[ifn].on = 0;
  if (game.iface[ifn].popup == 2) {
    game_paused--;
    return;
  }
  if (game.iface[ifn].popup == 1) {
    game.iface[ifn].on = -1;
  }
}
