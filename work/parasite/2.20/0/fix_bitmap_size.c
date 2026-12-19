#include <stdio.h>
#include <stdlib.h>

// Assuming necessary structures and globals are defined elsewhere
extern int scrnwid, scrnhit;
extern int sxmult, symult;
extern struct { int width, height; } thisroom;

// UNRESOLVED external functions (placeholders)
void *unresolved_create_bitmap(int w, int h, void *todubl);
void unresolved_set_clip(void *bitmap, int x1, int y1, int x2, int y2);
void unresolved_clear(void *bitmap);
void unresolved_stretch_blit(void *src, void *dest, int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y, int dest_w, int dest_h);
void unresolved_destroy_bitmap(void *bitmap);

typedef struct {
    int w, h;
} block;

block *fix_bitmap_size(block *todubl) {
    if ((todubl->w == scrnwid) & (todubl->h == scrnhit)) {
        return todubl;
    }

    int oldw = todubl->w;
    int oldh = todubl->h;

    // UNRESOLVED external call at 0x254ac
    block *tempb = (block *)unresolved_create_bitmap(thisroom.width * sxmult, thisroom.height * symult, todubl);

    // UNRESOLVED external call at 0x47a28
    tempb = (block *)((int)tempb);

    unresolved_set_clip(tempb, 0, 0, tempb->w - 1, tempb->h - 1);
    unresolved_set_clip(todubl, 0, 0, oldw - 1, oldh - 1);

    unresolved_clear(tempb);

    unresolved_stretch_blit(todubl, tempb, 0, 0, oldw, oldh, 0, 0, tempb->w, tempb->h);

    unresolved_destroy_bitmap(todubl);
    todubl = tempb;

    return todubl;
}
