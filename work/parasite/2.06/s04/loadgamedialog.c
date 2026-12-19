#include <stdio.h>

// Assuming the necessary global variables and structures are defined elsewhere
extern int play;
extern int game;
extern int quit(const char*);
extern int set_mouse_cursor;
extern int set_default_cursor;
extern int do_main_cycle;
extern int main_loop_until;
extern int my_fade_in;
extern int FadeOut;
extern int set_pallete_range;

// Resolved external functions
extern int CSCIDeleteControl(int);
extern int CSCIEraseWindow(int);
extern int CSCISendControlMessage(int, int, int, int);
extern int CSCIWaitMessage(int*);
extern int sprintf(char*, const char*, ...);

// Unresolved external functions (placeholders)
extern int unresolved_1c304(int, int, int, int);
extern int unresolved_1c934(int, int, int, int, int, int);
extern int unresolved_1cd6c(int);
extern int unresolved_1f264();

int loadgamedialog() {
    int v4, v8, v12, v16, v20, v24, v28, v32 = -1;

    v4 = (play + 0xDC) >> 1;
    v8 = (game + 0xEE) >> 1;
    v12 = *(play + 0xE0) + 5;

    v16 = unresolved_1c304(v4 - 100, v8 - 64, 0xC8, 0x78);
    v20 = unresolved_1c934(0x101, v8 + 0x87, v4 + 5, 0x3C, 0xA, unresolved_1f264());
    v24 = unresolved_1c934(0x201, v8 + 0x87, v12 + v8, 0x3C, 0xA, unresolved_1f264());
    v28 = unresolved_1c934(2, v8 + 10, v8 + 30, 0x78, 0x50, 0);

    CSCISendControlMessage(v28, 0, 0, 32);
    unresolved_1cd6c(v28);
    *(game + 0xEE90) = 0;

    while (1) {
        CSCIWaitMessage(&v32);
        if (v32 != 1)
            break;

        if (*(play + 0xE4) == v20) {
            CSCISendControlMessage(v28, 0, 0, 3);
            if (*(game + 0xED14) > CSCISendControlMessage(v28, 0, 0, 3)) {
                v32 = *(game + 0xEF0C);
                sprintf(*(game + 0xEE98), "%d", v32);
                *(game + 0xEE90) = *(game + 0xEE98);
            }
        } else if (*(play + 0xE4) == v24) {
            *(game + 0xEE90) = 0;
        }
    }

    CSCIDeleteControl(v28);
    CSCIDeleteControl(v28);
    CSCIDeleteControl(v20);
    CSCIDeleteControl(v24);
    CSCIEraseWindow(v16);

    return v32;
}
