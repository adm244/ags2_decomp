void clearlist(void *list)
{
  int i = 0;
  while (i < *(int *)((char *)list + 0x24)) {
    free(*(void **)((char *)list + 0x34 + i * 4));
    i++;
  }
  *(int *)((char *)list + 0x24) = 0;
}
