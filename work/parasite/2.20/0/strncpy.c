char *my_strncpy(char *dest, const char *src, size_t n) {
    char *d = dest;
    const char *s = src;
    size_t count = n;

    if (count == 0)
        goto done;

    while (1) {
        char c = *s;
        *d = c;
        if (c == 0)
            break;
        d++;
        s++;
        count--;
        if (count == 0)
            break;
    }

    while (count > 0) {
        *d = 0;
        d++;
        count--;
    }

done:
    return dest;
}
