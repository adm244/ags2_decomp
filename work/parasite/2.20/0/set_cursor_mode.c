void set_cursor_mode(int newmode)
{
  /* cursor flags are at address 0xb5180, each entry 24 bytes long */
  unsigned char *flags = (unsigned char *)0xb5180;

  if (flags[newmode * 24] & 0x2) {
    find_next_enabled_cursor(newmode);
    return;
  }

  if (newmode == 4) {
    int *p = (int *)0xcf770;
    if (p[0x34 / 4] == -1) {
      /* no special handling – fall through */
    }
  }

  cur_mode = newmode;
  set_default_cursor();
}
