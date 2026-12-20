/*
 * acruntim.h -- runtime structures shared with the script engine and the
 * save-game format (RoomObject, RoomStatus, ScriptMouse, ScriptSystem, ...).
 *
 * AGS 2.20.  Reference image: orig/ac.coff.
 */
#ifndef __ACRUNTIME_H
#define __ACRUNTIME_H

#include <libamp.h>
#include <jgmod.h>

#define MAX_MAXSTRLEN 200
#define MAXGLOBALVARS 50
#define MAXGSVALUES 100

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

struct GameState {
  int  score;      // player's current score                                   +0x000
  int  usedmode;   // set by ProcessClick to last cursor mode used             +0x004
  int  disabled_user_interface;  // >0 while in cutscene/etc                 +0x008
  int  gscript_timer;    // graphical script timer                           +0x00C
  int  debug_mode;       // whether we're in debug mode                      +0x010
  int  globalvars[MAXGLOBALVARS];  // graphical script variables              +0x014
  int  messagetime;      // time left for auto-remove messages              +0x0DC
  int  usedinv;          // inventory item last used                         +0x0E0
  int  inv_top,inv_numdisp,inv_numorder,inv_numinline;               // +0x0E4..+0x0F0
  int  text_speed;       // how quickly text is removed                     +0x0F4
  // ---- 2.20: inserted in front of the background block (+8 displacement) ----
  int  sierra_inv_color; // NEW in 2.20, default 7 (name INFERRED from 3.2.1
                         //   init order; the reset writes 7 then 5)          +0x0F8
  int  talkanim_speed;   // NEW in 2.20, default 5 (PROVED: packed into
                         //   chi->animating as (speed<<8)|3)                +0x0FC
  // ---- background animation block, moved +8 (was 0x0F8..0x108) ----
  int  bg_frame,bg_anim_delay;  // for animating backgrounds            +0x100,+0x104
  int  wait_counter;     // countdown used by the Wait() script function    +0x108
  int  next_screen_transition; // NEW in 2.20: 0 fade, 1 instant, 2 dissolve
                         //   (replaces the 2.06 no_fade; written by
                         //   SetScreenTransition and from game.options[19]
                         //   before every room change). 2.20 never writes -1. +0x10C
  int  bg_frame_locked;  // background frame pinned by SetBackgroundFrame   +0x110
  int  globalscriptvars[MAXGSVALUES];  // SetGlobalInt/GetGlobalInt storage  +0x114
  // ---- NEW 2.20 tail (the 2.06 struct stopped at 0x29C) ----
  int  cur_music_number; // -1 when nothing is playing                     +0x2A4
  int  music_repeat;     // 1 = loop (reset value 1)                       +0x2A8
  short inv_order[100];  // moved +0x10 (was 0x29C in 2.06)                +0x2AC
  short char_sprwidth[MAX_CHARACTERS];  // NEW: cached scaled sprite width
                         //   per character (0 = use the raw sprite table);
                         //   50 shorts = 100 bytes (DELTA says [100], but the
                         //   measured span 0x374..0x3D8 is 0x64 bytes)      +0x374
  short char_sprheight[MAX_CHARACTERS]; // NEW: cached scaled sprite height  +0x3D8
  int  music_master_volume; // NEW: stored with a +60 bias, 60..160         +0x43C
  char walkable_areas_on[MAX_WALK_AREAS+1]; // NEW: indexed 1..15, [0] unused +0x440
  short screen_flipped;  // NEW (FlipScreen / update_screen)                +0x450
  short offsets_locked;  // NEW (SetViewport / ReleaseViewport)             +0x452
  int  entered_at_x,entered_at_y;  // NEW: follower placement on room entry +0x454,+0x458
  int  want_speech;      // NEW: negative = speech unavailable              +0x45C
  int  skip_display;     // NEW: SetSkipSpeech, reset from options[7]       +0x460
  char stop_dialog_at_end;  // NEW: 0 none, 1 running, 2 stop (StopDialog)  +0x464
};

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

// 2.20 dialogs: values of GameState::stop_dialog_at_end
#define DIALOG_RUNNING 1
#define DIALOG_STOP    2

extern GameStruct game;
extern RoomStatus *croom;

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
