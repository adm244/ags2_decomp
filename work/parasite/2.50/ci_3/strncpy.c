char *strncpy(char *dest, const char *src, size_t n) {
    char *d = dest;
    const char *s = src;
    size_t count = n;

    if (count == 0)
        return dest;

    while (1) {
        *d = *s;
        if (*s == 0) {
            if (--count == 0)
                break;
            *d = 0;
            while (--count != 0) {
                *(++d) = 0;
            }
            break;
        }
        ++d;
        ++s;
        if (--count == 0) {
            *d = 0;
            break;
        }
    }

    return dest;
}
