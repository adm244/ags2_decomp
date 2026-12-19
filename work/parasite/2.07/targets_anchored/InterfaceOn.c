void InterfaceOn(int ifn) {
  int index;
  int* iface_ptr;

  // Check if ifn is out of bounds
  if ((ifn < 1) | (ifn >= *(int*)0xc8644)) {
    quit("!InterfaceOn: invalid GUI specified");
  }

  // Calculate the index and pointer for the interface
  index = ifn - 1;
  iface_ptr = (int*)0xc99d8;
  index = (index * 32) + index;
  index *= 4;

  // Check if the interface is already on
  if (*(int*)(iface_ptr + index + 0x90) != 1) {
    // Turn on the interface
    *(int*)(iface_ptr + index + 0x90) = 1;

    // Check if it's a popup interface
    if (*(int*)(iface_ptr + index + 0x40) == 2) {
      // Increment game_paused
      *(int*)0xc99b8 += 1;
    } else if (*(int*)(iface_ptr + index + 0x40) == 1) {
      // Turn off the interface (this seems to be a special case)
      *(int*)(iface_ptr + index + 0x90) = 0;
    }
  }
}
