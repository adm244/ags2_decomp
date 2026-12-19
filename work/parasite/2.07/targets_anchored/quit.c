void quit(char *quitmsg) {
  char buffer[0x124];

  /* unresolved external at 0x3bce4 */
  __asm__ __volatile__ (
    "push 0x0\n\t"
    "push 0x0\n\t"
    "push 0x19\n\t"
    "push 0x50\n\t"
    "push 0xffffffff\n\t"
    "call 0x3bce4\n\t"
    "add esp, 0x14"
  );

  /* unresolved external at 0x3b800 */
  __asm__ __volatile__ ("call 0x3b800");

  if (quitmsg[0] != '|') {
    if (quitmsg[0] == '!') {
      quitmsg++;
      printf(
        "An error has occured. Please contact the game author for support, as this\n"
        "problem is caused by the game rather than the interpreter.\n"
        "(ACI version " ACI_VERSION_TEXT ")\n\nError: "
      );
    } else {
      printf(
        "An internal error has occured. Please note down the following information.\n"
        "If the problem persists, contact Chris Jones.\n"
        "(ACI version " ACI_VERSION_TEXT ")\n\nError: "
      );
    }

    if (quitmsg[0] != '|') {
      sprintf(buffer, "%s\n", quitmsg);
      printf(buffer);
    }
  }

  if (play.debug_mode != 0) {
    printf("Average fps: %d\n", fps);
  }

  _bcopy("~ac*.tmp", buffer, 0x20);
  remove(buffer);

  _bcopy("agssave.999", buffer, 0x1e);
  _bcopy(buffer, buffer, 1);
  remove(buffer);

  proper_exit = 1;
  exit(3);
}
