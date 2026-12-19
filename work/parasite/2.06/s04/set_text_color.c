void set_text_color(int fgcol, int bgcol) {
  textbackground(bgcol);
  textcolor(fgcol);
  *(char *)0xcefe5 = (char)bgcol;
  *(char *)0xcefe4 = (char)fgcol;
}
