void getdate(struct tm *date) {
  char buffer[0x34];
  buffer[0x17] = 0x2a;
  __dpmi_int(0x21, buffer);
  date->tm_year = ((buffer[0x1c] << 8) | buffer[0x1d]) - 1900;
  date->tm_mon = buffer[0x1f] - 1;
  date->tm_mday = buffer[0x20];
}
