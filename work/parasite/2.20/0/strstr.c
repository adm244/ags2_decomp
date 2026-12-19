char *strstr(const char *haystack, const char *needle) {
    char c, sc;
    const char *p, *np;

    if ((sc = *needle++) == 0)
        return (char *)haystack;

    for (p = haystack; (c = *p++) != 0;) {
        if (c == sc) {
            np = needle;
            while (1) {
                if ((sc = *np++) == 0)
                    return (char *)(p - 1);
                if (*p++ != sc)
                    break;
            }
            p--;
        }
    }
    return NULL;
}
