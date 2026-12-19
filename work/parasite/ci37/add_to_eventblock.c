void add_to_eventblock(int arg0, int arg1, int arg2, int arg3, int arg4, int arg5) {
  short var_2;
  var_2 = (short)arg5;
  *((int*)(arg0 + *(int*)(arg0 + 128) * 4)) = arg1;
  *((int*)(arg0 + *(int*)(arg0 + 128) * 4 + 32)) = arg2;
  *((int*)(arg0 + *(int*)(arg0 + 128) * 4 + 64)) = arg3;
  *((int*)(arg0 + *(int*)(arg0 + 128) * 4 + 96)) = arg4;
  *((short*)(arg0 + *(int*)(arg0 + 128) * 2 + 132)) = var_2;
  (*(int*)(arg0 + 128))++;
}
