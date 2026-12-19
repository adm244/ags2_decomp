char* make_ts_func_name(char* base, int iii, int subd) {
  char bname[256];
  char bne[256];

  sprintf(bname, base, iii);
  sprintf(bne, "%s_%c", bname, subd + 'a');
  return &bne[0];
}
