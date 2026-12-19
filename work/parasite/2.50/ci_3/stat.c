int stat(const char *path, int mode) {
    int original_value = *(int *)0x181bcc;
    *(int *)[ebp - 0x108] = original_value;

    if ((path == 0) | (mode == 0)) {
        *(int *)0x181bcc = 0xb;
        return -1;
    }

    int length = strlen(path);
    if (length > 0x103) {
        *(int *)0x181bcc = 0x13;
        return -1;
    }

    char *colon = memchr((void *)path, 0x2a, length);
    if (colon == NULL) {
        colon = memchr((void *)path, 0x3f, length);
        if (colon != NULL) {
            *(int *)0x181bcc = 0x16;
            return -1;
        }
    }

    char fixed_path[260];
    _fixpath(fixed_path, path);
    int result = stat_assist(fixed_path, mode);

    if (result == -1) {
        return -1;
    }

    *(int *)0x181bcc = original_value;
    return 0;
}
