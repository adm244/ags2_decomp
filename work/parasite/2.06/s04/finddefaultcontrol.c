/* globals */
extern struct VObj *vobjs[];
extern int topwindowhandle;

struct VObj {
    char pad[0x14];
    int typeandflags;   /* offset 0x14 */
    int wlevel;         /* offset 0x18 */
};

int finddefaultcontrol(int flagmask)
{
  int ff;

  ff = 0;
  while (ff <= 0x13) {
    if (vobjs[ff] == 0) {
      ff++;
      continue;
    }
    if (vobjs[ff]->wlevel != topwindowhandle) {
      ff++;
      continue;
    }
    if ((vobjs[ff]->typeandflags & flagmask) == 0) {
      ff++;
      continue;
    }
    return ff;
  }
  return -1;
}
