int time(int *seconds) {
  struct timeval tv;
  int result;

  __gettimeofday(&tv, 0);
  if (tv.tv_sec < 0) {
    result = -1;
  } else {
    if (seconds != 0) {
      *seconds = tv.tv_sec;
    }
    result = tv.tv_sec;
  }
  return result;
}
