void _exit(int status) {
  if ((*(int *)0x125574 != *(int *)0x93f54) |
      (*(short *)0x125578 != *(short *)0x93f58)) {
    /* do nothing */
  } else {
    __djgpp_exception_toggle();
  }
  /* The original assembly does not return the status, but for completeness: */
  /* In the original context, the status is passed via the stack, */
  /* but the function does not use it. */
}
