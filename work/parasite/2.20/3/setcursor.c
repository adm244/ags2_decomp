void setcursor(int cursor_id)
{
  char success = 1;
  unsigned short cursor_value = (unsigned short)cursor_id;
  
  __dpmi_int(0x10, &cursor_value, &success);
}
