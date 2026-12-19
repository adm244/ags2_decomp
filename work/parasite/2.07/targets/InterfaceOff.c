void InterfaceOff(int ifn)
{
  /* range check: (ifn < 0) | (ifn <= MAX) */
  if ( ((ifn < 0) | (ifn <= *(int *)0xc8644)) )
  {
    quit("!InterfaceOff: invalid GUI specified");
  }

  ifn--;                                   /* convert to 0‑based index */

  /* each interface occupies 0x184 bytes */
  int off = ifn * 0x184;                    /* 388 decimal */

  /* turn the interface off */
  *(int *)((char *)0xc99d8 + off + 0x90) = 0;

  /* if the interface is a script popup, decrement the pause counter */
  if ( *(int *)((char *)0xc99d8 + off + 0x40) == 2 )
    *(int *)0xc99b8 -= 1;
}
