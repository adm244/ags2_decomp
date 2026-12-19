int load_lzw(char *filename, int a2, void *buf) {
  int v4;
  int v5;
  int v6;
  int v7;
  int v8;
  int i;

  ds_c24c4 = a2;
  v4 = sub_2295c(filename, "rb");
  sub_a06d4(v4, a2, 0);
  sub_a04ec(a2, 4, 256, v4);
  sub_a04ec(&ds_d24a4, 4, 1, v4);
  sub_a04ec(&v5, 4, 1, v4);
  v5 += sub_a0e64(v4);
  ds_d24a0 = 0;
  ds_d24a8 = 0;
  v6 = sub_2b1bc(v4);
  v7 = v6;
  v6 += 8;
  if (a2 != 0) {
    sub_3a640(a2);
  }
  a2 = sub_3a628(*(int*)(v7 + 4), *(int*)(v7 + 4));
  ds_c24c4 = a2;
  i = 0;
  while (i < *(int*)(v7 + 4)) {
    sub_a0f8c(*(int*)(4 * i + a2 + 64), v6 + i * *(int*)(v7 + 4), *(int*)(v7 + 4));
    i++;
  }
  sub_a0618(v4);
  return v5;
}
