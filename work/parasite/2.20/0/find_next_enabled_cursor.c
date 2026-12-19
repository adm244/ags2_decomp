void find_next_enabled_cursor(int startwith) {
  int testing = startwith;
  do {
    int index = testing * 8 + 0x2558;
    if ((game.mcurs[index].flags & 0x4) == 0)
      goto continue_loop;
    if ((game.mcurs[index].flags & 0x2) != 0)
      break;
    continue_loop:
    testing++;
    if (testing > 9)
      testing = 0;
  } while (testing != startwith);
  if (testing != startwith) {
    push(testing);
    call(0xa674); // set_cursor_mode
  }
}
