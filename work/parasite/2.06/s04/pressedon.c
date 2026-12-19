void pressedon(void *ebx) {
  int eax, edx, ecx, edi, esi;
  int *ebp_4 = (int *)(ebp - 4);

  eax = *(int *)ebx;
  edx = *(int *)(ebx + 8);
  eax += edx;
  edx = eax - 8;
  if (ds:0xd24c8 <= edx) {
    eax = ds:0xd24cc;
    edx = *(int *)(ebx + 4);
    eax -= edx;
    edx = *(int *)(ebx + 0xc);
    ecx = edx;
    ecx = (ecx >> 31) & 1;
    edi = ecx;
    edi = (edi >> 31) & 1;
    ecx = edi + edx;
    edx = ecx;
    edx = (edx >> 1) & 0x7FFFFFFF;
    if (eax < edx) {
      eax = 1;
    } else {
      eax = 0;
    }
    if (*(int *)(ebx + 0x28) > 0) {
      ecx = 1;
    } else {
      ecx = 0;
    }
    eax &= ecx;
    if (eax == 0) {
      *(int *)(ebx + 0x28)--;
      goto label_1e9c1;
    }
  }
  eax = ds:0xd24cc;
  edx = *(int *)(ebx + 4);
  eax -= edx;
  edx = *(int *)(ebx + 0xc);
  ecx = edx;
  ecx = (ecx >> 31) & 1;
  edi = ecx;
  edi = (edi >> 31) & 1;
  ecx = edi + edx;
  edx = ecx;
  edx = (edx >> 1) & 0x7FFFFFFF;
  if (eax > edx) {
    eax = 1;
  } else {
    eax = 0;
  }
  edx = *(int *)(ebx + 0x28);
  ecx = *(int *)(ebx + 0x2c);
  edx += ecx;
  if (*(int *)(ebx + 0x24) < edx) {
    ecx = 1;
  } else {
    ecx = 0;
  }
  eax &= ecx;
  if (eax == 0) {
    goto label_1e9c1;
  }
  *(int *)(ebx + 0x28)++;

label_1e9c1:
  eax = ds:0xd24cc;
  edx = *(int *)(ebx + 4);
  eax -= edx;
  ecx = eax - 2;
  eax = ecx;
  edx = eax % ds:0xc2328;
  esi = *(int *)(ebx + 0x28);
  esi += eax;
  *(int *)(ebx + 0x30) = esi;
  eax = *(int *)(ebx + 0x30);
  if (*(int *)(ebx + 0x24) >= eax) {
    esi = *(int *)(ebx + 0x24);
    esi--;
    *(int *)(ebx + 0x30) = esi;
  }

label_1e9f1:
  domouse(2);
  esi = *(int *)(ebx + 0x20);
  esi += 8;
  *ebp_4 = esi;
  esi = *ebp_4;
  eax = *(short *)esi;
  edx = eax + ebx;
  (*(void (**)(void))(esi + 4))();
  domouse(1);
  ds:0xced04 = 3;
  return;
}
