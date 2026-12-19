void GetLocationName(int x, int y, char *buffer) {
  int index;
  int obj_x, obj_y;
  int pixel_color;

  // Check if game is running
  if (play.usedmode < 0)
    return;

  // Adjust coordinates based on some global state
  x += (play.globalscriptvars[0] / 100);
  y += (play.globalscriptvars[1] / 100);

  // Check if coordinates are within screen bounds
  if ((x < 0) | (x >= 320) | (y < 0) | (y >= 200)) {
    *buffer = 0;
    return;
  }

  // Call unresolved function, result in eax
  __asm__("push %0; call 0x1d0ac" : : "r"(&play.globalscriptvars[0]) : "eax");
  index = eax;

  if (index < 0)
    goto end;

  // Calculate object coordinates
  obj_x = play.globalscriptvars[0] - (game.options[index * 4 + 0] * 100);
  obj_y = play.globalscriptvars[1] - (game.options[index * 4 + 1] * 100);

  // Check if point is within object bounds
  if ((x < obj_x) | (x >= obj_x + game.options[index * 4 + 2] * 100) |
      (y < obj_y) | (y >= obj_y + (game.options[index * 4 + 3] >> 16)))
    goto end;

  // Check object type
  if ((game.options[index * 4 + 3] & 0xFFFF) == 3) {
    if (offset_over_inv() >= 0) {
      sprintf(buffer, "%s%d", (char *)0xc6394 + (eax * 16), index);
      return;
    }
  }

end:
  *buffer = 0;

  // Search for matching walk-behind area
  for (index = 0; index < game.options[4]; index++) {
    if (game.options[index * 8 + 16] == 0)
      continue;

    obj_x = (game.options[index * 8 + 0] * 100) + play.globalscriptvars[0];
    obj_y = ((game.options[index * 8 + 1] << 16) >> 16) * 100 + 
            play.globalscriptvars[1];

    if (unresolved@0x11a78(x, y, obj_x, obj_y, game.options[index * 8 + 4])) {
      if (game.options[0x373c + (index * 16)] == 0) {
        sprintf(buffer, "OBJECT %d", index);
      } else {
        __asm__("push %0; call 0xa363c" : : "r"(buffer) : );
      }
      return;
    }
  }

  // Check for matching background pixel
  pixel_color = getpixel(x, y, 0xba5d4);
  if (pixel_color > 0) {
    __asm__("push %0; call 0xa363c" : : "r"(buffer) : );
  }
}
