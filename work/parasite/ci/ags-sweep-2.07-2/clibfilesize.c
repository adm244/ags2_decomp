int clibfilesize(int a1)
{
  int v1; // ebp-0x8
  int i; // ebp-0x4

  if ( *(char *)0xd6f6b != 32 )
  {
    v1 = *(int *)0xd7620;
    for ( i = 0; (unsigned short)i < *(short *)0xd6fd8; ++i )
    {
      _bcopy(*(int **)((4 * i + 8) + 4 * *(short *)0xd6fd8), a1);
      if ( !*(int *)((4 * i + 8) + 4 * *(short *)0xd6fd8) )
        return *(int *)((4 * i + 0x328) + 4 * *(short *)0xd6fd8);
    }
    return -1;
  }
  return -1;
}
