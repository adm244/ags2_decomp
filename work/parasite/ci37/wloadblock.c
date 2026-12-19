int wloadblock(char *filename) {
  void *fp;
  short v2;
  short v4;
  int c;

  fp = (void *)icopen(filename, "rb");
  if (!fp) {
    return 0;
  }
  v2 = my_read_short(fp);
  v4 = my_read_short(fp);
  cc_ds = ccAllocBlock(v2, v4);
  c = 0;
  while (c < v4) {
    ccUnserializeData(cc_ds + (c * 4) + 0x40, v2, 1, fp);
    c++;
  }
  ccCloseFile(fp);
  return cc_ds;
}
