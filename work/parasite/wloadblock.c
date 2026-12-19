int wloadblock(char *filename) {
  void *ptr;
  short block_type;
  short block_size;
  int i;

  ptr = (void *)engine_load_file(filename, "rb");
  if (ptr == NULL) {
    return 0;
  }
  block_type = get_16bit(ptr);
  block_size = get_16bit(ptr);
  
  global_cache = my_alloc(block_type, block_size);
  
  i = 0;
  while (i < block_size) {
    cache_items_lock(global_cache[i + 16], block_type, 1, ptr);
    i++;
  }
  
  close_file(ptr);
  return (int)global_cache;
}
