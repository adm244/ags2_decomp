void wremap(void *arg0, void *arg1, int arg2) {
  int i = 0;
  unsigned char buf[256];
  while (i <= 255) {
    buf[i] = sub_3cd1c(arg2, ((unsigned char*)arg0)[i], ((unsigned char*)arg0)[i+1], ((unsigned char*)arg0)[i+2]);
    i++;
  }
  if (ds_b2ebc > 0) {
    buf[0] = 0;
  }
  i = 0;
  while (i < (((int*)arg1)[0] * ((int*)arg1)[1])) {
    int rem = i % ((int*)arg1)[0];
    int div = i / ((int*)arg1)[0];
    int v = sub_1c1b4(arg1, rem, div);
    sub_1c180(arg1, rem, div, buf[v]);
    i++;
  }
}
