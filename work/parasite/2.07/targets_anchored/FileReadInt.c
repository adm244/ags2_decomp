int FileReadInt(FILE *stream) {
  int c = fgetc(stream);
  if (c != 'I') {
    quit("!FileReadInt: File read back in wrong order");
  }
  int result = getw(stream);
  return result;
}
