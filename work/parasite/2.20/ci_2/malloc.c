void *malloc(size_t size) {
    int index;
    void *ptr;

    if (ds:0x124d9c == 0) {
        ds:0x124d9c = 0x1000;
        ptr = (void *)unresolved@0x13b8(0);
        if (ptr == (void *)0xffffffff) {
            return (void *)0;
        }
        ds:0x124d24[0] = ptr;
        ds:0x124da0 = 0;
    }

    index = 0;
    while (1) {
        if (size <= (ds:0x124d9c - 4)) {
            ptr = ds:0x124d24[index];
            if (ptr != (void *)0) {
                ds:0x124d24[index] = *(void **)ptr;
                *(unsigned char *)ptr = 0xef;
                *(unsigned char *)(ptr + 1) = (unsigned char)index;
                return (void *)((unsigned int)ptr + 4);
            }
        } else {
            ptr = morecore(index);
            if (ptr != (void *)0) {
                ds:0x124d24[index] = *(void **)ptr;
                *(unsigned char *)ptr = 0xef;
                *(unsigned char *)(ptr + 1) = (unsigned char)index;
                return (void *)((unsigned int)ptr + 4);
            }
        }

        index++;
        if (index >= ds:0x124da0) {
            ptr = unresolved@0x13b8(ds:0x124d9c);
            if (ptr == (void *)0xffffffff) {
                return (void *)0;
            }
            ds:0x124d9c += 0x1000;
            ds:0x124d24[index] = ptr;
            ds:0x124da0 = index + 1;
        }
    }
}
