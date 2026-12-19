int wnewblock(int a1, int a2, int a3, int a4) {
  int v1;
  int v2;
  int v3;

  v1 = (a3 - a1) + 1;
  v2 = (a4 - a2) + 1;
  if (v1 <= 0) {
    v1 = 1;
  }
  if (v2 <= 0) {
    v2 = 1;
  }
  v3 = 0xc24a4;
  *(int*)v3 = my_alloc_block(v1, v2);
  if (*(int*)v3 == 0) {
    return 0;
  }
  draw_block(*(int*)0xc247c, *(int*)v3, a1, a2, 0, 0, *(int*)(*(int*)v3), *(int*)(*(int*)v3 + 4));
  return *(int*)v3;
}
