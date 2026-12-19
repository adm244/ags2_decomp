int cd_getdriveletters(char *buffer) {
  // Set some global values at specific memory locations
  *(short *)0xcf7bc = 0x150d;
  
  // Calculate and store values based on the global at 0x118514
  int drive_info = *(int *)0x118514;
  *(short *)0xcf7c2 = (drive_info >> 4) & 0xFFFF;
  *(short *)0xcf7b0 = drive_info & 0xF;

  // Call __dpmi_int with specific arguments
  __dpmi_int(0x2f, (int)0xcf7a0);

  // Call index function with calculated arguments
  index(drive_info, 0x1a, (int)buffer);

  // Return the value from a specific memory location
  return *(int *)0xcf770;
}
