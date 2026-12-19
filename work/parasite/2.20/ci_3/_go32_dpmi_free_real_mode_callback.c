void _go32_dpmi_free_real_mode_callback(void *callback) {
  void *ebx = callback;
  void *eax = *(void **)((char *)callback + 0);
  eax = *(void **)((char *)eax + 0x12);
  void *edx = (char *)eax - 4;
  if (!(*(char *)((char *)eax - 4) & 0x1)) {
    free(edx);
  }
  free(*(void **)callback);
  __dpmi_free_real_mode_callback((void *)((char *)callback + 0xa));
}
