int check_click_on_object(int xx, int yy, int mood) {
  int aa = 0;
  while (1) {
    if (aa >= *(int *)0xc99d4)
      break;
    if (*(char *)(*(int *)0xd067c + (aa * 12) + 0x18) == 0)
      goto next_object;
    int xxx = *(int *)(*(int *)0xd067c + (aa * 12));
    int yyy = *(int *)(*(int *)0xd067c + (aa * 12) + 4);
    int sprite_num = *(short *)(*(int *)0xd067c + (aa * 12) + 8);
    int sprite_height = *(int *)(0xce5ac + (sprite_num * 4));
    if (!is_pos_in_sprite(xx, yy, xxx, yyy - (sprite_height / *(int *)0xba5c4), sprite_num))
      goto next_object;
    int passon = -1, cdata = -1;
    if (mood == 1)
      passon = 0;
    else if (mood == 2)
      passon = 1;
    else if (mood == 3)
      passon = 2;
    else if (mood == 4) {
      passon = 3;
      cdata = *(int *)(*(int *)0xd0680 + 0x34);
      play.usedinv = cdata;
    }
    if (passon >= 0) {
      *(int *)0xd5604 = 0x11c09;
      *(int *)0xd5608 = aa;
      run_event_block((void *)((aa * 12) + aa * 24 + 0xcd8 + *(int *)0xc99d4), passon, cdata);
    }
    return 1;
  next_object:
    aa++;
  }
  return 0;
}
