#ifndef ALLEGRO_H
#define ALLEGRO_H
struct RGB { unsigned char r,g,b; };
struct BITMAP; struct FONT; struct PACKFILE; struct DATAFILE; struct RLE_SPRITE; struct DATAFILE_PROPERTY; struct SAMPLE;
typedef struct BITMAP BITMAP; typedef struct RGB RGB; typedef long fixed; typedef struct SAMPLE SAMPLE;
typedef struct { int x,y; } PALETTE;
#define RGB(r,g,b) 0
#define DIGI_AUTODETECT (-1)
#define MIDI_AUTODETECT (-1)
#define GFX_AUTODETECT 0
#define GFX_VGA 1
#define GFX_DIRECTX 2
#define TEXT_FG 1
#define PACKFILE PACKFILE
#endif
