void gmtsub(int a1, int a2, int a3) {
  int esi = a2;
  int ebx = a3;

  if (play.gscript_timer == 0) {
    play.gscript_timer = 1;
    gmtload(0x221264);
  }

  timesub(a1, 0x221264, esi, ebx);

  if (esi != 0) {
    *(int *)(ebx + 0x24) = 0x1f31e2;
  } else {
    *(int *)(ebx + 0x24) = 0x221a50;
  }
}
