void FaceLocation(int cha, int xx, int yy) {
  if (!is_valid_character(cha)) {
    quit("!FaceLocation: Invalid character specified");
  }

  CharacterInfo *chap = (CharacterInfo *)((char *)game.chars + (cha * sizeof(CharacterInfo)));
  int diffrx = xx - chap->x;
  int diffry = yy - chap->y;
  int useloop = -1;
  int wanthoriz = 0;

  if (abs(diffry) < abs(diffrx)) {
    wanthoriz = 1;
  }

  if ((wanthoriz == 1) & (diffrx > 0)) {
    useloop = 2;
  } else if ((wanthoriz == 1) & (diffrx < 0)) {
    useloop = 1;
  } else if (diffry > 0) {
    useloop = 0;
  } else if (diffry < 0) {
    useloop = 3;
  }

  chap->loop = useloop;
  chap->frame = 0;
}
