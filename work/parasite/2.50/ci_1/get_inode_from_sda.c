unsigned short get_inode_from_sda(const char *filename) {
    unsigned short seg_override = *(unsigned short *)0x234fbe;
    unsigned short ds_override = *(unsigned short *)0x234fdc;
    char *dot_ptr;
    int len, dot_offset = 0;
    char buffer[32];

    dot_ptr = strchr(filename, '.');
    if (dot_ptr) {
        len = dot_ptr - filename;
        dot_offset = 1;
    } else {
        len = strlen(filename);
    }

    if (*(unsigned short *)0x220828 != (ds_override & 0xFFF8)) {
        unsigned long *sda_ptr = (unsigned long *)0x1f2850;
        if (*sda_ptr != *(unsigned long *)0x1f2c40) {
            *(unsigned long *)0x1f2c40 = *sda_ptr;
            *(unsigned long *)0x22081c = 0;
        }
        if (!*(unsigned long *)0x22081c) {
            if (!init_dirent_table()) {
                *(unsigned short *)0x220828 = ds_override & 0xFFF7;
                return 0;
            }
        }
        *(unsigned short *)0x220828 = ds_override & 0xFFF7;
    }

    unsigned long *dirent_ptr = (unsigned long *)*(unsigned long *)0x22081c;
    while (dirent_ptr) {
        __movedata(*(unsigned short *)0x234fbe, *(unsigned short *)0x234fdc,
                   (unsigned short)(*dirent_ptr & 0xFFFF), 32, buffer);
        if (!strncmp(filename, buffer, len) &&
            (!dot_offset || !strncmp(dot_ptr + 1, buffer + len, dot_offset))) {
            return (*(unsigned short *)(*dirent_ptr + 0x1A) & 0xFFFF);
        }
        dirent_ptr = (unsigned long *)*dirent_ptr;
    }

    ds_override |= 0x0004;
    *(unsigned short *)0x220828 = ds_override & 0xFFF7;
    return 0;
}
