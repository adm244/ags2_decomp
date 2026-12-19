int cd_installed() {
  int result;
  unsigned short temp;

  if (*(unsigned char *)0x118518 < 0x63) {
    result = 0;
    goto exit;
  }

  *(unsigned short *)0xcf7bc = 0x1500;
  __dpmi_int(0x2f, (unsigned int *)0xcf7a0);

  if (*(unsigned short *)0xcf7bc != 0x15ff) {
    result = 0;
    goto exit;
  }

  temp = *(unsigned short *)0xcf7b0;
  *(unsigned short *)0xcf770 = temp;
  result = temp;

exit:
  return result;
}
