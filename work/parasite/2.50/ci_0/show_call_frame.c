void show_call_frame() {
  int *esp_local;
  int edi = 0;
  int edx = *(int *)0x222aa0;
  esp_local = edx;
  int eax = *(int *)0x126e34;
  int ebx = *(int *)(eax + 0x18);
  _write(0x2, 0x12984f, 0x20);
  _write(0x2, *(int *)(eax + 0x20), 0x8);
  itox(*(int *)(eax + 0x20));
  __builtin_va_list argp;
  while (1) {
    if (esp_local <= ebx) {
      break;
    }
    int esi = *ebx;
    if (esi == 0) {
      break;
    }
    ebx = *(int *)(ebx + 0x4);
    _write(0x2, 0x129870, 0x6);
    _write(0x2, ebx, 0x8);
    itox(ebx);
    ebx = esi;
    edi++;
    if (edi == 0xa) {
      break;
    }
    eax = *(int *)0x126e34;
    if (*(int *)(eax + 0x1c) > ebx) {
      break;
    }
    if (ebx >= 0x234fec) {
      continue;
    }
  }
  _write(0x2, 0x129877, 0x2);
}
