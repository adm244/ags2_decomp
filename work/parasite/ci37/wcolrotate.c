void wcolrotate(int a, int b, int c, int *d) {
  unsigned char al = a;
  unsigned char dl = b;
  int local_8;
  int local_c;

  local_c = d[al];
  local_8 = al;
  while (local_8 < dl) {
    d[local_8] = d[local_8 + 1];
    local_8++;
  }
  d[dl] = local_c;
}
