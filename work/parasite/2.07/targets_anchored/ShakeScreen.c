void ShakeScreen(int offset) {
  int original_value, block_handle;

  original_value = *(int*)0xc9b14;
  offset *= *(int*)0xba5c4;
  *(int*)0xc9b14 = *(int*)0xdafa4;

  block_handle = wnewblock(play.bg_frame - 1, play.bg_frame - 1, 0, 0);

  for (int i = 0; i <= 0x27; ++i) {
    delay(0x32);
    if ((i & 1) == 0) {
      wputblock(block_handle, 0, 0, 0);
    } else {
      wputblock(block_handle, offset, 0, 0);
    }
  }

  wputblock(block_handle, 0, 0, 0);
  /* unresolved external at 0x3cc5c */
  (*(void (**)(int))0x3cc5c)(block_handle);

  *(int*)0xc9b14 = original_value;
}
