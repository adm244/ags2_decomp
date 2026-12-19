char *fgets(char *s, int n, FILE *stream) {
    int c;
    char *start = s;
    n--; // Reserve space for the null terminator

    while (n > 0) {
        c = getc(stream);
        if (c == EOF) {
            if (s == start) {
                return NULL;
            } else {
                break;
            }
        }
        if (c == '\n') {
            break;
        }
        *s++ = (char)c;
        n--;
    }

    *s = '\0';
    return start;
}
