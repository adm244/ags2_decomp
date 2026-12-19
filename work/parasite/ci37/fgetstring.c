void fgetstring(char *dest, int file) {
  int i = -1;
  do {
    i++;
    dest[i] = get_real_file_char(file);
  } while ((get_real_file_end(file) == 0) & (dest[i] != 0));
}
