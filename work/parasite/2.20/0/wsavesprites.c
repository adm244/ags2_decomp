void wsavesprites(int *param_1, int param_2, int *param_3, int param_4, int param_5) {
  int file_handle;
  unsigned short sprite_count = 4;
  unsigned short sprite_index;
  int string_address = 0x1c65;
  int i, j;

  file_handle = /* unresolved external at 0x2d2f4 */("wb", param_1);
  /* unresolved external at 0x94754 */(file_handle, 1, 2, &sprite_count);
  /* unresolved external at 0x94754 */(file_handle, 1, 0xd, &string_address);

  i = 0;
  while (i <= 0xff) {
    /* unresolved external at 0x94754 */(file_handle, 1, 3, param_3 + i * 4);
    i++;
  }

  sprite_index = param_4;
  while (sprite_index < param_5) {
    if (param_3[sprite_index * 4] != 0) {
      break;
    }
    sprite_index++;
  }
  sprite_count = (unsigned short)sprite_index;
  /* unresolved external at 0x94754 */(file_handle, 1, 2, &sprite_count);

  i = param_4;
  if (i < sprite_index) {
    do {
      if (param_3[i * 4] == 0) {
        sprite_count = 0;
        /* unresolved external at 0x94754 */(file_handle, 1, 2, &sprite_count);
      } else {
        unsigned short flag = 1;
        if (param_5 != 0) {
          flag = 2;
          if ((param_5[i] & 2) == 0) {
            flag = 1;
          }
        }
        /* unresolved external at 0x94754 */(file_handle, 1, 2, &flag);
        sprite_count = *(unsigned short *)(param_3[i * 4]);
        /* unresolved external at 0x94754 */(file_handle, 1, 2, &sprite_count);
        sprite_count = *(unsigned short *)((int)(param_3[i * 4]) + 4);
        /* unresolved external at 0x94754 */(file_handle, 1, 2, &sprite_count);
        /* unresolved external at 0x94754 */(file_handle, 1, 4, 
                           (int *)(param_3[i * 4]) + 4, 
                           (int)(flag * *(int *)(param_3[i * 4])));
      }
      i++;
    } while (i < sprite_index);
  }
}
