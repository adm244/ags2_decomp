void DisplayAt(int xxp, int yyp, int widd, char *texx, ...) {
  char displbuf[496];
  va_list ap;
  va_start(ap, texx);
  /* unresolved external at 0x94c04 */(&displbuf, texx, ap);
  va_end(ap);
  xxp *= sxmult;
  yyp *= symult;
  widd *= sxmult;
  if (widd <= 0)
    widd = scrnwid / 2;
  if (xxp < 0)
    xxp = scrnwid / 2 - widd / 2;
  /* unresolved external at 0x11554 */(xxp, yyp, widd, &displbuf, 1, 0);
}
