void show_call_frame() {
  int v1;
  int ebx;
  int esi;
  int edi = 0;

  v1 = *(int *)0x12786c;
  int* eax = (int*)0x93f64;
  ebx = eax[0x18 / 4];

  _write(0x2, (char*)0x979c7, 0x20);
  itox(*(int *)(*(int**)0x93f64 + 0x20 / 4), 8);

  while (1) {
    if (v1 <= ebx)
      break;
    esi = *(int*)ebx;
    if (!esi)
      break;
    ebx = *(int*)(ebx + 4);
    _write(0x2, (char*)0x979e8, 6);
    itox(ebx, 8);
    ebx = esi;
    edi++;
    if (edi == 10)
      break;
    if (*(int*)(*(int**)0x93f64 + 0x1c / 4) <= ebx)
      break;
    if (ebx >= 0x13a2b0)
      continue;
  }

  _write(0x2, (char*)0x979ef, 2);
}
