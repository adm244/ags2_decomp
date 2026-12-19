int csavecompressed(char *param_1, char *param_2, char *param_3, int param_4) {
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  char *__format;
  int iVar7;
  int iVar8;

  if (param_4 > 0) {
    iVar1 = 0x29fd;
    __format = param_1;
    iVar1 = _stricmp(__format, (char *)iVar1);
    iVar2 = 0;
    iVar1 = _access(param_1, iVar2);
  }
  else {
    iVar1 = 0x1c56;
    __format = param_1;
    iVar1 = _stricmp(__format, (char *)iVar1);
  }
  iVar2 = (int)*param_2;
  param_2 = param_2 + 1;
  iVar2 = iVar2 + ((int)*param_2 << 8);
  param_2 = param_2 + 1;
  iVar3 = (int)*param_2;
  param_2 = param_2 + 1;
  iVar3 = iVar3 + ((int)*param_2 << 8);
  param_2 = param_2 + 1;
  fwrite(&iVar2, 2, 1, __format);
  fwrite(&iVar3, 2, 1, __format);
  iVar4 = _alloca(iVar2 + 1);
  iVar5 = 0;
  while( true ) {
    if (iVar3 <= iVar5) {
      break;
    }
    iVar6 = 0;
    while( true ) {
      if (iVar2 <= iVar6) {
        break;
      }
      *(char *)(iVar4 + iVar6) = *param_2;
      param_2 = param_2 + 1;
      iVar4 = iVar4 + 1;
      iVar6 = iVar6 + 1;
    }
    iVar4 = iVar4 - iVar2;
    sub_2874(iVar4, iVar2, __format);
    iVar5 = iVar5 + 1;
  }
  iVar5 = 0;
  while (iVar5 <= 0xff) {
    fputc((int)*(char *)(param_3 + iVar5 * 4), __format);
    fputc((int)*(char *)(param_3 + iVar5 * 4 + 1), __format);
    fputc((int)*(char *)(param_3 + iVar5 * 4 + 2), __format);
    iVar5 = iVar5 + 1;
  }
  iVar7 = ftell(__format);
  fclose(__format);
  free(iVar4);
  return iVar7;
}
