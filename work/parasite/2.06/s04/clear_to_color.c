void clear_to_color(void *obj, int color)
{
  void *v = *(void **)((char *)obj + 0x1c);
  void (*func)(void *, int) = *(void (**)(void *, int))((char *)v + 0x78);
  func(obj, color);
}
