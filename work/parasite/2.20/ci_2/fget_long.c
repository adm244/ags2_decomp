long fget_long(FILE *iii) {
  long tmpp;
  fread(&tmpp, 4, 1, iii);
  return tmpp;
}
