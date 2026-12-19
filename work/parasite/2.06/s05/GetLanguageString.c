int GetLanguageString(int indxx, char *buffr)
{
  char *bptr;
  /* unresolved external at 0x251f0 */
  bptr = ((char *(*)(int))0x251f0)(indxx);
  if (bptr != 0) {
    readheader(bptr);
    return -1;
  }
  if (*(int *)(indxx + 8) != 0) {
    /* unresolved external at 0x2128c */
    ((void (*)(int))0x2128c)(indxx);
  } else {
    /* unresolved external at 0x2530c */
    ((void (*)())0x2530c)();
  }
  return 0;
}
