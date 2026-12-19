#include <stdio.h>
#include <string.h>

// AGS globals and functions
extern struct GameState play;
extern struct GameSetupStruct game;
extern void quit(const char* message);
extern void set_mouse_cursor();
extern void set_default_cursor();
extern void do_main_cycle();
extern void main_loop_until();
extern void my_fade_in();
extern void FadeOut();
extern void set_pallete_range();

// Resolved external functions
void CSCIDeleteControl(int control_id);
void CSCIEraseWindow(int window_id);
void CSCISendControlMessage(int control_id, int message, int wparam, int lparam);
int CSCIWaitMessage(int* message);
void strcpy(char* dest, const char* src);
int strcmp(const char* str1, const char* str2);
int sprintf(char* str, const char* format, ...);

// Save game dialog function
int savegamedialog() {
    char buffer[12];
    char save_name[100];
    int window_width, window_height;
    int control_x, control_y;
    int window_id, button_id, edit_id, list_id;
    int selected_index = -1;
    int message, result;

    // Create save game window
    window_width = 100; // unresolved@0x1f264()
    strcpy(buffer, "Save Game"); // unresolved@0x1f264()
    window_height = strlen(buffer); // unresolved@0x1f264()
    control_x = (320 - window_width) / 2;
    control_y = (200 - window_height) / 2;
    window_id = unresolved@0x1c304(control_x, control_y, window_width, window_height);

    // Create save game list
    button_id = unresolved@0x1c934(control_x + 5, control_y + 87, 101, 201);

    // Create save game edit box
    edit_id = unresolved@0x1c934(control_x + 10, control_y + 10, 80, 201);

    // Create save game button
    list_id = unresolved@0x1c934(control_x + 10, control_y + 40, 80, 201);

    // Main message loop
    while (1) {
        message = CSCIWaitMessage(&result);

        if (message == 1) { // Button click
            if (result == button_id) {
                // Save game logic here
                CSCISendControlMessage(edit_id, 0, 0, 0);
                if (strcmp(save_name, "_NOSAVEGAMENAME") == 0) {
                    quit("Save game directory overflow");
                }
                // Save game code here
                break;
            }
        } else if (message == 3) { // List selection
            selected_index = result;
        }
    }

    // Clean up
    CSCIDeleteControl(button_id);
    CSCIDeleteControl(edit_id);
    CSCIDeleteControl(list_id);
    CSCIEraseWindow(window_id);

    return selected_index;
}
