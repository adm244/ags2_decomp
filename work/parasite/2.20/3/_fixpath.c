void _fixpath(char *dst, const char *src) {
  char *p = dst;
  int case_preserved = _preserve_fncase(src);
  int lfn_enabled = _use_lfn(0);
  char drive_letter = src[0];
  char current_dir[260];

  if ((drive_letter >= 'a' && drive_letter <= 'z') |
      (drive_letter >= 'A' && drive_letter <= 'Z')) {
    if (src[1] == ':') {
      *p++ = drive_letter;
      *p++ = ':';
      src += 2;
      if (drive_letter >= 'a')
        drive_letter -= 0x20;
      drive_letter -= 'A' - 1;
    }
  }

  while (*src) {
    if (*src == '/' || *src == '\\') {
      *p++ = '/';
      src++;
    } else if (*src == '.' && src[1] == '.' &&
               (src[2] == '/' || src[2] == '\\' || src[2] == 0)) {
      src += 2;
      while (p > dst && *--p != '/')
        ;
      if (p == dst)
        *p++ = '/';
    } else if (*src == '.' && (src[1] == '/' || src[1] == '\\' || src[1] == 0)) {
      src++;
    } else {
      *p++ = *src++;
    }
  }

  *p = 0;

  if (p == dst + 2 && dst[2] == 0) {
    dst[2] = '/';
    p = dst + 3;
  }

  if (p > dst + 2) {
    char short_name[13];
    char *q = dst + 2;
    while (*q == '/')
      q++;
    memcpy(short_name, q, p - q);
    short_name[p - q] = 0;
    _lfn_gen_short_fname(short_name, short_name);
    if (strcmp(short_name, q) == 0) {
      while (q < p) {
        if (*q >= 'a')
          *q -= 0x20;
        q++;
      }
    }
  }
}
