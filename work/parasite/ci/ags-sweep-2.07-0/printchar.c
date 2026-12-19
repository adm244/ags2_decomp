void printchar(int ch)
{
  *(int *)0xb54b4 = ch;
}
