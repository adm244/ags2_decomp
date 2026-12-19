int wloadsprites(int arg1, char *arg2, int *arg3, int arg4, int arg5) {
  int var_4;
  int var_8;
  int var_1c;
  int var_20;
  int var_24;
  int var_28;
  int var_2c;
  int var_30;

  var_20 = 0;
  var_4 = engine_load_plugin_data(arg2, 'rb');
  if (var_4 == 0) {
    return -1;
  }
  var_8 = (int)(short)engine_read_int(var_4);
  engine_read_data(&var_1c, 13, 1, var_4);
  for (var_24 = 0; var_24 <= 255; var_24++) {
    engine_read_data(arg1 + var_24 * 4, 3, 1, var_4);
  }
  if (var_8 > 4) {
    return -1;
  }
  if (var_8 == 4) {
    var_20 = (int)(short)engine_read_int(var_4);
  }
  else {
    var_20 = 200;
  }
  for (var_24 = arg4; var_24 <= arg5; var_24++) {
    arg3[var_24] = 0;
  }
  for (var_24 = 0; var_24 <= var_20; var_24++) {
    if ((short)engine_read_int(var_4) == 0) {
      arg3[var_24] = 0;
      if (engine_check_mouse_moved(var_4) != 0) {
        break;
      }
    }
    else {
      if (engine_check_mouse_moved(var_4) != 0) {
        break;
      }
      if (arg5 < var_24) {
        break;
      }
      var_28 = (int)(short)engine_read_int(var_4);
      var_2c = (int)(short)engine_read_int(var_4);
      if (arg4 > var_24) {
        engine_skip_data(var_4, var_28 * var_2c, 1);
      }
      else {
        arg3[var_24] = create_new_bitmap(var_28, var_2c);
        if (arg3[var_24] == 0) {
          engine_close_file(var_4);
          return -1;
        }
        for (var_30 = 0; var_30 < var_2c; var_30++) {
          engine_read_data(*(int*)(arg3[var_24] + var_30 * 4 + 64), var_28, 1, var_4);
        }
      }
    }
  }
  engine_close_file(var_4);
  return 0;
}
