void run_event_block_inv(void *evpt, int evnt, int invn, int updd) {
  if (updd) {
    /* unresolved external at 0x3e640 */
    unresolved_0x3e640(2);
    play.abuf = (char *)0xc5294;
    /* unresolved external at 0x23c8 */
    unresolved_0x23c8(0, (char *)0xf9f9c, 0, 0);
  }
  *(int *)0xe589c = 0xad4b;
  /* unresolved external at 0x15650 */
  unresolved_0x15650(evpt, evnt, invn);
  if (updd) {
    play.abuf = (char *)0xf9f9c;
    /* unresolved external at 0x3e640 */
    unresolved_0x3e640(1);
  }
}
