#ifndef __ACRUNTIME_H
#define __ACRUNTIME_H

#include <libamp.h>
#include <jgmod.h>

#define MAX_MAXSTRLEN 200
#define MAXGLOBALVARS 50
// 2.50: globalscriptvars grew 100 -> 300. PROVEN by the index bounds in
// GetGlobalInt (0x63 in 2.06 / 0x12B in 2.50, DELTA 250 section 2.1).
#define MAXGSVALUES 300

// This struct is only used in save games and by plugins
struct RoomObject {
  int   x,y;
  short num;            // sprite slot number
  short baseline;       // <=0 to use Y co-ordinate; >0 for specific baseline
  short view,loop,frame; // only used to track animation - 'num' holds the current sprite
  short wait,moving;
  char  cycling;        // is it currently animating?
  char  overall_speed;
  char  on;
};

// This struct is saved in the save games - it contains everything about
// a room that could change
struct RoomStatus {
  int   beenhere;
  int   numobj;
  RoomObject obj[MAX_INIT_SPR];
  short flagstates[MAX_FLAGS];
  int   tsdatasize;
  char* tsdata;
  EventBlock hscond[MAX_HOTSPOTS];
  EventBlock objcond[MAX_INIT_SPR];
  EventBlock misccond;
  RoomStatus() { beenhere=0; numobj=0; tsdatasize=0; tsdata=NULL; }
};

// The text script's "mouse" struct
struct ScriptMouse {
  int x,y;
};

// The text script's "system" struct
struct ScriptSystem {
  int width,height;
  int coldepth;
  int os;
};

struct EventHappened {
  int type;
  int data1,data2,data3;
  int player;
};

struct SpriteListEntry {
  block pic;
  int baseline;
  int x,y;
};

// game setup, read in from CFG file
// this struct is redefined in acdialog.cpp, any changes might
// need to be reflected there
struct GameSetup
{
  int digicard, midicard;
  int screenres;
  int mod_player;
  int textheight;
  int mp3_player;
  GameSetup() {
    digicard=DIGI_AUTODETECT; midicard=MIDI_AUTODETECT;
    screenres=0;
    mod_player=1; mp3_player=1;
  }
};

struct ScreenOverlay {
  block pic;
  int type,x,y,timeout;
};

// ---------------------------------------------------------------------------
// 2.50 GameState (the global `play`) - sizeof = 0xD84, PROVEN by the fwrite /
// fread pair at 0x311b0 and 0x31f0b (push 0xd84 ; push 0x18d820 ; call fwrite).
// play base = 0x18D820 (proven in work/ags250/DELTA.md section 1.1).
//
// Evolution applied here, in order:
//   2.06  size 0x364  (proven; only inv_order[100] is persisted)
//   2.07  size 0x448  : +cur_music_number, +music_repeat, +char_scaled_width/height[50],
//                       +music_master_volume, +walkable_areas_on[16]        (DELTA 207 sec. 2)
//   2.20  size 0x468  : +sierra_inv_color, +talkanim_speed; bg block moved +8;
//                       no_fade -> next_screen_transition; char_sprwidth/height[100];
//                       screen_flipped, offsets_locked, entered_at_x/y, want_speech,
//                       skip_display, stop_dialog_at_end                      (DELTA 220 sec. 2)
//   2.50  size 0xD84  : the map below (DELTA 250 sec. 2). 21 ints inserted at
//                       0xF8..0x14C, bg block moved to 0x150, globalscriptvars
//                       100 -> 300, inv_order[100] -> play_invorder[300],
//                       char_width/height/zoom[150], and the tail (parser state,
//                       raw_modified, room_changes, playmp3file_name[25]).
//
// Offsets that are proven are marked with their evidence; fields marked (inf.)
// have a PROVEN offset but a name borrowed from 2.4b/3.2.1 (DELTA 250 U4).
// ---------------------------------------------------------------------------
struct GameState {
  int  score;                           // 0x000  player's current score
  int  usedmode;                        // 0x004
  int  disabled_user_interface;         // 0x008  >0 while in cutscene/etc
  int  gscript_timer;                   // 0x00C
  int  debug_mode;                      // 0x010  = game.options[OPT_DEBUGMODE]
  int  globalvars[MAXGLOBALVARS];       // 0x014  exported as gs_globals
  int  messagetime;                     // 0x0DC
  int  usedinv;                         // 0x0E0
  int  inv_top, inv_numdisp, inv_numorder, inv_numinline; // 0x0E4,0x0E8,0x0EC,0x0F0
  int  text_speed;                      // 0x0F4  init 15
  // --- 2.20 inserted two ints here; 2.50 inserted 20 more (0xF8..0x14C) ----
  int  sierra_inv_color;                // 0x0F8  init 7  (2.20; inf.)
  int  talkanim_speed;                  // 0x0FC  init 5  (2.20; proven)
  int  inv_item_wid;                    // 0x100  init 0x28 (2.50)
  int  inv_item_hit;                    // 0x104  init 0x16 (2.50)
  int  speech_text_shadow;              // 0x108  init 16 (2.50)
  int  swap_portrait_side;              // 0x10C  (2.50; inf.)
  int  speech_textwindow_gui;           // 0x110  from game.options[5], -1 if 0 (2.50)
  int  follow_change_room_timer;        // 0x114  init 150 (2.50)
  int  totalscore;                      // 0x118  copy of game.totalscore (2.50)
  int  skip_display;                    // 0x11C  init 3 (2.20: 0x460 -> moved here 2.50)
  int  no_multiloop_repeat;             // 0x120  (2.50; inf.)
  int  roomscript_finished;             // 0x124  (2.50; inf.)
  int  used_inv_on;                     // 0x128  (2.50; inf.)
  int  no_textbg_when_voice;            // 0x12C  (2.50; inf.)
  int  max_dialogoption_width;          // 0x130  init 0xB4 (2.50)
  int  no_hicolor_fadein;               // 0x134  (2.50; inf.)
  int  bgspeech_game_speed;             // 0x138  (2.50; inf.)
  int  bgspeech_stay_on_display;        // 0x13C  (2.50; inf.)
  int  unfactor_speech_from_textlength; // 0x140  read by GetTranslation (2.50)
  int  mp3_loop_before_end;             // 0x144  init 70 (2.50)
  int  in_cutscene;                     // 0x148  StartCutscene stores 1..5 (2.50)
  int  fast_forward;                    // 0x14C  EndCutscene returns+clears it (2.50)
  // --- background animation block: 2.06 @0x0F8, 2.20 @0x100, 2.50 @0x150 ---
  int  bg_frame;                        // 0x150  (2.50; inf. from the +0x10 shift)
  int  bg_anim_delay;                   // 0x154  (2.50; inf.)
  short wait_counter;                   // 0x158  (2.50: short; 2.06 saved it as a dword)
  short mboundx1, mboundx2;             // 0x15A,0x15C  SetMouseBounds writes 4 shorts
  short mboundy1, mboundy2;             // 0x15E,0x160
  short pad_162;                        // 0x162  alignment pad
  int  fade_effect;                     // 0x164  SetScreenTransition 0..2; init from
                                        //        game.options[19].  (2.06 no_fade / 2.20 next_screen_transition)
  int  bg_frame_locked;                 // 0x168  SetBackgroundFrame writes it
  int  globalscriptvars[MAXGSVALUES];   // 0x16C  SetGlobalInt/GetGlobalInt, bound 299
                                        //        (2.50: 300 entries; 2.06: 100)
  int  cur_music_number;                // 0x61C  GetCurrentMusic; PlayMP3File writes 1000 (2.07)
  int  music_repeat;                    // 0x620  SetMusicRepeat (2.07)
  short play_invorder[MAX_INV];         // 0x624  2.50: 300 shorts (was inv_order[100] @0x29C in 2.06;
                                        //        @0x2A4 in 2.07; @0x2AC in 2.20)
  short pad_87C;                        // 0x87C
  short char_width[MAX_CHARACTERS];     // 0x87E  written by the dense char loop; 2.50: 150 shorts
  short char_height[MAX_CHARACTERS];    // 0x9AA  (2.20 had char_sprwidth[100] @0x374 /
  short char_zoom[MAX_CHARACTERS];      // 0xAD6   char_sprheight[100] @0x3D8; 0x3D0 in 2.07)
  short pad_C02;                        // 0xC02
  int  music_master_volume;             // 0xC04  SetMusicMasterVolume = newvol+60; init 0xA0
  char walkable_areas_on[16];           // 0xC08  indexed 1..15 (MAX_WALK_AREAS+1)
  short screen_flipped;                 // 0xC18  (2.20; inf.)
  short offsets_locked;                 // 0xC1A  SetViewport/ReleaseViewport (2.20; inf.)
  int  entered_at_x;                    // 0xC1C  copy of chars[i].x (2.20)
  int  entered_at_y;                    // 0xC20  copy of chars[i].y (2.20)
  int  entered_edge;                    // 0xC24  (2.50; inf.)
  int  want_speech;                     // 0xC28  SetVoiceMode; negative = unavailable (2.20)
  int  cant_skip_speech;                // 0xC2C  SetSkipSpeech stores the raw 0..3 (2.20/2.50)
  int  stop_dialog_at_end;              // 0xC30  (2.20 stored it as a char at 0x464)
  int  script_timers[21];               // 0xC34  SetTimer / IsTimerExpired, index 1..20 (2.50)
  int  sound_volume;                    // 0xC88  SetSoundVolume; init 255 (2.50)
  int  speech_volume;                   // 0xC8C  SetSpeechVolume; init 255 (2.50)
  int  normal_font;                     // 0xC90  SetNormalFont; init 0 (2.50)
  int  speech_font;                     // 0xC94  SetSpeechFont; init 1 (2.50)
  char key_skip_wait;                   // 0xC98  Wait/WaitKey/WaitMouseKey set 1/3
  char pad_C99[3];                      // 0xC99..0xC9C
  int  swap_portrait_lastchar;          // 0xC9C  init -1
  int  seperate_music_lib;              // 0xCA0  (inf.)
  int  in_conversation;                 // 0xCA4  (inf.)
  int  screen_tint;                     // 0xCA8  TintScreen (-1 = none)
  int  num_parsed_words;                // 0xCAC  ParseText / Said
  short parsed_words[15];               // 0xCB0  ParseText
  char bad_parsed_word[100];            // 0xCCE  SaidUnknownWord copies here
  short pad_D32;                        // 0xD32
  int  raw_color;                       // 0xD34  RawSetColor
  int  raw_modified;                    // 0xD38  save code: if nonzero the raw screen is written
  short filenumbers[20];                // 0xD3C  exported as savegameindex
  int  room_changes;                    // 0xD64  incremented per room change
  char playmp3file_name[25];            // 0xD68  PlayMP3File copy target (<= 24 + NUL)
  char pad_D81[3];                      // 0xD81..0xD84
};  // sizeof(GameState) == 0xD84

// sizeof check: the static assertion below is evaluated by the host-side
// verification tool (tools/verify_layout.py compiles it with gcc -m32).
typedef char game_state_size_must_be_0xD84[(sizeof(GameState) == 0xD84) ? 1 : -1];
typedef char game_state_offset_must_match[
  ( (char *)&((GameState *)0)->fast_forward - (char *)0 == 0x14C &&
    (char *)&((GameState *)0)->globalscriptvars - (char *)0 == 0x16C &&
    (char *)&((GameState *)0)->play_invorder - (char *)0 == 0x624 &&
    (char *)&((GameState *)0)->char_width - (char *)0 == 0x87E &&
    (char *)&((GameState *)0)->bad_parsed_word - (char *)0 == 0xCCE &&
    (char *)&((GameState *)0)->playmp3file_name - (char *)0 == 0xD68 ) ? 1 : -1];

#define NUM_DIGI_VOICES     16
#define NUM_MOD_DIGI_VOICES 12

#define MAXSCORE game.totalscore
#define CHANIM_REPEAT    2
#define ANIM_ONCE      1
#define ANIM_REPEAT    2
#define ANIM_ONCERESET 3
#define FONT_NORMAL     0
#define FONT_SPEECHBACK 1
#define FONT_SPEECH     2
#define MODE_WALK 0
#define MODE_LOOK 1
#define MODE_HAND 2
#define MODE_TALK 3
#define MODE_USE  4
#define MODE_PICKUP 5
#define CURS_ARROW  6
#define CURS_WAIT   7
#define MODE_CUSTOM1 8

#define OVER_TEXTMSG  1
#define OVER_COMPLETE 2
#define OVER_PICTURE  3
#define FOR_ANIMATION 1
#define FOR_SCRIPT    2
#define FOR_EXITLOOP  3
#define opts usetup
#define MAX_SCREEN_OVERLAYS 5

#define UNTIL_ANIMEND   1
#define UNTIL_MOVEEND   2
#define UNTIL_CHARIS0   3
#define UNTIL_NOOVERLAY 4
#define UNTIL_NEGATIVE  5
#define MANOBJNUM 99

#define STD_BUFFER_SIZE 1000

#define MAXLINE 15

extern GameStruct game;
extern RoomStatus *croom;

// ---- 2.20 globals: script-driven GUIs, viewports and coordinate scaling -----
// 2.20 replaced the fixed icon-bar `iface[10]` (2.06 GameStruct member) with
// script-driven GUIs held in a heap array (guis = malloc(0x1e50) = 20 objects
// of 0x184, InterfaceGUI) and added the viewport + scaling globals that the
// 2.20/2.50 exports use.  Addresses are the 2.20 measurements (DELTA 220 3.4
// preamble and 4.4); the 2.50 DELTA does NOT map these globals, so their 2.50
// addresses are UNRESOLVED (see docs/source_delta_250.md).
extern InterfaceGUI *guis;        // 2.20: 0xbff78  (20 GUIs * 0x184)
extern int           numguis;     // 2.20: 0xbd414
extern int           scalex;      // 2.20: 0xaf204  multiply-up factor X
extern int           scaley;      // 2.20: 0xaf208
extern int           viewport_x;  // 2.20: 0xbff60
extern int           viewport_y;  // 2.20: 0xbff64

#define NONE -1
#define LEFT  0
#define RIGHT 1
extern int  mousex,mousey;
extern void domouse(int);
extern int  mgetbutton();

extern int  find_route(int,int,int,int,block,int,int=0,int=0);
extern void init_pathfinder();
extern void do_main_cycle(int,int);
extern void Display(char*, ...);
extern int  do_movelist_move(short*,int*,int*);
extern void disable_cursor_mode(int);
extern void enable_cursor_mode(int);
extern void set_cursor_mode(int);
extern void newmusic(int);

inline int is_valid_character(int newchar) {
  if ((newchar<0) | (newchar>=game.numcharacters)) return 0;
  return 1;
}

inline int is_valid_object(int obtest) {
  if ((obtest<0) | (obtest>=croom->numobj)) return 0;
  return 1;
}

#endif
