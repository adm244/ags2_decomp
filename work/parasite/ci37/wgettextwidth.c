int wgettextwidth(char const* arg1, int arg2) {
  int var_8 = 0;
  int var_c = 0;
  while (var_c < _get_allegro_font_height(arg1)) {
    int var_4 = arg2 + 15;
    var_4 = arg2 + *(short*)var_4;
    {
      int edx = (unsigned char)arg1[var_c];
      var_4 = arg2 + *(short*)(var_4 + edx * 2);
    }
    var_8 += *(short*)var_4;
    var_c++;
  }
  return var_8 * font_scaling;
}
