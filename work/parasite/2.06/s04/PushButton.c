void PushButton(int *control, int x, int y, int width, int height, const char *text) {
  int *new_control = (int *)malloc(sizeof(int));
  *new_control = NewControl(control);
  (*new_control)[0x20] = (int)"PushButton"; // 0x1e1f4 is the address of the string "PushButton"
  (*new_control)[0] = x;
  (*new_control)[0x4] = y;
  (*new_control)[0x8] = width;
  (*new_control)[0xC] = height + 1; // inc ecx
  (*new_control)[0x10] = 0;
  strcpy((char *)((*new_control) + 0x24), text);
}
