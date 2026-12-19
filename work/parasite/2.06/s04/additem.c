void additem(void *play, const char *s)
{
    int cnt = *(int *)((char *)play + 0x24);
    if (cnt > 0x13) {
        quit("!CSCIUSER16: Too many items added to listbox");
    }
    char *buf = (char *)malloc(strlen(s) + 1);
    ((char **)((char *)play + 0x34))[cnt] = buf;
    strcpy(buf, s);
    *(int *)((char *)play + 0x24) = cnt + 1;
    *((char *)play + 0x1e) = 1;
}
