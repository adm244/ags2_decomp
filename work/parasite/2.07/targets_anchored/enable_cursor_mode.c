void enable_cursor_mode(int modd) {
  int index = modd * 8 + 0x2558;
  game.mcurs[modd].flags &= ~MCF_DISABLED;
  
  int uu, ww;
  int mod = modd | (IBACT_SETMODE << 16);
  
  for (uu = 0; uu < game.numiface; uu++) {
    for (ww = 0; ww < game.iface[uu].numbuttons; ww++) {
      if (game.iface[uu].button[ww].leftclick != mod)
        continue;
      game.iface[uu].button[ww].flags |= IBFLG_ENABLED;
    }
  }
}
