int loadcompressed_allegro(int a1, int *a2, int a3) {
  int v4;
  short v6;
  short v8;
  int v12;
  int v16;

  pack_fseek(a1, 0, a3);
  v4 = *a2;
  destroy_bitmap(v4);
  pack_fread(&v6, 2, 1, a1);
  pack_fread(&v8, 2, 1, a1);
  v4 = create_new_bitmap(v6, v8);
  *a2 = v4;
  v12 = 0;
  while (v12 < v8) {
    read_bitmap_line(v4, v12, *(int *)(v4 + 4 * v12 + 64), a1);
    v12++;
  }
  pack_fread(a1, 768, 1);
  v16 = pack_igetw(a1);
  return v16;
}
