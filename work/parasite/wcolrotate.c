void wcolrotate(int arg1, int arg2, int arg3, int *arg4) {
  unsigned char v1 = arg1;
  unsigned char v2 = arg2;
  int v3 = arg4[v1];
  int v4 = v1;
  while (v4 < v2) {
    arg4[v4] = arg4[v4 + 1];
    v4++;
  }
  arg4[v2] = v3;
}
