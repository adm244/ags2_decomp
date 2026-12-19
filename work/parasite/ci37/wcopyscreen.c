void wcopyscreen(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) {
  if (a7 == 0) {
    a7 = *(int*)0xd384c;
  }
  if (a8 == 0) {
    a8 = *(int*)0xd384c;
  }
  wcopyscreen_helper(a7, a8, a1, a2, a3, a4, (a6 - a2) + 1, (a5 - a1) + 1);
}
