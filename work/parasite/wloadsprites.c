int wloadsprites(void *arg1, const char *arg2, void *arg3, int arg4, int arg5) {
  int var_30;
  int var_2C;
  int var_28;
  int var_24;
  int var_20 = 0;
  int var_1C;
  int var_8;
  int var_4;

  var_4 = engine_open_file_accessor(arg2, "rb");
  if (var_4 == 0) {
    return -1;
  }
  var_8 = engine_read_int16(var_4);
  engine_read_all(var_4, &var_1C, 13, 1);
  for (var_24 = 0; var_24 <= 255; var_24++) {
    engine_read_all(var_4, (char*)arg1 + var_24 * 4, 3, 1);
  }
  if (var_8 > 4) {
    return -1;
  }
  if (var_8 == 4) {
    var_20 = engine_read_int16(var_4);
  } else {
    var_20 = 200;
  }
  for (var_24 = arg4; var_24 <= arg5; var_24++) {
    *((int*)arg3 + var_24) = 0;
  }
  for (var_24 = 0; var_24 <= var_20; var_24++) {
    if (engine_read_int16(var_4) == 0) {
      *((int*)arg3 + var_24) = 0;
      if (engine_test_EOF(var_4) != 0) {
        break;
      }
    } else {
      if (engine_test_EOF(var_4) != 0) {
        break;
      }
      if (arg5 < var_24) {
        break;
      }
      var_28 = engine_read_int16(var_4);
      var_2C = engine_read_int16(var_4);
      if (arg4 > var_24) {
        engine_skip_bytes(var_4, var_28 * var_2C, 1);
      } else {
        *((int*)arg3 + var_24) = create_allegro_bitmap(var_28, var_2C);
        if (*((int*)arg3 + var_24) == 0) {
          engine_close_file(var_4);
          return -1;
        }
        for (var_30 = 0; var_30 < var_2C; var_30++) {
          engine_read_all(var_4, *(int**)((char*)arg3 + var_24 * 4) + var_30 * 4 + 64, var_28, 1);
        }
      }
    }
  }
  engine_close_file(var_4);
  return 0;
}
