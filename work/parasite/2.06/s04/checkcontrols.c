int checkcontrols()
{
  int smcode = 0;
  int controlid = 0;
  int kk;

  // Set smcode to 0
  *(int *)0xced04 = 0;

  // Initialize loop counter
  kk = 0;

  // Loop through controls
  while (kk <= 0x13) {
    // Calculate offset into vobjs array
    int offset = kk * 4;

    // Check if vobjs[kk] is not NULL
    if (*(int *)(0xcede0 + offset) != 0) {
      // Call mouseisinarea on vobjs[kk]
      int result = mouseisinarea(*(int *)(0xcede0 + offset));

      // If mouse is in area
      if (result != 0) {
        // Set controlid to current index
        controlid = kk;

        // Call pressedon on vobjs[kk]
        int pressed = (*(int *)(*(int *)(0xcede0 + offset) + 0x20) + 0x10)();

        // Return result of pressedon
        return pressed;
      }
    }

    // Increment loop counter
    kk++;
  }

  // Return 0 if no control was pressed
  return 0;
}
