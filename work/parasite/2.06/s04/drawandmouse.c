void drawandmouse(int *ebx) {
  int esi, edi, eax, edx;

  push(0x2);
  domouse();
  add_esp(4);

  esi = *(ebx + 0x20);
  esi += 8;
  eax = (short)*(esi);
  edx = eax + (*ebx * 1);
  push(edx);

  edi = *(esi + 4);
  call(edi);
  add_esp(4);

  push(0x1);
  domouse();
  add_esp(4);
}
