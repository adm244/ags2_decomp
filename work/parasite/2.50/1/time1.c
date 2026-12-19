int time1(int *param_1, int param_2, int param_3) {
  int local_18;
  int local_14;
  int local_10;
  int local_c;
  int local_8;
  int local_4;

  local_4 = *param_1;
  if (play.gscript_timer <= 1) {
    play.gscript_timer = 1;
  }
  local_14 = 0;
  if (time2(param_1, param_2, param_3, &local_4) != 0) {
    return -1;
  }
  if ((play.gscript_timer < 0) | (play.gscript_timer > local_14)) {
    return -1;
  }
  if (param_3 == 0x12d32c) {
    local_14 = 0x2208b4;
  } else {
    local_14 = 0x221264;
  }
  local_8 = 0;
  while (local_8 < *(int *)(local_14 + 8)) {
    local_c = 0;
    while (local_c < *(int *)(local_14 + 8)) {
      if (*(int *)(local_c + local_14 + 0x750) == play.gscript_timer) {
        local_18 = 0;
        while (local_18 < *(int *)(local_14 + 8)) {
          int local_10 = local_c;
          int ebx = 0;
          while (1) {
            if (*(int *)(ebx + local_14 + 0x750) != play.gscript_timer) {
              *param_1 += *(int *)(ebx + local_14 + 0x74c) - *(int *)(local_10 + local_14 + 0x74c);
              if (play.gscript_timer == 0) {
                play.gscript_timer = 1;
              }
              if (time2(param_1, param_2, param_3, &local_4) != 0) {
                return -1;
              }
              *param_1 -= *(int *)(ebx + local_14 + 0x74c) - *(int *)(local_10 + local_14 + 0x74c);
              if (play.gscript_timer == 0) {
                play.gscript_timer = 1;
              }
            }
            ebx += 16;
            local_18++;
            if (!(local_18 < *(int *)(local_14 + 8)))
              break;
          }
          local_c += 16;
        }
      }
    }
    local_8++;
  }
  return -1;
}
