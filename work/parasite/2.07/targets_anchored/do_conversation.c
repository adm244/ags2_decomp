#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Assuming the necessary structs and globals are defined elsewhere
extern struct GameState play;
extern struct GameSetupStruct game;

void do_conversation(int dialog_id) {
    int index, option_count, selected_option, text_height, i;
    char options[100];

    // Initialize variables
    index = 0;
    option_count = 0;
    selected_option = -1;
    text_height = wgettextheight('ZHwypqhkilIK');
    play.messagetime = -1;
    game.options[0] = 0;

    // Get the dialog options
    while (index < 100) {
        if (run_dialog_request(dialog_id, index) == -2) {
            break;
        }
        if (run_dialog_request(dialog_id, index) < 0) {
            quit("!DoDialog: all options have been turned off");
        }
        options[option_count++] = index;
        index++;
    }

    if (option_count == 0) {
        quit("!DoDialog: all options have been turned off");
    }

    if (option_count > 1) {
        set_mouse_cursor(1);
    }

    // Display dialog options
    while (1) {
        if (selected_option == -1) {
            write_screen();
            unresolved@0x1f80(0);
        }

        // Check if any options are disabled
        option_count = 0;
        for (i = 0; i < 100; i++) {
            if (run_dialog_request(dialog_id, i) & 1) {
                options[option_count++] = i;
            }
        }

        if (option_count == 0) {
            quit("!DoDialog: all options have been turned off");
        }

        if (option_count == 1) {
            selected_option = options[0];
        }

        // Handle user input
        domouse(1);
        poll_mp3();

        if (play.wait_counter < text_height && play.wait_counter >= 0) {
            play.wait_counter = text_height;
        }

        if (play.wait_counter >= text_height) {
            int button = mgetbutton();
            if (button != -1) {
                if (selected_option == -1) {
                    for (i = option_count - 1; i >= 0; i--) {
                        if (options[i] < text_height) {
                            selected_option = options[i];
                            break;
                        }
                    }
                }
                if (selected_option != -1) {
                    int option = options[selected_option];
                    if (!(run_dialog_request(dialog_id, option) & 4)) {
                        DisplaySpeech(game.options[option], 1, dialog_id + (option * 2));
                    }
                    selected_option = run_dialog_request(dialog_id, option);
                    if (selected_option == -2) {
                        break;
                    }
                    if (selected_option < 0) {
                        dialog_id = -selected_option;
                    }
                }
            } else {
                domouse(2);
                if (play.wait_counter != text_height) {
                    play.wait_counter = 0;
                }
            }
        }

        if (_conio_kbhit()) {
            getch();
        }
    }

    set_mouse_cursor(play.messagetime);
}
