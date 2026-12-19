void wsavesprites(int arg0, int arg1, int arg2, int arg3) {
  int local_20;
  short local_6;
  int local_c;
  int local_10;
  int local_14;

  local_c = (int)fopen(arg1, "wb");
  local_6 = 4;
  fwrite(&local_6, 2, 1, (FILE *)local_c);
  fwrite("wb", 13, 1, (FILE *)local_c);
  local_14 = 0;
  for (local_10 = 0; local_10 <= 255; local_10++) {
    fwrite((void *)(arg0 + local_10 * 4), 3, 1, (FILE *)local_c);
  }
  for (local_10 = arg3; local_10 <= arg4; local_10++) {
    if (*(int *)(arg2 + local_10 * 4) != 0) {
      local_14 = local_10;
    }
  }
  local_6 = (short)local_14;
  fwrite(&local_6, 2, 1, (FILE *)local_c);
  for (local_10 = arg3; local_10 <= local_14; local_10++) {
    if (*(int *)(arg2 + local_10 * 4) == 0) {
      local_6 = 0;
      fwrite(&local_6, 2, 1, (FILE *)local_c);
    } else {
      local_6 = 1;
      fwrite(&local_6, 2, 1, (FILE *)local_c);
      local_6 = *(short *)(*(int *)(arg2 + local_10 * 4));
      fwrite(&local_6, 2, 1, (FILE *)local_c);
      local_6 = *(short *)(*(int *)(arg2 + local_10 * 4) + 4);
      fwrite(&local_6, 2, 1, (FILE *)local_c);
      fwrite(*(void **)(*(int *)(arg2 + local_10 * 4) + 64), *(int *)(*(int *)(arg2 + local_10 * 4) + 4), *(int *)(*(int *)(arg2 + local_10 * 4)), (FILE *)local_c);
    }
  }
  fclose((FILE *)local_c);
}
