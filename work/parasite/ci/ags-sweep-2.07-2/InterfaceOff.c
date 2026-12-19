void InterfaceOff(int ifn) {
  int index;
  int offset;

  // Check if ifn is out of bounds
  if ((ifn < 1) | (ifn >= *(int *)0xc8644)) {
    quit("!InterfaceOff: invalid GUI specified");
  }

  // Calculate offset for array access
  index = ifn - 1;
  offset = (index * 32) + index;

  // Disable the interface
  if (*(int *)(*(int *)0xc99d8 + (offset * 4) + 0x90) != 0) {
    *(int *)(*(int *)0xc99d8 + (offset * 4) + 0x90) = 0;

    // Check popup type and adjust game_paused if necessary
    if (*(int *)(*(int *)0xc99d8 + (offset * 4) + 0x40) == 2) {
      *(int *)0xc99b8 -= 1;
    } else if (*(int *)(*(int *)0xc99d8 + (offset * 4) + 0x40) == 1) {
      *(int *)(*(int *)0xc99d8 + (offset * 4) + 0x90) = -1;
    }
  }
}
