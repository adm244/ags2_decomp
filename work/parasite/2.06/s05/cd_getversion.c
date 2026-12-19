int cd_getversion() {
  // Set up the CD version request
  *(short*)0xcf7bc = 0x150c;
  *(short*)0xcf7b0 = 0;

  // Call the DPMI interrupt to get the CD version
  __dpmi_int(0x2f, (void*)0xcf7a0);

  // Check if the CD version is supported
  if (*(short*)0xcf7b0 != 0) {
    // If supported, return the version number
    return *(short*)0xcf7b0;
  } else {
    // If not supported, return 0x100
    return 0x100;
  }
}
