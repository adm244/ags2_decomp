void freemessage(void *ptr) {
  int i = 0;
  while (i < *((short*)(((char*)ptr) + 2256))) {
    if (*((int*)(((char*)ptr) + i * 4 + 2380)) != 0) {
      free(*((void**)(((char*)ptr) + i * 4 + 2380)));
    }
    i++;
  }
}
