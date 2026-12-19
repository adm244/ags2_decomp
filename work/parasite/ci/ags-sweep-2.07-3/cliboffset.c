#include <stdio.h>
#include <string.h>

extern int game_options[100]; // Assuming game.options[] is an array of 100 ints
extern void quit(const char*);
extern void _bcopy(void*, void*, size_t);

long cliboffset(char *filename) {
    long offset = -1;
    int i = 0;

    if (game_options[32] != 0x20) {
        return offset;
    }

    offset = 0;
    while (i < 1000) {
        _bcopy((void*)(game_options + i * 4 + 8), (void*)&offset, 4);
        if (offset == 0) {
            i = 1000;
        } else {
            offset += *(int*)(game_options + i * 4 + 1320);
            i++;
        }
    }

    if (i <= 998) {
        offset = -1;
    }

    return offset;
}
