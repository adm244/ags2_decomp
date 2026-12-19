void xfree(void *ptr) {
  if (ptr != 0) {
    free(ptr);
  }
}
