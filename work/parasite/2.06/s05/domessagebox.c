void domessagebox(char *ll1, char *ll2, int col) {
  int yy = 11, hh = 4;
  if (ll2[0] == 0) {
    yy++;
    hh = 3;
  }
  game.barcolor = col;
  int xx = 18, ww = 44;
  if (strlen(ll1) >= ww) ww = strlen(ll1) + 4;
  xx = 40 - ww / 2;
  draw_box(xx, yy, ww, hh, 1);
  set_text_color(15, col);
  if (ll2[0] != 0) {
    draw_text_centre(12, ll1);
    draw_text_centre(13, ll2);
  } else {
    draw_text_centre(13, ll1);
  }
}
