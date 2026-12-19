void _sc_strcat(char *s1, char *s2) {
  int max_strlen = 0xC7;
  if ((((long)s1 > (long)&game.iface[0]) & ((long)s1 < (long)&game.iface[11])) != 0) {
    max_strlen = 40;
  }
  int most_to_copy = (max_strlen - strlen(s1)) - 1;
  /* unresolved external at 0x94be0 */
  ((void (*)(char *, char *, int))0x94be0)(s1, s2, most_to_copy);
  s1[max_strlen - 1] = 0;
}
