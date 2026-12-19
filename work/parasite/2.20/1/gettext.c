int gettext(int a1, int a2, int a3, int a4, int a5) {
  int v5; // ebx
  int v6; // ecx
  int v7; // edx
  int v8; // esi
  int v9; // edi
  int v10; // [esp-4h] [ebp-1Ch]
  int v11; // [esp-8h] [ebp-20h]
  int v12; // [esp-Ch] [ebp-24h]

  v5 = a2 - 1;
  v9 = a5;
  v6 = a3 - 1;
  v7 = a1 - 1;
  v10 = v7;
  v8 = a4 - v7 - 1;
  v11 = v8 * 2 + 2;
  if (v5 > v6) {
    v12 = v6;
  } else {
    do {
      __dosmemget(*(unsigned short *)(*(DWORD *)0x10bb00 + 2 * (v10 + 256 * *(unsigned char *)0x124dac * v5)), v11, v9);
      v9 += 2 * v8 + 2;
      ++v5;
      v12 = v6;
    } while (v5 <= v6);
  }
  return 1;
}
