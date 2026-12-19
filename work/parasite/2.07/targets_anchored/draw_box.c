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
extern char *backup[100];
extern int bkpnum;
extern int mesboxx[100];
extern int mesboxy[100];
extern int mesboxw[100];
extern int mesboxh[100];

void draw_box(int xx, int yy, int ww, int hh, int bkp) {
  char *backup_ptr;
  int conpos, cc;

  if (bkp != 0) {
    // save area that will be occupied by a box
    backup_ptr = (char *)malloc(((ww + 2) * (hh + 1) * 2) + 2);
    if (backup_ptr == NULL) {
      /* unresolved external at 0xd4ac */
      // Assuming quit("Out of memory") is called here
      // quit("Out of memory");
      return;
    }
    gettext(xx, yy, xx + ww + 1, yy + hh, backup_ptr);
    backup[bkpnum] = backup_ptr;
    bkpnum++;
  }

  // draw top border
  textbackground(barcolor);
  textcolor(textcolo);
  gotoxy(xx, yy);
  cprintf("%c", border_top_left);
  for (conpos = 0; conpos < ww - 4; conpos++) {
    cprintf("%c", border_horizontal);
  }
  cprintf("%c", border_top_right);

  // draw middle part
  for (conpos = 0; conpos < hh - 2; conpos++) {
    gotoxy(xx, yy + conpos + 1);
    cprintf("%c", border_left);
    for (cc = 0; cc < ww - 4; cc++) {
      cprintf(" ");
    }
    cprintf("%c", border_right);
    textcolor(backcol);
    cprintf("%c", shadow_vertical);
    textcolor(textcolo);
  }

  // draw bottom border
  gotoxy(xx, yy + hh - 1);
  cprintf("%c", border_bottom_left);
  for (conpos = 0; conpos < ww - 4; conpos++) {
    cprintf("%c", border_horizontal);
  }
  cprintf("%c", border_bottom_right);

  // draw bottom shadow
  textcolor(backcol);
  cprintf("%c", shadow_vertical);
  gotoxy(xx + 2, yy + hh);
  for (conpos = 0; conpos < ww; conpos++) {
    cprintf("%c", shadow_horizontal);
  }
  textbackground(1);

  if (bkp != 0) {
    mesboxx[bkpnum - 1] = xx;
    mesboxy[bkpnum - 1] = yy;
    mesboxw[bkpnum - 1] = ww;
    mesboxh[bkpnum - 1] = hh;
  }
}
