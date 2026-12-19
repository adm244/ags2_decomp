void delay(int milliseconds) {
  int ebx, esi;
  unsigned char buffer[0x34];

  esi = milliseconds;
  if (esi == 0)
    return;

  while (1) {
    ebx = esi;
    if (ebx > 0xfa0)
      ebx = 0xfa0;

    int eax = ebx * 5;
    eax = eax * 5;
    eax = eax * 5;
    eax = eax << 3;

    buffer[0x17] = 0x86;
    unsigned short dx = (unsigned short)(eax >> 0x10);
    unsigned short ax = (unsigned short)eax;

    buffer[0x1c] = (unsigned char)dx;
    buffer[0x1d] = (unsigned char)(dx >> 8);
    buffer[0x20] = (unsigned char)ax;
    buffer[0x21] = (unsigned char)(ax >> 8);

    __dpmi_int(0x15, buffer);

    esi -= ebx;
    if (esi == 0)
      break;
  }
}
