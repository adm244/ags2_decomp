void cprintf(const char *format, ...)
{
  char buffer[2048];
  int result;
  va_list args;

  va_start(args, format);
  result = vsprintf(buffer, format, args);
  va_end(args);

  cputs(buffer);
}
