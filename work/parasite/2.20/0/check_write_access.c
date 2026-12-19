int check_write_access() {
  struct diskfree_t df;
  unsigned long freebytes = 0;
  
  if (!_dos_getdiskfree(0, &df)) {
    freebytes = (unsigned long)df.avail_clusters *
                (unsigned long)df.bytes_per_sector *
                (unsigned long)df.sectors_per_cluster;
  }
  
  if (freebytes < 200000)
    return 0;
  
  FILE *fp = fopen("~tmptest.tmp", "wb");
  if (fp == NULL)
    return 0;
  
  fwrite("just to test the drive free space", 30, 1, fp);
  fclose(fp);
  
  if (remove("~tmptest.tmp"))
    return 0;
  
  return 1;
}

// Note: The following functions are unresolved and cannot be named.
// They are represented as comments in the code above.
// unresolved@0x96594 -> _dos_getdiskfree
// unresolved@0x94cbc -> fopen
// unresolved@0x94754 -> fwrite
// unresolved@0x945a8 -> fclose
// unresolved@0x94f14 -> remove
