int putw(int value, FILE *stream) {
  char buffer[4];
  int i;

  for (i = 3; i >= 0; --i) {
    buffer[i] = (value & 0xFF);
    value >>= 8;
  }

  for (i = 0; i < 4; ++i) {
    fputc(buffer[i], stream);
  }

  return (stream->flags >> 7) & 1;
}
