void play_flc_file(int numb, int playflags) {
  char oldpal[256 * 3];
  /* unresolved external at 0x4ea68 */
  unresolved_external_0x4ea68(0, 255, oldpal);
  play.canabort = playflags;
  char flicnam[20];
  /* unresolved external at 0x94fb8 */
  unresolved_external_0x94fb8(flicnam, "flic%d.flc", numb);
  FILE *iii;
  /* unresolved external at 0x2d2f4 */
  iii = (FILE *)unresolved_external_0x2d2f4(flicnam, "rb");
  if (iii == NULL) {
    /* unresolved external at 0x94fb8 */
    unresolved_external_0x94fb8(flicnam, "flic%d.fli", numb);
    /* unresolved external at 0x2d2f4 */
    iii = (FILE *)unresolved_external_0x2d2f4(flicnam, "rb");
  }
  if (iii == NULL) {
    quit("!FLIC animation not found");
  }
  /* unresolved external at 0x94664 */
  unresolved_external_0x94664(iii, 8, 1, iii);
  /* unresolved external at 0x9447c */
  unresolved_external_0x9447c(iii, 2, 1, &fliwidth);
  /* unresolved external at 0x9447c */
  unresolved_external_0x9447c(iii, 2, 1, &fliheight);
  /* unresolved external at 0x945a8 */
  unresolved_external_0x945a8(iii);
  void *fli_buffer;
  /* unresolved external at 0x47a28 */
  fli_buffer = unresolved_external_0x47a28(640, 400);
  if (fli_buffer == NULL) {
    quit("Not enough memory to play animation");
  }
  /* unresolved external at 0x4f37c */
  unresolved_external_0x4f37c(screen);
  if (/* unresolved external at 0x94fb8 */ unresolved_external_0x94fb8(flicnam, fli_buffer, 0, fli_callback) == FLI_ERROR) {
    quit("FLI/FLC animation play error");
  }
  /* unresolved external at 0x4f37c */
  unresolved_external_0x4f37c(fli_buffer);
  /* unresolved external at 0x4ea68 */
  unresolved_external_0x4ea68(0, 255, oldpal);
}
