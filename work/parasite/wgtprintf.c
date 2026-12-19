int wgtprintf(int a1, int a2, int a3, int a4, ...) {
  char v5[2000];
  va_list va;

  __builtin_va_start(va, a4);
  __builtin_vsprintf(v5, a4, va);
  return wgtprintf_helper(a1, a2, a3, v5);
}
