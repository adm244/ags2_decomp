void load_room(char *files, void *rstruc) {
  freemessage(rstruc);

  if (*(void **)((char *)rstruc + 0x3868)) {
    free(*(void **)((char *)rstruc + 0x3868));
    *(void **)((char *)rstruc + 0x3868) = NULL;
  }

  if (*(void **)((char *)rstruc + 0x386c)) {
    free(*(void **)((char *)rstruc + 0x386c));
    *(void **)((char *)rstruc + 0x386c) = NULL;
  }

  int ff;
  for (ff = 1; ff < *(int *)((char *)rstruc + 0x3874); ff++) {
    /* unresolved external at 0x3cc5c */(*(void **)((char *)rstruc + ff * 4 + 0x387c));
    *(void **)((char *)rstruc + ff * 4 + 0x387c) = NULL;
  }

  *(int *)((char *)rstruc + 0x3874) = 1;
  *(int *)((char *)rstruc + 0x3878) = 5;
  memset(((char *)rstruc + 0x373c), 0, 0x12c);

  FILE *opty = clibfopen(files, "rb");
  if (!opty)
    quit("Load_room: File not found");

  room_file_header rfh;
  fread(&rfh, sizeof(rfh), 1, opty);
  *(short *)((char *)rstruc + 0xa3c) = rfh.version;

  if ((rfh.version < 2) | (rfh.version > *(short *)((char *)rstruc + 0xa3e)))
    quit("Load_room: Bad packed file. Either the file requires a newer version of\nthis program or the file is corrupt.\n");

  if (rfh.version < 6) {
    if (rfh.version >= 5)
      fseek(opty, 1 + 4, 1);
    load_main_block(rstruc, files, opty, rfh);
  } else {
    int thisblock = 0;
    long bloklen;

    while (thisblock != BLOCKTYPE_EOF) {
      thisblock = fgetc(opty);
      if (thisblock == BLOCKTYPE_EOF)
        break;

      fread(&bloklen, 4, 1, opty);
      bloklen += ftell(opty);

      if (thisblock == BLOCKTYPE_MAIN)
        load_main_block(rstruc, files, opty, rfh);
      else if (thisblock == BLOCKTYPE_SCRIPT) {
        long lee;
        fread(&lee, 4, 1, opty);
        *(char **)((char *)rstruc + 0x3868) = (char *)malloc(lee + 5);
        fread(*(char **)((char *)rstruc + 0x3868), lee, 1, opty);
        *(*(char **)((char *)rstruc + 0x3868) + lee) = 0;

        int hh;
        for (hh = 0; hh < lee; hh++)
          *(*(char **)((char *)rstruc + 0x3868) + hh) += passwencstring[hh % 11];
      } else if (thisblock == BLOCKTYPE_COMPSCRIPT2) {
        int hh;
        fread(&hh, 4, 1, opty);
        *(void **)((char *)rstruc + 0x386c) = malloc(hh + 5);
        fread(*(void **)((char *)rstruc + 0x386c), hh, 1, opty);
      } else if (thisblock == BLOCKTYPE_COMPSCRIPT)
        quit("Load_room: old room format. Please upgrade the room.");
      else if (thisblock == BLOCKTYPE_OBJECTNAMES) {
        if (fgetc(opty) != *(short *)((char *)rstruc + 0x8ce))
          quit("Load_room: inconsistent blocks for object names");

        fread((char *)rstruc + 0x373c, MAXOBJNAMELEN, *(short *)((char *)rstruc + 0x8ce), opty);
      } else {
        fseek(opty, bloklen - ftell(opty), 1);
      }
    }
  }

  fclose(opty);
}
