void wremap(void *arg1, void *arg2, int arg3) {
  int i;
  unsigned char buf[256];

  for (i = 0; i <= 255; i++) {
    buf[i] = sub_3cd1c(((char*)arg1)[i * 4], ((char*)arg1)[i * 4 + 1], ((char*)arg1)[i * 4 + 2], arg3);
  }
  if (*(int*)0xb2ebc > 0) {
    buf[0] = 0;
  }
  for (i = 0; i < (*(int*)arg2) * *((int*)arg2 + 1); i++) {
    int v1 = i % *((int*)arg2);
    int v2 = i / *((int*)arg2);
    int v3 = sub_1c1b4(arg2, v1, v2);
    sub_1c180(arg2, v1, v2, buf[v3]);
  }
}
