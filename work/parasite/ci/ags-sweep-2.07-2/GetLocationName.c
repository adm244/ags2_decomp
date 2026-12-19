#include <stdio.h>
#include <string.h>

extern struct GameState play;
extern struct GameSetupStruct game;
extern void quit(const char*);
extern void set_mouse_cursor(int);
extern void set_default_cursor();
extern void do_main_cycle();
extern void main_loop_until(int);
extern void my_fade_in();
extern void FadeOut();
extern void set_pallete_range(int, int, int);

void GetLocationName(int x, int y, char *buffer) {
  int index, offset, color;

  // Clear buffer initially
  buffer[0] = 0;

  // Check if x or y is out of bounds
  if ((x < 0) | (x >= 640) | (y < 0) | (y >= 480)) {
    buffer[0] = 0;
    return;
  }

  // Unresolved external call
  index = /* unresolved external at 0x11de4 */;
  if (index < 0) {
    // Copy location name from global data
    strcpy(buffer, (char*)(0xc0494 + (index * 4) + 0x110));
    return;
  }

  // Iterate through possible objects
  for (int i = 0; i < game.options[4]; ++i) {
    int obj_x = *(int*)(0xd067c + (i * 8));
    int obj_y = *(int*)(0xd067c + (i * 8) + 4);
    short obj_width = *(short*)(0xd067c + (i * 8) + 8);
    short obj_height = *(short*)(0xce5ac + (obj_width * 4));

    // Check if point is inside object bounds
    if (isposinbox(x, y, obj_x + (obj_width / 640), obj_y - (obj_height / 480), obj_x + ((obj_width * 5) / 640), obj_y - ((obj_height * 5) / 480))) {
      // Check if object has a name
      if (*(char*)(0xba5c8 + (i * 2) + 0x373c) == 0) {
        // Format object ID into buffer
        sprintf(buffer, "OBJECT %d", i);
      } else {
        // Copy object name into buffer
        strcpy(buffer, (char*)(0xbdd04 + (i * 2)));
      }
      return;
    }
  }

  // Get pixel color at coordinates
  color = getpixel(x, y, 0xba5d4);
  if (color > 0) {
    // Copy color name into buffer
    strcpy(buffer, (char*)(0xbc874 + (color * 2)));
  }
}
