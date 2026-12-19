void RunDialog(int tum) {
  if ((tum < 0) | (tum >= game.numdialog)) {
    quit("!SetBackgrondFrame: invalid frame number specified");
  }
  if (inside_script) {
    request_dialog = tum;
  } else {
    /* unresolved external at 0xfb30 */
    ((void (*)(int))0xfb30)(tum);
  }
  if (tum >= 0) {
    play.wait_counter = tum;
  }
}
