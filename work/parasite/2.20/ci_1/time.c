long time(long *tloc) {
  int tv[2];
  if (__gettimeofday(tv, 0) < 0) {
    return -1;
  }
  if (tloc != 0) {
    *tloc = tv[0];
  }
  return tv[0];
}
