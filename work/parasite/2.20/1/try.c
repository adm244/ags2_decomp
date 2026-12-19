int try(char* arg1) {
  char* edx = getenv(arg1);
  if (edx != 0) {
    int eax = 0;
    char* edi = edx;
    while (*edi != 0) {
      edi++;
      eax++;
    }
    *(int*)0x124fd0 = eax;
    strcpy((char*)0x124dc0, edx);
    edx = *(char**)0x124fd0;
    char al = *(char*)(edx + 0x124dbf);
    if ((al != 0x2f) && (al != 0x5c)) {
      *(char*)(edx + 0x124dc0) = 0x2f;
      (*(int*)0x124fd0)++;
      eax = *(int*)0x124fd0;
      *(char*)(eax + 0x124dc0) = 0;
    }
    if (__access((char*)0x124dc0, 0x10) == 0) {
      *(int*)0x124fcc = 0x124dc0;
    }
  }
}
