void DisplaySpeech(int aschar, int askip, char *texx) {
  if ((aschar < 0) | (aschar >= MAXGSVALUES)) {
    quit("!DisplaySpeech: invalid character specified");
  }

  if (askip != 0) {
    play.messagetime = (strlen(texx) / play.text_speed + 1) * frames_per_second;
  }

  int textcol = (game.chars[aschar].flags & OCHF_SPEECHCOL) >> OCHF_SPEECHCOLSHIFT;
  textcol &= 0xff;

  int widd = scrnwid / 2 + scrnwid / 4;
  int tdxp = -1, tdyp = -1;
  int oldview = -1;
  block closeupface = NULL;

  if (game.chars[aschar].room == displayed_room) {
    tdxp = game.chars[aschar].x * sxmult - offsetx;
    if (tdxp < 2) tdxp = 2;

    int sppic = views[game.chars[aschar].view].frames[game.chars[aschar].loop][game.chars[aschar].frame].pic;
    tdyp = game.chars[aschar].y * symult - spriteheight[sppic] - offsety - 25;
    if (tdyp < 5) tdyp = 5;

    tdxp = -tdxp; // tell it to centre it

    if ((game.chars[aschar].talkview >= 0) && (game.options[OPT_SPEECHTYPE] == 1)) {
      // Sierra-style close-up portrait
      int bigx = 0, bigy = 0, kk;
      ViewStruct *viptr = &views[game.chars[aschar].talkview];
      for (kk = 0; kk < viptr->numframes[0]; kk++) {
        int tw = spritewidth[viptr->frames[0][kk].pic];
        if (tw > bigx) bigx = tw;
        tw = spriteheight[viptr->frames[0][kk].pic];
        if (tw > bigy) bigy = tw;
      }

      closeupface = create_bitmap(bigx + 1, bigy + 1);
      clear(closeupface);
      draw_sprite(closeupface, images[viptr->frames[0][0].pic], 0, 0);
      face_talking = add_screen_overlay(10, 20, OVER_PICTURE, closeupface);
      facetalkframe = 0;
      facetalkwait = viptr->frames[0][0].speed + 5;
      facetalkview = game.chars[aschar].talkview;
      tdxp = bigx + 15; tdyp = 23;

      if (widd > scrnwid - 5 - tdxp) {
        widd = scrnwid - 5 - tdxp;
      }
    } else if (game.chars[aschar].talkview >= 0) {
      // Lucasarts-style speech
      oldview = game.chars[aschar].view;
      game.chars[aschar].animating = (1 | CHANIM_REPEAT | (CHANIM_SPEED << 8));
      game.chars[aschar].view = game.chars[aschar].talkview;
      game.chars[aschar].frame = 0;
      game.chars[aschar].flags |= CHF_FIXVIEW;
    }
  }

  _display_at(tdxp, tdyp, widd, texx, 0, textcol);

  if (closeupface != NULL) {
    remove_screen_overlay(OVER_PICTURE);
  }

  face_talking = -1;

  if (oldview >= 0) {
    game.chars[aschar].flags &= (~CHF_FIXVIEW);
    game.chars[aschar].view = oldview;
    game.chars[aschar].animating = 0;
    game.chars[aschar].frame = 0;
  }
}
