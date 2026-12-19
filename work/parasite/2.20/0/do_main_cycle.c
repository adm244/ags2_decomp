void do_main_cycle(int untilwhat, int daaa) {
  main_loop_until(untilwhat, daaa, 0);
  play.disabled_user_interface = 3;
  /* unresolved external at 0x20310 */();
  while (1) {
    if (/* unresolved external at 0x20310 */() != 0)
      break;
  }
}
