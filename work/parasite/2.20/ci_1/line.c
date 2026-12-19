int line(int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7) {
  int (*fn)(int, int, int, int, int, int);
  fn = *(int**)(*(int*)(arg1 + 28) + 36);
  return fn(arg1, arg2, arg3, arg4, arg5, arg6);
}
