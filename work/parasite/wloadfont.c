int wloadfont(char *filename) {
  void *font_file = 0;
  char buf[16];
  void *v1;

  font_file = (void *)ci_fopen(filename, "rb");
  if (font_file == 0) {
    return 0;
  }
  
  bread(buf, 15, 1, font_file);
  if (check_font_header(buf, alfont_get_version()) != 0) {
    ci_fclose(font_file);
    return 0;
  }
  
  v1 = (void *)alfont_load_font_from_file(font_file);
  font_file = (void *)alfont_get_font_data(v1);
  font_file = (void *)alfont_get_font_info((void *)((char *)font_file + 40));
  font_loaded_data = (int)font_file;
  ci_fclose(font_file);
  
  font_file = (void *)ci_fopen(filename, "rb");
  alfont_load_font_from_file_2((void *)font_loaded_data, 1, font_file, (void *)font_data_struct);
  ci_fclose(font_file);
  
  return font_loaded_data;
}
