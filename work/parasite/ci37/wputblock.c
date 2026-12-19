void wputblock(int x, int y, void *block, int trans) {
  if (trans != 0) {
    wputblock_trans(*(void **)(0xc247c), block, y, x);
  } else {
    wputblock_notrans(block, *(void **)(0xc247c), 0, 0, x, y, *(int *)((char *)block), *(int *)((char *)block + 4));
  }
}
