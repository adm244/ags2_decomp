int save_lzw(char *arg1, void *arg2, int arg3, int arg4) {
  int var_4;
  int var_8;
  int var_c;
  int var_10;
  int var_14;

  var_4 = aff_file_open(tmp_path_name, "wb");
  aff_file_write(var_4, *(int*)arg2, 4);
  aff_file_write(var_4, *(int*)((char*)arg2 + 4), 4);
  compress_file(var_4, *(int*)((char*)arg2 + 4), *(int*)arg2, *(int*)((char*)arg2 + 0x40));
  aff_file_close(var_4);
  var_8 = aff_file_open(arg1, "r+b");
  aff_file_seek(var_8, arg4, 0);
  var_4 = aff_file_open(tmp_path_name, "rb");
  var_c = aff_file_length(var_4);
  write_file_block(arg3, 0x100, 4, var_8);
  write_file_block(&var_c, 1, 4, var_8);
  var_10 = aff_file_pos(var_8);
  write_file_block(&var_c, 1, 4, var_8);
  write_compressed_data(var_4, var_8);
  var_14 = aff_file_pos(var_8);
  aff_file_seek(var_8, var_10, 0);
  var_c = var_14 - var_10 - 4;
  write_file_block(&var_c, 1, 4, var_8);
  aff_file_close(var_4);
  aff_file_close(var_8);
  delete_file(tmp_path_name);
  return var_14;
}
