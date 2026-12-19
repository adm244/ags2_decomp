int cpackbitl(char *arg1, int arg2, int arg3) {
  int var_4 = 0;
  int var_8;
  int var_c;
  int var_10;

  while (var_4 < arg2) {
    var_8 = var_4;
    var_c = var_8 + 1;
    var_10 = var_8 + 126;
    if (arg2 < var_10) {
      var_10 = arg2 - 1;
    }
    if (var_8 == arg2 - 1) {
      write_compressed(0, arg3);
      write_compressed(arg1[var_8], arg3);
      var_4++;
    } else if (arg1[var_8] == arg1[var_c]) {
      while ((var_10 > var_c) && (arg1[var_c] == arg1[var_c + 1])) {
        var_c++;
      }
      write_compressed(var_8 - var_c, arg3);
      write_compressed(arg1[var_8], arg3);
      var_4 = var_4 + 1 + (var_c - var_8);
    } else {
      while ((var_10 > var_c) && (arg1[var_c] != arg1[var_c + 1])) {
        var_c++;
      }
      write_compressed(var_c - var_8, arg3);
      write_compressed_block(arg1 + var_8, var_c - var_8 + 1, 1, arg3);
      var_4 = var_4 + 1 + (var_c - var_8);
    }
  }
  return var_4;
}
