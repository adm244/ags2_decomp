int CSCISendControlMessage(int haa, int mess, int wPar, long lPar)
{
  int *vobjs = (int *)0xcede0;
  int index = haa * 4;
  int obj_ptr = vobjs[index];
  
  if (obj_ptr == 0)
  {
    return -1;
  }
  
  int offset = *(short *)(obj_ptr + 0x20 + 0x18);
  int func_ptr = *(int *)(obj_ptr + 0x20 + 4);
  
  return ((int (*)(int, int, int, long))func_ptr + offset)(mess, wPar, lPar);
}
