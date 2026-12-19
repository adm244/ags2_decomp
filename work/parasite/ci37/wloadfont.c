int wloadfont(char* filename) {
  void* fi = 0;
  char dummy;
  void* v1;

  fi = (void*)ffile_open(filename, "rb");
  if (fi == 0) {
    return 0;
  }
  dummy = 0;
  ffile_read(&dummy, 15, 1, fi);
  if (check_file_rest_pos(fi, font_file_sig) != 0) {
    ffile_close(fi);
    return 0;
  }
  v1 = (void*)font_data_alloc(ffile_get_length(fi));
  font_block = v1;
  font_block_offset_40((int)font_block + 40);
  ffile_close(fi);
  fi = (void*)ffile_open(filename, "rb");
  ffile_read(font_block, 1, (int)font_block_offset_40, fi);
  ffile_close(fi);
  return (int)font_block_offset_40;
}
