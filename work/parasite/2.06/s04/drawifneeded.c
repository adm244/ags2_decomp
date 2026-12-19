void drawifneeded(void *obj) {
  void *vtable;
  int (*draw_func)(void *);

  if (*(int *)((char *)obj + 0x18) != *(int *)0xc24e8) {
    goto exit;
  }

  if (*(char *)((char *)obj + 0x1e) == 0) {
    goto exit;
  }

  *(char *)((char *)obj + 0x1e) = 0;
  vtable = *(void **)((char *)obj + 0x20);
  draw_func = (int (*)(void *))*(int *)((char *)vtable + 8);
  draw_func(obj);

exit:
  return;
}
