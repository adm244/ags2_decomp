void draw(void *ebx) {
  // Push 0 onto the stack and call wtextcolor
  wtextcolor(0);

  // Set ds:0xc2470 to 0x7
  ((char *)0xc2470)[0] = 0x7;

  // Prepare arguments for rectfill
  rectfill(
    ((int *)0xc247c)[0],
    *(int *)ebx,
    *(int *)ebx + *(int *)(ebx + 4),
    *(int *)ebx + *(int *)(ebx + 8),
    *(int *)(ebx + 4) + *(int *)(ebx + 0xc)
  );

  // Check if *(int *)(ebx + 0x10) is 0
  if (*(int *)(ebx + 0x10) == 0) {
    ((char *)0xc2470)[0] = ((char *)0xcecf8)[0];
  } else {
    ((char *)0xc2470)[0] = ((char *)0xcecfc)[0];
  }

  // Call unresolved external at 0x413c0
  /* unresolved external at 0x413c0 */
  ((void (*)(int, int, int, int, int, int))0x413c0)(
    ((int *)0xc247c)[0],
    *(int *)ebx,
    *(int *)ebx + *(int *)(ebx + 4),
    *(int *)ebx + *(int *)(ebx + 8),
    *(int *)(ebx + 4) + *(int *)(ebx + 0xc)
  );

  // Check if *(int *)(ebx + 0x10) is 0 again
  if (*(int *)(ebx + 0x10) == 0) {
    ((char *)0xc2470)[0] = ((char *)0xcecfc)[0];
  } else {
    ((char *)0xc2470)[0] = ((char *)0xcecf8)[0];
  }

  // Draw lines using the line function
  line(
    ((int *)0xc247c)[0],
    *(int *)ebx,
    *(int *)ebx + *(int *)(ebx + 8) - 1,
    *(int *)(ebx + 4),
    *(int *)ebx
  );
  line(
    ((int *)0xc247c)[0],
    *(int *)ebx,
    *(int *)(ebx + 4),
    *(int *)ebx + *(int *)(ebx + 0xc) - 1,
    *(int *)ebx
  );

  // Calculate text width and position
  int text_width = wgettextwidth(((char *)(ebx + 0x24)), ((char *)0xc4d20));
  int text_x = (*(int *)(ebx + 8) - text_width) / 2 + *(int *)ebx;

  // Draw text using wouttextxy
  wouttextxy(text_x, *(int *)(ebx + 4) + 2, ((char *)(ebx + 0x24)));

  // Check if bit 8 of *(int *)(ebx + 0x14) is set
  if (*(int *)(ebx + 0x14) & 0x100) {
    ((char *)0xc2470)[0] = 0x0;
  } else {
    ((char *)0xc2470)[0] = ((char *)0xcecf4)[0];
  }

  // Call unresolved external at 0x413c0 again
  /* unresolved external at 0x413c0 */
  ((void (*)(int, int, int, int, int, int))0x413c0)(
    ((int *)0xc247c)[0],
    *(int *)ebx - 1,
    *(int *)ebx + *(int *)(ebx + 8) + 1,
    *(int *)(ebx + 4) - 1,
    *(int *)ebx + *(int *)(ebx + 0xc) + 1
  );
}
