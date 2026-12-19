void wsetmode(int mode) {
  _wsetmode_unknown = mode;
  memset((void*)0xc2480, 0, 0x10);
}
