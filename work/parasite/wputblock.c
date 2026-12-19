void wputblock(int x, int y, BITMAP *gp, int alpha) {
  if (alpha != 0) {
    wputblock_alpha(cur_screen, gp, x, y, alpha);
  } else {
    draw_sprite(cur_screen, gp, x, y, 0, 0, gp->w, gp->h);
  }
}
