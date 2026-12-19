void restore_game_dialog() {
  int toload;
  int ecret;

  if (play.debug_mode == 0) {
    request_restoregame += 1;
    return;
  }

  setup_for_dialog();
  toload = loadgamedialog();
  restore_after_dialog();

  if (toload >= 0) {
    /* unresolved external at 0x1cb60 */
    __asm__ __volatile__(
      "push %%eax\n\t"
      "push %1\n\t"
      "call 0x1cb60\n\t"
      "add %%esp, $8\n\t"
      : "=a"(ecret)
      : "g"(toload)
      : "memory"
    );

    if (ecret < 0) {
      char buffer[100];
      sprintf(buffer, "Unable to load game (error code %d).", -ecret);
      quit(buffer);
    }
  }
}
