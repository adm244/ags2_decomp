void CSCIEraseWindow(int handl)
{
  domouse(2);
  int index = handl;
  int offset = index << 4;
  int *oswi_base = (int *)0xcee30;
  int *oswi = oswi_base + offset;
  topwindowhandle = oswi[2];
  wputblock(oswi[0], oswi[1], oswi[2], 0);
  /* unresolved external at 0x3a640 */
  ((void (*)(int))0x3a640)(oswi[0]);
  domouse(1);
  oswi[0] = 0;
  windowcount--;
}
