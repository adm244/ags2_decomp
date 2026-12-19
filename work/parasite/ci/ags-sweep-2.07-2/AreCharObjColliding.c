int AreCharObjColliding(int charid, int objid) {
  int result;

  if (!is_valid_object(objid)) {
    quit("!AreCharObjColliding: invalid object number");
  }

  if ((charid < 0) | (charid >= game.numcharacters)) {
    quit("!AreCharObjColliding: invalid character");
  }

  if (game.chars[charid].room != displayed_room) {
    result = 0;
  } else {
    int sppic = views[game.chars[charid].view].frames[game.chars[charid].loop][game.chars[charid].frame].pic;
    int w1 = spritewidth[sppic] / sxmult;
    int h1 = spriteheight[sppic] / symult;
    int o1x = objs[objid].x;
    int o1y = objs[objid].y - spriteheight[objs[objid].num] / symult;
    int o2x = game.chars[charid].x - w1 / 2;
    int o2y = game.chars[charid].y - 5;

    result = (o2x >= o1x - w1) &
             (o2x <= o1x + spritewidth[objs[objid].num] / sxmult) &
             (o2y >= o1y - h1) &
             (o2y <= o1y + spriteheight[objs[objid].num] / symult);
  }

  return result;
}
