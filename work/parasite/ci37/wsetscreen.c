void wsetscreen(int val) {
  if (val == 0) {
    play.screen_is_faded_out = screen_is_faded_out_val;
  } else {
    play.screen_is_faded_out = val;
  }
}
