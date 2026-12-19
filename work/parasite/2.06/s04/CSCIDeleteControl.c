void CSCIDeleteControl(int haa)
{
  int index;
  void *ptr;

  index = haa;
  ptr = *(void **)(0xcede0 + (index << 2));
  xfree(ptr);
  *(void **)(0xcede0 + (index << 2)) = 0;
}
