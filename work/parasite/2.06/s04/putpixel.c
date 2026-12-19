void putpixel(int *this_ptr, int color, int x, int y) {
  int vtable_offset;
  void (*vtable_func)();

  vtable_offset = *(int *)(this_ptr + 0x1c);
  vtable_func = *(void (**)())(vtable_offset + 0x18);
  int local_var = *(int *)(vtable_offset + 0x18);
  (vtable_func)(this_ptr, color, x, y);
}
