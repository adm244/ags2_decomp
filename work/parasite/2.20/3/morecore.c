void morecore(int size) {
  int new_size, block_count, i, *prev_block, *current_block;

  new_size = size + 3;
  block_count = 1;
  while (new_size >>= 1)
    block_count <<= 1;

  if (block_count <= 0)
    return;

  int max_size = *(int *)0x124d9c;
  if (block_count >= max_size) {
    block_count = max_size + block_count;
    block_count = 1; // Simplified from the original logic
  }

  current_block = (int *)/* unresolved external at 0x13b8 */;
  if (current_block == (int *)-1)
    return;

  *(int *)(size * 4 + 0x124d24) = (int)current_block;

  for (i = 1; i < block_count; i++) {
    prev_block = current_block;
    current_block = (int *)((char *)current_block + (char *)prev_block);
    *prev_block = (int)current_block;
  }
  *current_block = 0;
}
