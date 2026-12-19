void MyLabel(int *control, int x, int y, int z, char *text) {
  int *new_control;
  new_control = NewControl(control);
  new_control[0x20 / 4] = (int)0x1e1b4;
  strcpy((char *)(control + 0x24 / 4), text);
  control[0] = x;
  control[1] = y;
  control[2] = z;
  control[3] = *(int *)0xc2328;
}
