int savecompressed_allegro(int a1, void *a2, int a3, int a4) {
  int v1;
  char *v2;
  int v3;

  v2 = (char *)malloc(*((int *)a2) * *((int *)a2 + 1) + 4);
  v1 = (int)v2;
  *(short *)v1 = *(short *)a2;
  *(short *)(v1 + 2) = *((short *)a2 + 2);
  pack_bitmap(v1 + 4, *((int *)a2 + 16), *((int *)a2) * *((int *)a2 + 1));
  v3 = pack_to_file(a1, v1, a3, a4);
  free(v1);
  return v3;
}
