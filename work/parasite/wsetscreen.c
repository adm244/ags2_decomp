void wsetscreen(int val) {
  if (val == 0) {
    play.screen_unset = screen_unset_default;
  } else {
    play.screen_unset = val;
  }
}
