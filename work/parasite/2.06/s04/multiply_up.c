void multiply_up(int *x1, int *y1, int *x2, int *y2)
{
  *x1 = *x1 * *((int *)0xb2f38);
  *x2 = *x2 * *((int *)0xb2f38);
  *y1 = *y1 * *((int *)0xb2f3c);
  *y2 = *y2 * *((int *)0xb2f3c);
}
