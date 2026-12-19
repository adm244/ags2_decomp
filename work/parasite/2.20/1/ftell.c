long ftell(FILE *stream) {
  long ebx = 0;
  if (*(long*)stream < 0) {
    *(long*)stream = 0;
  }
  {
    long eax = *(long*)((char*)stream + 0x10);
    if ((eax & 8) != 0) {
      ebx = *(long*)stream;
      ebx = -ebx;
    }
    else if ((eax & 0x210) == 0) {
      return -1;
    }
    else if (((eax & 0x10) != 0) && (*(long*)((char*)stream + 0x8) != 0) && ((eax & 2) == 0)) {
      ebx = *(long*)((char*)stream + 0x4) - *(long*)((char*)stream + 0x8);
    }
  }
  if (__lseek(*(long*)((char*)stream + 0x14), 0, 1) < 0) {
    return -1;
  }
  return __lseek(*(long*)((char*)stream + 0x14), 0, 1) + ebx;
}
