void draw_screen_background() {
  int aa;
  if (is_complete_overlay != 0) return;
  our_eip = 30;
  if ((thisroom.width > 320) | (thisroom.height > 200)) {
    offsetx = playerchar->x * sxmult - scrnwid / 2;
    offsety = playerchar->y * symult - scrnhit / 2;
    if (offsetx < 0) offsetx = 0;
    if (offsety < 0) offsety = 0;
    if (offsetx + scrnwid > thisroom.width * sxmult)
      offsetx = thisroom.width * sxmult - scrnwid;
    if (offsety + scrnhit > thisroom.height * symult)
      offsety = thisroom.height * symult - scrnhit;
  }
  our_eip = 31;
  wputblock(-offsetx, -offsety, thisroom.ebscene[play.bg_frame], 0);
  clear_sprite_list();
  if ((debug_flags & DBG_NOOBJECTS) == 0) {
    int useindx;
    our_eip = 32;
    // draw objects
    for (aa = 0; aa < croom->numobj; aa++) {
      if (objs[aa].on == 0) continue;
      useindx = aa;
      if (actsps[useindx] != NULL) wfreeblock(actsps[useindx]);
      int atxp = objs[aa].x * sxmult - offsetx;
      int atyp = objs[aa].y * symult - spriteheight[objs[aa].num] - offsety;
      actsps[useindx] = wallocblock(spritewidth[objs[aa].num], spriteheight[objs[aa].num]);
      clear(actsps[useindx]);
      draw_sprite(actsps[useindx], images[objs[aa].num], 0, 0);
      sort_out_walk_behinds(actsps[useindx], atxp + offsetx, atyp + offsety, objs[aa].y);
      add_to_sprite_list(actsps[useindx], atxp, atyp, (thisroom.objbaseline[aa] < 1) ? objs[aa].y : thisroom.objbaseline[aa]);
    }
    our_eip = 33;
    // draw characters
    for (aa = 0; aa < game.numcharacters; aa++) {
      if (game.chars[aa].on == 0) continue;
      if (game.chars[aa].room != displayed_room) continue;
      useindx = aa + MAX_INIT_SPR;
      if (actsps[useindx] != NULL) wfreeblock(actsps[useindx]);
      CharacterInfo *chin = &game.chars[aa];
      int sppic = views[chin->view].frames[chin->loop][chin->frame].pic;
      int onarea = getpixel(thisroom.walls, chin->x, chin->y);
      if (onarea == 0) {
        // the path finder sometimes slightly goes into non-walkable areas;
        // so check for scaling in adjacent pixels
        const int TRYGAP = 2;
        onarea = getpixel(thisroom.walls, chin->x + 2, chin->y);
        if (onarea == 0) onarea = getpixel(thisroom.walls, chin->x - 2, chin->y);
        if (onarea == 0) onarea = getpixel(thisroom.walls, chin->x, chin->y + 2);
        if (onarea == 0) onarea = getpixel(thisroom.walls, chin->x, chin->y - 2);
      }
      int zoom_level = 100;
      if (chin->flags & CHF_MANUALSCALING) ;
      else if ((onarea >= 0) & (onarea < MAX_WALK_AREAS)) {
        zoom_level = thisroom.walk_area_zoom[onarea] + 100;
      }
      /* unresolved external at 0x3cc44 */
      /* unresolved external at 0x3cc5c */
      /* unresolved external at 0x43d0c */
      /* unresolved external at 0x47150 */
    }
  }
  /* unresolved external at 0x1cec4 */
  /* unresolved external at 0x1d1ac */
}
