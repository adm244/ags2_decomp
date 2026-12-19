int printchar(int a1, int a2, int a3) {
  int v1, v2, v3, v4, v5, v6, v7, v8;
  if ((a3 < 0) | (a3 > 127))
    return 0;
  v3 = a2 + 15;
  v3 = a2 + *(short*)v3;
  v3 = a2 + *(short*)(v3 + a3 * 2);
  v4 = v3 + 4;
  v1 = a1;
  v5 = (*(short*)v3 - 1 < 0 ? *(short*)v3 - 1 + 7 : *(short*)v3 - 1) / 8 + 1;
  v6 = 0;
  if (v6 >= *(short*)(v3 + 2))
    goto LABEL_25;
  do {
    v7 = 0;
    if (v7 >= *(short*)v3)
      goto LABEL_23;
    do {
      v8 = v4;
      v8 += v6 * v5 + (v7 < 0 ? v7 + 7 : v7) / 8;
      if ((((*((unsigned char*)v8) & (128 >> (v7 - (v7 < 0 ? v7 + 7 : v7) / 8 * 8))) != 0)) && (ds_b2eb4 != 1)) {
        // truncated due to assembly snippet ending
      }
      v7++;
    } while (v7 < *(short*)v3);
    LABEL_23:
    v6++;
  } while (v6 < *(short*)(v3 + 2));
  LABEL_25:
  return 0;
}
