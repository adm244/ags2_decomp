int get_graph_variable(int indx)
{
  int *croom; // unresolved external, assumed to be at 0xbff74

  if ((indx > 99) | (indx < 0)) {
    indx += -100;
    indx *= 4;
    return *(int *)((char *)&play.score + 0x14 + indx);
  }
  else {
    indx *= 2;
    return *(short *)((char *)croom + 0x148 + indx);
  }
}
