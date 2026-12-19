void freeall(void* arg1) {
  void** ptr = (void**)arg1;
  if (ptr[1] != 0)
    free(ptr[1]);
  if (ptr[3] != 0)
    free(ptr[3]);
  if (ptr[0] != 0)
    free(ptr[0]);
  if (ptr[2] != 0)
    free(ptr[2]);
  if (ptr[4] != 0) {
    free(ptr[4]);
  }
  free_script(ptr);
}
