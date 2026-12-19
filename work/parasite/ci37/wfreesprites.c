void wfreesprites(int *arg0, int arg1, int arg2) {
  int var_4;
  var_4 = arg1;
  while (arg2 >= var_4) {
    if (arg0[var_4] != 0) {
      wfree(arg0[var_4]);
    }
    arg0[var_4] = 0;
    var_4++;
  }
}
