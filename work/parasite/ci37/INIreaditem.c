char* INIreaditem(char* arg_8, char* arg_c, int arg_10, int arg_14) {
  int edx;
  int eax;
  int ecx;
  int ebx;
  int var_1c;
  int var_18;
  int var_14;
  int var_10;
  int var_c;
  int var_8;
  int var_4;

  *(int*)0xc24cc = 0;
  var_4 = (int)ffile_open("C:\\TC\\CHRISJ.INI", "rb");
  if (var_4 == 0) {
    INIerror(3);
  }
  ffile_seek(var_4, arg_14, 0);
  eax = ffile_length(var_4);
  *(int*)0xc24c8 = eax - arg_14;
  ffile_get_line(arg_8);
  var_c = 0;
  var_14 = (int)Malloc(180);
  if (var_14 == 0) {
    INIerror(7);
  }
  var_8 = 1;
  for (;;) {
    var_c = ffile_get_char(var_4);
    if ((var_c == 0x5b) & (var_8 != 0)) {
      break;
    }
    if ((var_c == 10) | (var_c == 13)) {
      var_8 = 1;
    } else {
      var_8 = 0;
    }
    if (ffile_eof(var_4)) {
      break;
    }
  }
  if (var_c != 0x5b) {
    if (arg_10 == 1) {
      INIerror(0);
    }
    ffile_close(var_4);
    return 0;
  }
  var_10 = 0;
  for (;;) {
    var_10++;
    *(char*)(var_14 + var_10 - 1) = (char)ffile_get_char(var_4);
    if (*(char*)(var_14 + var_10 - 1) == 0x5d) {
      break;
    }
    if (*(char*)(var_14 + var_10 - 1) == 13) {
      INIerror(1);
    }
  }
  *(char*)(var_14 + var_10) = 0;
  ffile_get_line(var_14);
  if (stricmp(arg_8, var_14) != 0) {
    for (;;) {
      var_10 = 0;
      while (var_10 <= 60) {
        *(char*)(var_14 + var_10) = 0;
        var_10++;
      }
      var_18 = (int)Malloc(160);
      ffile_get_char(var_4);
      ffile_get_char(var_4);
      if (var_18 == 0) {
        INIerror(7);
      }
      for (;;) {
        var_c = ffile_get_char(var_4);
        if (var_c == 0x5b) {
          free((void*)var_14);
          free((void*)var_18);
          ffile_close(var_4);
          return 0;
        }
        var_10 = 1;
        if (var_c == 13) {
          ffile_get_char(var_4);
        } else if (var_c != 0x3b) {
          if (ffile_eof(var_4)) {
            free((void*)var_18);
            ffile_close(var_4);
            return 0;
          }
          *(char*)var_14 = (char)var_c;
          *(char*)(var_14 + var_10) = (char)ffile_get_char(var_4);
          if (*(char*)(var_14 + var_10) != 0x3b) {
            while (*(char*)(var_14 + var_10) != 13) {
              if (ffile_eof(var_4)) {
                free((void*)var_18);
                ffile_close(var_4);
                return 0;
              }
              var_10++;
              *(char*)(var_14 + var_10) = (char)ffile_get_char(var_4);
            }
          }
          *(char*)(var_14 + var_10) = 0;
          var_1c = var_10 - 1;
          while (var_1c > 0) {
            if (*(char*)(var_14 + var_1c) == 32) {
              *(char*)(var_14 + var_1c) = 0;
              break;
            }
            var_1c--;
          }
          if (stricmp(var_14, arg_c) != 0) {
            if (ffile_get_char(var_4) != 32) {
              ffile_seek(var_4, -1, 1);
              *(int*)0xc24cc--;
            }
            var_10 = 0;
            while ((*(char*)(var_18 + var_10) = (char)ffile_get_char(var_4)) != 13) {
              var_10++;
              if (ffile_eof(var_4)) {
                INIerror(3);
              }
            }
            *(char*)(var_18 + var_10) = 0;
            ffile_close(var_4);
            return (char*)var_18;
          } else {
            while (ffile_get_char(var_4) != 13) {
              if (ffile_eof(var_4)) {
                INIerror(2);
              }
            }
            ffile_get_char(var_4);
          }
        } else {
          while (ffile_get_char(var_4) != 10) {
            if (ffile_eof(var_4)) {
              INIerror(3);
            }
          }
        }
      }
    }
  }
}
