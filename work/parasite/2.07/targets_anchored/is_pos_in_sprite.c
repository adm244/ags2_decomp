int is_pos_in_sprite(int xx, int yy, int arx, int ary, int pic) {
  int index;

  // Calculate sprite width and height adjustments
  index = pic - 1;
  if ((index < 0) | (index >= 100)) {
    push 0x12c2c; call 0xd4ac; // quit("Invalid sprite index");
  }
  int width_adj = spritewidth[index] / sxmult - 1;
  int height_adj = spriteheight[index] / symult - 1;

  // Check if position is within sprite bounding box
  push width_adj;
  push height_adj;
  push ary;
  push arx;
  push yy;
  push xx;
  call 0x11a78; // isposinbox
  add esp, 0x18;
  mov ebx, eax; // Result of isposinbox
  cmp ebx, 0x0;
  jne check_pixel_perfect;
  xor eax, eax;
  jmp done;

check_pixel_perfect:
  cmp pic, 0x0;
  je pixel_perfect_check;
  jmp return_true;

pixel_perfect_check:
  cmp game.options[OPT_PIXPERFECT], 0x0;
  jne check_pixel;
  jmp return_true;

check_pixel:
  // Calculate pixel coordinates relative to sprite
  imul eax, (xx - arx), sxmult;
  push eax;
  imul edx, (yy - ary), symult;
  push edx;
  mov ecx, images[pic];
  push ecx;
  call 0x1de18; // getpixel
  add esp, 0xc;
  mov ebx, eax; // Result of getpixel
  cmp ebx, 0x0;
  jne return_true;
  xor eax, eax;
  jmp done;

return_true:
  mov eax, 0xffffffff;

done:
  leave
  ret
}
