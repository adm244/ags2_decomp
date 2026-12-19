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
  char *conpos;
  int cc;

  if (bkp != 0) {
    // save area that will be occupied by a box
    backup[bkpnum] = (char *)malloc((ww + 2) * (hh + 1) * 2 + 2);
    gettext(xx, yy, xx + ww + 1, yy + hh, backup[bkpnum]);
    bkpnum++;
  }

  // draw top border
  textbackground(barcolor);
  textcolor(textcolo);
  gotoxy(xx, yy);
  cprintf("%c", border_top_left);
  for (conpos = 0; conpos < ww - 4; conpos++)
    cprintf("%c", border_horizontal);
  cprintf("%c", border_top_right);

  // draw middle part
  for (conpos = 0; conpos < hh - 2; conpos++) {
    gotoxy(xx, conpos + yy + 1);
    cprintf("%c", border_left);
    for (cc = 0; cc < ww - 4; cc++)
      cprintf(" ");
    cprintf("%c", border_right);
    textcolor(backcol);
    cprintf("%c", shadow_vertical);
    textcolor(textcolo);
  }

  // draw bottom border
  gotoxy(xx, yy + hh - 1);
  cprintf("%c", border_bottom_left);
  for (conpos = 0; conpos < ww - 4; conpos++)
    cprintf("%c", border_horizontal);
  cprintf("%c", border_bottom_right);

  // draw bottom shadow
  textcolor(backcol);
  cprintf("%c", shadow_vertical);
  gotoxy(xx + 2, yy + hh);
  for (conpos = 0; conpos < ww; conpos++)
    cprintf("%c", shadow_horizontal);
  textbackground(1);

  if (bkp != 0) {
    mesboxx[bkpnum - 1] = xx;
    mesboxy[bkpnum - 1] = yy;
    mesboxw[bkpnum - 1] = ww;
    mesboxh[bkpnum - 1] = hh;
  }
}
