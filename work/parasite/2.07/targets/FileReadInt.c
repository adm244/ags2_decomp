int FileReadInt(int handle) {
  if (fgetc((void*)handle) != 0x49) {
    quit("!FileReadInt: File read back in wrong order");
  }
  return getw((void*)handle);
}
