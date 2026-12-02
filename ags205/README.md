# Adventure Game Studio 2.05

This version includes old 2.04 Windows binary.

## Basic information

February 2000

### Common

- CLIB32: 1.1
- Script Editor: 1.2 (run-time component)
- PathFinder: 2.0
- MouseLib32: ?? (1998)
- ChrisRoom: 2.00
- WGT2Allegro: ?? (1998)

### DOS version

Build: 2.05.046\
Date: 17 February 2000 at 18:30:18

- DJGPP: 2.0.1 (October 31 1996 by GCC 2.7.2.1) (Walnut Creek CDROM August 1998)
- GCC: 2.8.x(?) (decided to go with 2.8.1)
- Allegro: 3.1 (19990103)
- SeeR: 0.94a
- JGMOD: ?? (1999?) (decided to go with 0.99)
- libamp: 0.2

### Windows version

Old binary, see 2.04.

## Changes

Functions added: 4
```
AreObjectsColliding
scSetPal
scGetPal
lzwexpand_to_mem
```

Functions modified: 15
```
load_lzw
save_room
load_main_block
load_room
load_new_room
draw_screen_background
DisplaySpeech
move_object
__actual_invscreen
setup_script_exports
mainloop
main
roomstruct
myputc
lzwexpand
```

## Links

https://github.com/dishather/richprint
