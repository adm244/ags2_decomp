#include <stdio.h>
#include <stdlib.h>

// Assuming the following globals are defined elsewhere
extern int barcolor;
extern int textcolo;
extern int backcol;
extern char border_top_left;
extern char border_horizontal;
extern char border_top_right;
extern char border_left;
extern char border_right;
extern char shadow_vertical;
extern char border_bottom_left;
extern char border_bottom_right;
extern char shadow_horizontal;

// Assuming the following globals are defined elsewhere
extern char *backup[];
extern int bkpnum;
extern int mesboxx[];
extern int mesboxy[];
extern int mesboxw[];
extern int mesboxh[];

void draw_box(int xx, int yy, int ww, int hh, int bkp) {
  if (bkp != 0) {
    int size = (ww + 2) * (hh + 1) * 2 + 2;
    backup[bkpnum] = (char *)malloc(size);
    gettext(xx, yy, xx + ww + 1, yy + hh, backup[bkpnum]);
    bkpnum++;
  }

  textbackground(barcolor);
  textcolor(textcolo);
  gotoxy(xx, yy);
  cprintf("%c", border_top_left);

  char conpos = 0;
  while (conpos < ww - 4) {
    cprintf("%c", border_horizontal);
    conpos++;
  }
  cprintf("%c", border_top_right);

  conpos = 0;
  while (conpos < hh - 2) {
    gotoxy(xx, yy + conpos + 1);
    cprintf("%c", border_left);
    int cc = 0;
    while (cc < ww - 4) {
      cprintf(" ");
      cc++;
    }
    cprintf("%c", border_right);
    textcolor(backcol);
    cprintf("%c", shadow_vertical);
    textcolor(textcolo);
    conpos++;
  }

  gotoxy(xx, yy + hh - 1);
  cprintf("%c", border_bottom_left);
  conpos = 0;
  while (conpos < ww - 4) {
    cprintf("%c", border_horizontal);
    conpos++;
  }
  cprintf("%c", border_bottom_right);
  textcolor(backcol);
  cprintf("%c", shadow_vertical);

  gotoxy(xx + 2, yy + hh);
  conpos = 0;
  while (conpos < ww) {
    cprintf("%c", shadow_horizontal);
    conpos++;
  }
  textbackground(1);

  if (bkp != 0) {
    bkpnum--; // Corrected to match the original assembly behavior
    mesboxx[bkpnum] = xx;
    mesboxy[bkpnum] = yy;
    mesboxw[bkpnum] = ww;
    mesboxh[bkpnum] = hh;
  }
}
