void decrypt_text(char *sptr) {
  int i = 0;
  while (1) {
    sptr[0] = sptr[0] - data_b2ecc[i];
    if (sptr[0] == 0)
      break;
    i++;
    sptr++;
    if (i > 10)
      i = 0;
  }
}
