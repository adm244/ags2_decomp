int get_screenattrib()
{
  char buffer[0x34];
  char result;

  buffer[0x17] = 0x8;
  buffer[0x23] = 0x0;

  __dpmi_int(0x10, buffer);

  result = buffer[0x17] & 0x7f;

  return result;
}
