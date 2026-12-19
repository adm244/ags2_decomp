int getpixel(int *this_ptr, int x, int y) {
  int vtable_ptr;
  int (*func_ptr)();

  vtable_ptr = *(this_ptr + 0x1c);
  func_ptr = *(vtable_ptr + 0x14);
  return func_ptr(this_ptr, x, y);
}
