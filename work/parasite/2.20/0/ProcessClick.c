void ProcessClick(int xx, int yy, int mood) {
  xx += ds:0xbff60 / ds:0xaf204;
  yy += ds:0xbff64 / ds:0xaf208;
  if ((mood != 0) | (ds:0xb2c52 != 0)) {
    int hsnum = /* unresolved external at 0xf370 */;
    if (hsnum > 0) {
      if (/* unresolved external at 0xaf20c */ > 0) {
        xx = /* unresolved external at 0xaf20c */;
        yy = /* unresolved external at 0xaf20c */;
      }
    }
    walk_character(ds:0xba924, xx, yy, 0, 0);
    return;
  }
  play.usedmode = mood;
  if (/* unresolved external at 0x167bc */) return;
  if (/* unresolved external at 0x16278 */) return;
  int hotspothere = /* unresolved external at 0xf370 */;
  int passon = -1, cdata = -1;
  if (mood == 3) passon = 4;
  else if (mood == 0) passon = 0;
  else if (mood == 1) passon = 1;
  else if (mood == 2) passon = 2;
  else if (mood == 5) { passon = 7; }
  else if (mood == 4) { 
    passon = 3;
    cdata = ds:0xcf770 + 0x34;
    play.usedinv = cdata;
  }
  if ((ds:0xb2c48 == 0) & (mood == 1)) ;
  else if (mood != 0)
    MoveCharacterToHotspot(ds:0xba924, hotspothere);
  ds:0xe589c = 0x9e23;
  ds:0xe58a0 = hotspothere;
  if (passon >= 0)
    run_event_block(ds:0xbff74 + (hotspothere * 0x170), passon, cdata);
  run_event_block(ds:0xbff74 + (hotspothere * 0x170), -1, 5);
}
