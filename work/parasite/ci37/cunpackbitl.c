int cunpackbitl(char *out, int max_out, int handle) {
  int out_pos = 0;
  int c;
  int count;
  char val;

  while (out_pos < max_out) {
    c = get_our_char(handle);
    if (check_end_of_file(handle))
      break;

    val = (char)c;
    if (val == -128)
      val = 0;

    if (val < 0) {
      count = 1 - val;
      val = (char)get_our_char(handle);
      count--;
      while (count != -1) {
        if (max_out == out_pos)
          return -1;
        out[out_pos] = val;
        out_pos++;
        count--;
      }
    } else {
      count = val + 1;
      count--;
      while (count != -1) {
        if (max_out == out_pos)
          return -1;
        out[out_pos] = (char)get_our_char(handle);
        out_pos++;
        count--;
      }
    }
  }
  return check_end_of_file(handle);
}
