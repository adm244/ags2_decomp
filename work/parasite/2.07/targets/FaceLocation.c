void FaceLocation(int cha, int xx, int yy)
{
    /* call unresolved external at 0x1cd70 */
    if (!((int (*)(int))0x1cd70)(cha))
        quit("!FaceLocation: Invalid character specified");

    /* CharacterInfo layout (size 320 bytes) */
    struct CharacterInfo {
        char  pad0[0x14];
        int   x;
        int   y;
        char  pad1[0x38 - 0x1c];
        short loop;
        short frame;
    };

    struct CharacterInfo *chap = (struct CharacterInfo *)((char *)0xc0494 + cha * 320);

    int diffrx = xx - chap->x;
    int diffry = yy - chap->y;
    int useloop = -1;
    int wanthoriz = 0;

    if (abs(diffry) < abs(diffrx))
        wanthoriz = 1;

    if (wanthoriz == 1 && diffrx > 0)
        useloop = 2;
    else if (wanthoriz == 1 && diffrx < 0)
        useloop = 1;
    else if (diffry > 0)
        useloop = 0;
    else if (diffry < 0)
        useloop = 3;
    else
        useloop = 0;

    chap->loop  = (short)useloop;
    chap->frame = 0;
}
