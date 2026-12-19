void load_main_block(void *rstruc, FILE *opty, room_file_header rfh) {
  int f;
  long tesl;

  usesmisccond = 0;
  *(short *)((char *)rstruc + 0x3718) = 0x140;
  *(short *)((char *)rstruc + 0x371a) = 0xc8;
  *(short *)((char *)rstruc + 0x371c) = 1;
  *(int *)((char *)rstruc + 0x1408) = 0;
  *(int *)((char *)rstruc + 0x2258) = 0;

  memset(((char *)rstruc + 0x36f0), 0xff, 0x28);
  memset(((char *)rstruc + 0x225c), 0, 0x50);
  memset(((char *)rstruc + 0x371e), 0, 0x1e);

  for (f = 0; f < 20; f++) {
    sprintf(((char *)rstruc + 0x22ac) + f * 30, "HOTSPOT %d", f);
    if (f == 0) strcpy(((char *)rstruc + 0x22ac), "NO HOTSPOT");
  }

  memset(((char *)rstruc + 0x2504), 0, 0xb90);
  memset(((char *)rstruc + 0x3094), 0, 0x5c8);
  memset(((char *)rstruc + 0x365c), 0, 0x94);

  fread(&((int *)((char *)rstruc + 0x414))[0], 2, 1, opty);
  fread(&((short *)((char *)rstruc + 0x416))[0], 2, 127, opty);

  if (rfh.version >= 9) {
    fread(&((int *)((char *)rstruc + 0x2258))[0], 4, 1, opty);
    fread(((char *)rstruc + 0x2504), 152, 20, opty);
    fread(((char *)rstruc + 0x3094), 152, 16, opty);
    fread(((char *)rstruc + 0x365c), 152, 1, opty);
    fread(((char *)rstruc + 0x225c), 8, 20, opty);
    fread(((char *)rstruc + 0x22ac), 30, 20, opty);
    fread(&((int *)((char *)rstruc + 0x1408))[0], 4, 1, opty);
    fread(((char *)rstruc + 0x140c), 240, ((int *)((char *)rstruc + 0x1408))[0], opty);
  } else {
    if (rfh.version < 7) {
      freadmissout(((char *)rstruc + 0x434), opty);
      ((short *)((char *)rstruc + 0x440))[5] = ((short *)((char *)rstruc + 0x440))[6] = NO_ACTION;
      freadmissout(((char *)rstruc + 0x538), opty);
      freadmissout(((char *)rstruc + 0x63c), opty);
      freadmissout(((char *)rstruc + 0x740), opty);
      fread(((char *)rstruc + 0x844), 1, 5, opty);
      fread(((char *)rstruc + 0x84b), 1, 120, opty);
      tesl = -2;
    } else {
      fread(((char *)rstruc + 0x434), 2, 127, opty);
      fread(((char *)rstruc + 0x538), 2, 127, opty);
      fread(((char *)rstruc + 0x63c), 2, 127, opty);
      fread(((char *)rstruc + 0x740), 1, 127, opty);
    }
  }

  if (rfh.version < 9) {
    for (f = 0; f < 67; f++) {
      tesl = f + 127;
      if (((short *)((char *)rstruc + 0x434))[tesl] == GRAPHSCRIPT)
        ((short *)((char *)rstruc + 0x538))[tesl] = tesl + tesl;
      
      if (((short *)((char *)rstruc + 0x434))[tesl] == RUNSCRIPT)
        usesmisccond |= 0x80;
    }
  }

  if (rfh.version >= 5) {
    fread(&((short *)((char *)rstruc + 0x8ca))[0], 2, 1, opty);
    fread(&((short *)((char *)rstruc + 0x8cc))[0], 2, 1, opty);
    fread(&((short *)((char *)rstruc + 0x8c6))[0], 2, 1, opty);
    fread(&((short *)((char *)rstruc + 0x8c8))[0], 2, 1, opty);
    memset(((char *)rstruc + 0x8d2), 0, 0x64);
    fread(&((short *)((char *)rstruc + 0x8ce))[0], 2, 1, opty);

    if (rfh.version >= 8) {
      fread(((char *)rstruc + 0x36f0), 64, ((short *)((char *)rstruc + 0x8ce))[0], opty);
      fread(&((short *)((char *)rstruc + 0x3718))[0], 2, 1, opty);
      fread(&((short *)((char *)rstruc + 0x371a))[0], 2, 1, opty);
    }

    if (rfh.version >= 10) {
      fread(&((short *)((char *)rstruc + 0x371c))[0], 2, 1, opty);
    }

    if (rfh.version >= 9) {
      fread(&((short *)((char *)rstruc + 0x371e))[0], 2, 15, opty);
    }

    fread(&((short *)((char *)rstruc + 0x936))[0], 2, 1, opty);
    fread(&((short *)((char *)rstruc + 0x941))[0], 2, 1, opty);
    fread(&((short *)((char *)rstruc + 0x8d0))[0], 2, 1, opty);

    if (rfh.version >= 2) {
      if (((short *)((char *)rstruc + 0x8d0))[0] > 0) {
        /* unresolved external at 0x35734 */
      } else {
        memset(((char *)rstruc + 0x9ec), 0, 80);
      }
    }

    for (f = 0; f < ((short *)((char *)rstruc + 0x8d0))[0]; f++) {
      fgetstring(opty, (char *)((int *)((char *)rstruc + 0x94c))[f]);
      strlen((char *)((int *)((char *)rstruc + 0x94c))[f]);
      ((char *)((int *)((char *)rstruc + 0x94c))[f])[strlen((char *)((int *)((char *)rstruc + 0x94c))[f]) - 1] = '\0';
      ((char *)((int *)((char *)rstruc + 0x94c))[f])[strlen((char *)((int *)((char *)rstruc + 0x94c))[f]) + (int)((int *)((char *)rstruc + 0x94c))[f]] = '\0';
      ((char *)((char *)rstruc + 0x9ed))[f] |= 1;
    }

    if (rfh.version >= 5) {
      fread(&((short *)((char *)rstruc + 0x13e4))[0], 2, 1, opty);

      if (((short *)((char *)rstruc + 0x13e4))[0] > 0) {
        /* unresolved external at 0x43d0c */
      }
    }
  }

  memset(((char *)rstruc + 0x13e6), 0, 0x20);

  if (rfh.version >= 7) {
    fread(&((short *)((char *)rstruc + 0x13e6))[0], 2, 16, opty);
  }

  if (rfh.version >= 4) {
    ftell(opty);
    load_lzw(opty, (char *)((int *)rstruc)[2], (char *)((int *)rstruc)[1], (char *)((int *)rstruc)[0]);
    /* unresolved external at 0x43d0c */
  }

  memset(((char *)rstruc + 0x14), 0, 0x20);

  if (rfh.version >= 7) {
    loadcompressed_allegro((char *)((int *)rstruc)[2], (char *)((int *)rstruc)[1], (char *)((int *)rstruc)[0], opty);
    ((int *)rstruc)[2] = (int)malloc(16);
  }

  loadcompressed_allegro((char *)((int *)rstruc)[2], (char *)((int *)rstruc)[1], (char *)((int *)rstruc)[0], opty);
  ((int *)rstruc)[1] = (int)malloc(16);

  loadcompressed_allegro((char *)((int *)rstruc)[2], (char *)((int *)rstruc)[1], (char *)((int *)rstruc)[0], opty);
  ((int *)rstruc)[0] = (int)malloc(16);

  loadcompressed_allegro((char *)((int *)rstruc)[2], (char *)((int *)rstruc)[1], (char *)((int *)rstruc)[0], opty);

  if (rfh.version >= 8) {
    for (f = 0; f < 10; f++) {
      ((char *)((char *)rstruc + 0x936))[f] += 60;
    }
  }
}
