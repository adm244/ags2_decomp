#include <stdio.h>
#include <string.h>

extern int game_options[100]; // Assuming game.options[] is an array of 100 integers
extern void quit(const char*);
extern void _bcopy(void*, void*, size_t);

long cliboffset(char *filename) {
    long offset = -1; // Initialize offset to -1
    int i = 0;

    // Check if game_options[30] is not equal to 0x20
    if (game_options[30] != 0x20) {
        return offset; // Return -1 if condition is not met
    }

    // Get the initial offset from some global address (assuming 0xd7620 is a global variable)
    offset = *(long*)0xd7620;

    // Loop through the array (assuming the array is of size 1000, as per the disassembly)
    while (i < 1000) {
        // Copy data using _bcopy
        _bcopy((void*)((i * 4) + 0x8), (void*)filename, *(int*)((i * 4) + 0x328));
        
        // Check if the copy was successful
        if (*(int*)((i * 4) + 0x328) == 0) {
            i = 1000; // Break out of the loop if copy fails
        } else {
            // Update the offset and increment the index
            offset += *(int*)((i * 4) + 0x328);
            i++;
        }
    }

    // Check if the loop completed successfully
    if (i < 998) {
        return -1; // Return -1 if loop didn't complete
    }

    return offset; // Return the calculated offset
}
