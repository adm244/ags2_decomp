int processmessage(int *param_1, int param_2, char *param_3) {
  int index, result, temp, *ptr;
  char temp_char;

  index = *param_1;
  ptr = param_1 + 1;

  if (index == 1) {
    additem(ptr, param_3);
    result = 0;
  } else if (index == 2) {
    clearlist(ptr);
    result = 0;
  } else if (index == 3) {
    result = *(ptr + 12);
  } else if (index == 4) {
    strcpy(*(char **)(ptr + 13), param_3);
    result = 0;
  } else if (index == 5) {
    if (*(ptr + 9) <= param_2) {
      free(*(char **)(param_2 * 4 + (int)ptr + 13));
    }
    temp = strlen(param_3);
    *(char **)(param_2 * 4 + (int)ptr + 13) = (char *)malloc(temp + 2);
    strcpy(*(char **)(param_2 * 4 + (int)ptr + 13), param_3);
    result = 0;
  } else if (index == 0x5b) {
    temp_char = (param_2 == 0x17c);
    if ((temp_char & ((*(ptr + 9) - 1 == *(ptr + 12)) | temp_char)) != 0) {
      *(ptr + 12) += 1;
    }
    temp_char = (param_2 == 0x174);
    if ((temp_char & (*(ptr + 12) > 0)) != 0) {
      *(ptr + 12) -= 1;
    }
    if (param_2 == 0x175) {
      *(ptr + 12) = (*(ptr + 12) + 1) - *(ptr + 11);
    }
    if (param_2 == 0x17d) {
      *(ptr + 12) = *(ptr + 11) + (*(ptr + 12) - 1);
    }
    if (((*(ptr + 12) >> 31) & (*(ptr + 9) > 0)) != 0) {
      *(ptr + 12) = 0;
    }
    if (*(ptr + 12) >= *(ptr + 9)) {
      *(ptr + 12) = *(ptr + 9) - 1;
    }
    if (((*(ptr + 12) >> 31) & (*(ptr + 10) > *(ptr + 12))) != 0) {
      *(ptr + 10) = *(ptr + 12);
    }
    if (*(ptr + 10) + *(ptr + 11) > *(ptr + 12)) {
      *(ptr + 10) = *(ptr + 12) - *(ptr + 11);
    }
    drawandmouse(ptr);
    *(int *)0xced04 = 3;
    result = 0;
  } else {
    result = -1;
  }

  return result;
}
