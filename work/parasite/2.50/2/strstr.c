char *strstr(const char *haystack, const char *needle) {
    char nch, hch;
    const char *n = needle;
    if ((nch = *n) == 0)
        return (char *)haystack;
    while ((hch = *haystack++) != 0) {
        if (hch == nch) {
            const char *temp = needle;
            int len = 0;
            while (*temp++) len++;
            temp = needle;
            if (strncmp(haystack - 1, temp, len) == 0) {
                return (char *)(haystack - 1);
            }
        }
    }
    return NULL;
}
