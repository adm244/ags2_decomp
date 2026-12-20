/*
 * ac.cpp -- the AGS engine core: game loop, room and character runtime, the
 * script exports and the CD player.
 *
 * AGS 2.20.  Reference image: orig/ac.coff; anchored symbols:
 * orig/ac_symbols.txt.  Gate status: STATUS_MEASURED.md.
 *
 * Style changes in this file are gate-verified: a change is acceptable only
 * when tools/judge.py still reports MATCH for the anchored functions.
 */
// Version and build numbers
#define AC_VERSION_TEXT "2.20 "
#define ACI_VERSION_TEXT "2.20.154"
#define THIS_IS_THE_ENGINE

#include <dos.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include <io.h>
#include <string.h>

#define USE_CLIB
#include "wgt2allg.h"

#ifdef WINDOWS_VERSION
#include "winalleg.h"

void DisplayAlert(const char *text, ...) {
  char displbuf[600];
  va_list ap;
  va_start(ap, text);
  vsprintf(displbuf, text, ap);
  va_end(ap);
  MessageBox(NULL,displbuf,"Adventure Game Studio", MB_OK | MB_ICONINFORMATION);
}
#else
#define DisplayAlert printf
#endif

#include "acroom.h"
#include "seer.h"

#define INI_READONLY
// #include <myini.h>

// ***** EXTERNS ****
extern "C" {
  extern int csetlib(char*,char*);
  extern int cfopenpriority;
  extern int Executor(scInstance*,int);
  extern int install_amp(void);
  extern int load_amp(char*,int);
  extern int amp_decode(void);
  extern void amp_setvolume(int);
  extern int unload_amp(void);
}
extern void setupmain();
extern int  minstalled();
extern void mgetgraphpos();
extern void msetgraphpos(int,int);
extern void mgraphconfine(int,int,int,int);
extern int  misbuttondown(int);
extern void msethotspot(int,int);
extern int  ismouseinbox(int,int,int,int);
extern char currentcursor;
extern int  mousex,mousey;
extern block mousecurs[10];
extern int   hotx, hoty;
extern char*get_language_text(int);
extern void init_language_text(char*);
extern int  loadgamedialog();
extern int  savegamedialog();
extern int  quitdialog();
extern wgtfont fonts[10];
extern int  enternumberwindow(char*);

#ifndef WINDOWS_VERSION
// CD Player functions
// MSCDEX function numbers and status flags (defined once, in cdrom32.h)
#include "cdrom32.h"
// function definitions
extern int  cd_installed();
extern int  cd_getversion();
extern int  cd_getdriveletters(char*);
extern void cd_driverinit(int);
extern void cd_driverclose(int);
extern long cd_getstatus(int);
extern void cd_playtrack(int,int);
extern void cd_stopmusic(int);
extern void cd_resumemusic(int);
extern void cd_eject(int);
extern void cd_uneject(int);
extern int  cd_getlasttrack(int);
extern int  cd_isplayingaudio(int);
#endif

#include "acruntim.h"

extern char*scripttempn;

#define RESTART_POINT_SAVE_GAME_NUMBER 999

block virtual_screen;
int scrnwid,scrnhit;
int scrnwto,scrnhto;
int sxmult=1,symult=1;
roomstruct thisroom;
GameStruct game;
RoomStatus *roomstats;
RoomStatus troom;    // used for non-saveable rooms, eg. intro
GameState play;
GameSetup usetup;
// 2.20: the pause counter is the global 0xbff58 (PauseGame/UnPauseGame/
// IsGamePaused); the 2.06 name game_paused is kept for it.
int pause_count=0;
#define game_paused pause_count
int ifacepopped=-1;  // currently displayed pop-up GUI (-1 if none)
// 2.20: the live GUI array is a heap block (malloc(0x1e50) = 20 * 0x184) at
// 0xbff78 and its count is numguis (0xbd414). The 2.06 guis[] array is
// gone; game.iface is a stale pointer at game+0x200 (DELTA 5.3 #4).
InterfaceElement *guis=NULL;
int numguis=0;
// 2.20: GameState::music_master_volume is stored with a +60 bias and
// update_music_volume adds the music volume (global 0xafb51, 1..5) * 30.
char music_volume=5;
// 2.20: the inventory item record (stride 0x14) has no inline name; where the
// item names live is NOT derived (DELTA 5.3 #6). Placeholder storage for the
// 2.06 name lookups that still exist in this reconstruction.
char inv_item_names[MAX_INV][25];
color palette[256];
block images[MAX_SPRITES];
struct time t1,t2;
int cur_mode,cur_cursor;
int moffsx,moffsy;
int spritewidth[MAX_SPRITES],spriteheight[MAX_SPRITES];
RoomObject*objs;
RoomStatus*croom=NULL;
CharacterInfo*playerchar;
scScript compiled_script=NULL;
scInstance*gameinst=NULL,*roominst=NULL;
ScriptBlock*scnf=NULL;
ViewStruct*views=NULL;
ScriptMouse scmouse;
ScriptSystem scsystem;
block _old_screen=NULL;
int user_disabled_for=0,user_disabled_data=0,user_disabled_data2=0;
int user_disabled_data3=0;
int is_complete_overlay=0,is_text_overlay=0;
// Sierra-style speech settings
int face_talking=-1,facetalkview=0,facetalkwait=0,facetalkframe=0;
DialogTopic *dialog;
char*messages[900];
int ccSymOffset=0;
ScreenOverlay screenover[MAX_SCREEN_OVERLAYS];
int proper_exit=0,our_eip=0;
int numscreenover=0;
int scaddr=0;
#define DBG_NOIFACE       1
#define DBG_NODRAWSPRITES 2
#define DBG_NOOBJECTS     4
#define DBG_NOUPDATE      8
#define DBG_NOSFX      0x10
#define DBG_NOMUSIC    0x20
#define DBG_NOSCRIPT   0x40
#define DBG_DBGSCRIPT  0x80
#define MAXEVENTS 15
EventHappened event[MAXEVENTS];
int numevents=0;
#define EV_TEXTSCRIPT 1
#define EV_RUNEVBLOCK 2
#define EV_FADEIN     3
#define EV_IFACECLICK 4
#define TS_REPEAT   1
#define TS_KEYPRESS 2
#define TS_MCLICK   3
#define EVB_HOTSPOT 1
#define EVB_ROOM    2
// 2.20: cur_music_number moved into GameState (play.cur_music_number, +0x2A4)
// and music_repeat was added next to it (+0x2A8).

#define REP_EXEC_NAME "repeatedly_execute"

char*tsnames[4]={NULL, REP_EXEC_NAME, "on_key_press","on_mouse_click"};
char*evblockbasename;
int evblocknum;
MIDI*midiptr=NULL;
JGMOD*modptr=NULL;
int current_music=0;
int frames_per_second=40;
int in_new_room=0, new_room_was = 0;  // 1 in new room, 2 first time in new room, 3 loading saved game
int new_room_pos=0;
int move_speed=3;
int displayed_room=0;
int restrict_until=0;
int mouse_on_iface=-1;   // mouse cursor is over this interface
int mouse_on_iface_button=-1;
int mouse_pushed_iface=-1;  // this BUTTON on interface MOUSE_ON_IFACE is pushed
int mouse_ifacebut_xoffs=-1,mouse_ifacebut_yoffs=-1;
int debug_flags=0;
int request_newroom=0;
int request_invscreen=0;
int request_restoregame=0;
int inside_script=0,in_graph_script=0;
int request_dialog=-1;
char request_func[20];
int mouse_frame=0,mouse_delay=0;
int lastmx=-1,lastmy=-1;
int new_room_flags=0;
#define MAX_SPRITES_ON_SCREEN 40
SpriteListEntry sprlist[MAX_SPRITES_ON_SCREEN];
int sprlistsize=0;
block actsps[MAX_INIT_SPR+MAX_CHARACTERS];
int fps=0;
unsigned long loopcounter=0,lastcounter=0;
int offsetx=0,offsety=0;

int libamp_loaded=0;
int use_cdplayer=0;
int numcddrives=0;
char cd_driveletters[26],cddrive;

char pexbuf[STD_BUFFER_SIZE];

void mainloop();
void set_mouse_cursor(int);
int  run_text_script(scInstance*,char*);
void run_graph_script(int);
void run_event_block(EventBlock*,int,int=-1);
void new_room(int,CharacterInfo*);
void NewRoom(int);
void AnimateObject(int,int,int,int);
void SetObjectView(int,int);
void GiveScore(int);
void walk_character(int,int,int,int,int);
void move_object(int,int,int,int,int);
void StopMoving(int);
void MoveCharacterToHotspot(int,int);
int  GetCursorMode();
void GetLocationName(int,int,char*);
void save_game(int,char*);
int  load_game(int);
void update_music_volume();
int  invscreen();
void process_interface_click(int,int);
void do_conversation(int);
void setevent(int evtyp,int ev1=0,int ev2=-1000,int ev3=0);

#ifdef WINDOWS_VERSION
#define EXTENDED_KEY_CODE 0
int my_readkey() {
  int gott=readkey();

  if ((gott & 0x00ff) == EXTENDED_KEY_CODE)
    gott = ((gott >> 8) & 0x00ff) + 300;
  else
    gott = (gott & 0x00ff);

  return gott;
}
#define getch() my_readkey()
#undef kbhit
#define kbhit keypressed
#define _dos_getdiskfree _getdiskfree
#define install_mod(no_voices) -1
#define load_mod(filename) NULL
#define play_mod(j,loop) 0
#define stop_mod() 0
#define is_mod_playing() 0
#define destroy_mod(j) 0
#define set_mod_volume(volume) 0
#endif

char filetouse[80]="C:\\TC\\CHRISJ.INI";
char*mytmpini="~myini.tmp";

int ini_length=0;
int ini_read=0;

#define INI_NO_SECTIONS     0
#define INI_INVALID_SECTION 1
#define INI_NO_VALUE        2
#define INI_EOF_ERROR       3
#define INI_PARSE_ERROR     4
#define INI_DISK_IS_FULL    5
#define INI_TMP_ERROR       6
#define INI_OUT_OF_MEMORY   7

void INIerror(int errnum) {
  const char *errors[8] = {
    "No sections in file",
    "Need ']' to end section line",
    "Missing '=' in definition",
    "Unexpected EOF",
    "Parse Error",
    "Disk full",
    "Temporary file error",
    "Out of memory"
  };
  printf("\n\nINI_Lib (E1%02d): %s\n", errnum + 50, errors[errnum]);
  exit(10);
}

int INIeof() {
  if (ini_read>ini_length) return 1;
  return 0;
}

int INIreadchar(FILE*iii) {
  ini_read++;
  return fgetc(iii);
}

char*INIreaditem(char*sectn,const char*entry,int errornosect=1,int offs=0) {
  ini_read=0;
  FILE*fin=fopen(filetouse,"rb");
  if (fin==NULL) INIerror(INI_EOF_ERROR);
  fseek(fin,offs,SEEK_SET);
  ini_length=filelength(fileno(fin))-offs;
  strupr(sectn);
  int atstart;
  int ch=0,ii;
  char*templine=(char*)malloc(180);
  if (!templine) INIerror(INI_OUT_OF_MEMORY);
  char*tempval;
  atstart=1;
  for (;;) { // find section
    for (;((ch=INIreadchar(fin))!='[') || !atstart;) {
      if ((ch=='\n') | (ch=='\r')) atstart=1;
      else atstart=0;
      if (INIeof()) break;
    }
    if (ch!='[') {
      if (errornosect==1) INIerror(INI_NO_SECTIONS);
      fclose(fin);
      return NULL;
    }
    for (ii=0;(templine[ii]=INIreadchar(fin))!=']';ii++) {
      if (templine[ii]=='\r') INIerror(INI_INVALID_SECTION);
    }
    templine[ii]=0;
    strupr(templine);
    if (stricmp(sectn,templine)==0) break;
  }
  for (ii=0;ii<60;ii++) templine[ii]=0;
  tempval=(char*)malloc(160);
  INIreadchar(fin);
  INIreadchar(fin);
  if (!tempval) INIerror(INI_OUT_OF_MEMORY);
  for (;(ch=INIreadchar(fin))!='[';) { // read key=value part
    int jj;ii=1;
    if (ch=='\r') { INIreadchar(fin); continue; }
    if (ch==';') { // skip comments
      for (;INIreadchar(fin)!='\n';) { if (INIeof()) break; }
      continue;
    }
    if (INIeof()) {
      free(tempval);
      fclose(fin);
      return NULL;
    }
    templine[0]=ch;
    for (;(templine[ii]=INIreadchar(fin))!='=';ii++) { // read key
      if (templine[ii]=='\r') INIerror(INI_NO_VALUE);
      if (INIeof()) {
        free(tempval);
        fclose(fin);
        return NULL;
      }
    }
    templine[ii]=0;
    for (jj=ii-1;jj>0;jj--) { // strip trailing whitespace
      if (templine[jj]==' ') templine[jj]=0;
      else break;
    }
    if (stricmp(templine,entry)==0) { // key found
      if (INIreadchar(fin)!=' ') {
        fseek(fin,-1,SEEK_CUR);
        ini_read--;
      }
      for (ii=0;(tempval[ii]=INIreadchar(fin))!='\r';) { ii++;
        if (INIeof()) INIerror(INI_EOF_ERROR);
      }
      tempval[ii]=0;
      fclose(fin);
      return tempval;
    }
    for (;INIreadchar(fin)!='\r';) { // skip to newline
      if (INIeof()) INIerror(INI_NO_VALUE);
    }
    INIreadchar(fin);
  }
  free(templine);
  free(tempval);
  fclose(fin);
  return NULL;
}

int INIreadint(char*sectn,char*item,int errornosect=1) {
  char*tempstr=INIreaditem(sectn,item,errornosect);
  if (tempstr==NULL) return -1;
  int toret=atoi(tempstr);
  free(tempstr);
  return toret;
}

// Replace the filename part of complete path WASGV with INIFIL
void INIgetdirec(char*wasgv,char*inifil) {
  int u=strlen(wasgv)-1;
  for (u=strlen(wasgv)-1;u>=0;u--) {
    if (wasgv[u]=='\\') {
      memcpy(&wasgv[u+1],inifil,strlen(inifil)+1);
      break;
    }
  }
  if (u<=0) INIerror(INI_PARSE_ERROR);
}

void restart_game() {
  if (load_game(RESTART_POINT_SAVE_GAME_NUMBER)!=0)
    quit("unable to restart game (unknown error)");
}

void setpal() {
  wsetpalette(0,255,palette);
}

#ifndef WINDOWS_VERSION
// override packfile functions to allow it to load from our
// custom CLIB datafiles
extern "C" {
PACKFILE*_my_temppack;
extern char* clibgetdatafile(char*);
extern PACKFILE *__old_pack_fopen(char*,char*);

PACKFILE *pack_fopen(char*filnam,char*modd) {
  if (cliboffset(filnam)<1) {
    return __old_pack_fopen(filnam,modd);
  }
  else {
    _my_temppack=__old_pack_fopen(lib_file_name,modd);
    pack_fseek(_my_temppack,cliboffset(filnam));
    _my_temppack->todo=clibfilesize(filnam);
    return _my_temppack;
  }
}

} // end extern "C"

// end packfile functions
#endif

volatile int timerloop=0;
int time_between_timers=25;  // in milliseconds
// our timer, used to keep game running at same speed on all systems
#ifdef WINDOWS_VERSION
void __cdecl dj_timer_handler() {
#else
void dj_timer_handler(...) {
#endif
  timerloop++;
  }
END_OF_FUNCTION(dj_timer_handler);

void set_game_speed(int fps) {
  frames_per_second=fps;
  time_between_timers=1000/fps;
  install_int_ex(dj_timer_handler,MSEC_TO_TIMER(time_between_timers));
}

// writes the virtual screen to the screen
void write_screen() {
  abuf=screen;
  wputblock(0,0,virtual_screen,0);
}

void cremovemenu() {
  wputblock(0,0,virtual_screen,0);
  wsetscreen(virtual_screen);
}

extern char buffer2[60];
int oldmouse;
void setup_for_dialog() {
  write_screen();
  domouse(1);
  oldmouse=cur_cursor; set_mouse_cursor(CURS_ARROW);
}
void restore_after_dialog() {
  set_mouse_cursor(oldmouse);
  domouse(2);
  cremovemenu();
}

void restore_game_dialog() {
  if (inside_script) {
    request_restoregame++;
    return;
  }
  setup_for_dialog();
  int toload=loadgamedialog();
  restore_after_dialog();
  if (toload>=0) {
    int ecret=load_game(toload);
    if (ecret<0) Display("Unable to load game (error code %d).",ecret);
  }
}

void save_game_dialog() {
  setup_for_dialog();
  int toload=savegamedialog();
  restore_after_dialog();
  if (toload>=0)
    save_game(toload,buffer2);
  }

#define Register(inst) ((int*)(inst)->data_stack)
#define regIP 244
#define regSP 245
#define regCP 248
int prepare_text_script(scInstance*sci,char*tsname) {
  scErrorNo=0;
  if (sci==NULL) return -1;
  ccSymOffset=scGet_Symbol(sci,tsname);
  if (ccSymOffset<0) return -2;
  if (Register(sci)[regCP]!=0) {
    return -3;
  }
  request_newroom=-1;
  request_invscreen=0;
  request_restoregame=0;
  request_dialog=-1;
  request_func[0]=0;
  scmouse.x=mousex/sxmult;
  scmouse.y=mousey/symult;
  inside_script++;
  return 0;
  }

void post_script_cleanup() {
  // should do any post-script stuff here, like go to new room
  if (scErrorNo) quit(scErrorMsg);
  if (request_invscreen) {
    invscreen();
    request_invscreen=0;
  }
  if (request_newroom>=0) {
    new_room(request_newroom,playerchar);
    request_newroom=-1;
  }
  if (request_func[0]!=0) {
    run_text_script(gameinst,request_func);
  }
  inside_script--;
  if (request_dialog>=0) {
    int dlgnum=request_dialog;
    request_dialog=-1;
    do_conversation(dlgnum);
  }
  if (request_restoregame) {
    request_restoregame--;
    restore_game_dialog();
  }
}

int run_text_script(scInstance*sci,char*tsname) {
  int toret=prepare_text_script(sci,tsname);
  if ((toret!=0) & (sci==roominst)) {
    char displbuf[200];
    sprintf(displbuf,"prepare_script: error occured: %d (%s)",toret,scErrorMsg);
    quit(displbuf);
  }
  if (toret!=0) return toret;
  toret=scCall_Instance(sci,ccSymOffset);
  post_script_cleanup();
  return toret;
}

int run_text_script_iparam(scInstance*sci,char*tsname,int iparam) {
  int toret=prepare_text_script(sci,tsname);
  if (toret!=0) return toret;
  toret=scCall_Instance(sci,ccSymOffset,iparam);
  post_script_cleanup();
  return toret;
}

int run_text_script_2iparam(scInstance*sci,char*tsname,int iparam,int param2) {
  int toret=prepare_text_script(sci,tsname);
  if (toret!=0) return toret;
  toret=scCall_Instance(sci,ccSymOffset,iparam,param2);
  post_script_cleanup();
  return toret;
}

void remove_screen_overlay(int type) {
  int cc,dd;
  for (cc=0;cc<numscreenover;cc++) {
    if (screenover[cc].type==type) ;
    else if (type==-1) ;
    else continue;
    if (screenover[cc].pic!=NULL)
      wfreeblock(screenover[cc].pic);
    screenover[cc].pic=NULL;
    if (screenover[cc].type==OVER_COMPLETE) is_complete_overlay--;
    if (screenover[cc].type==OVER_TEXTMSG) is_text_overlay--;
    numscreenover--;
    for (dd=cc;dd<numscreenover;dd++)
      screenover[dd]=screenover[dd+1];
    cc--;
  }
}

int add_screen_overlay(int x,int y,int type,block piccy) {
  if (numscreenover>=MAX_SCREEN_OVERLAYS)
    quit("too many screen overlays created");
  if (type==OVER_COMPLETE) is_complete_overlay++;
  if (type==OVER_TEXTMSG) is_text_overlay++;
  screenover[numscreenover].pic=piccy;
  screenover[numscreenover].x=x;
  screenover[numscreenover].y=y;
  screenover[numscreenover].type=type;
  screenover[numscreenover].timeout=0;
  numscreenover++;
  return numscreenover-1;
  }

void my_fade_from_range(PALLETE source,PALLETE dest,int speed,int from,int to) {
  PALLETE temp;
  int c;

  for (c=0;c<PAL_SIZE;c++)
    temp[c]=source[c];
  for (c=0;c<64;c+=speed) {
    fade_interpolate(source,dest,temp,c,from,to);
    set_pallete_range(temp,from,to,TRUE);
    if (libamp_loaded) {
      if (amp_decode()<0) {
        unload_amp();
        libamp_loaded=0;
      }
    }
    set_pallete_range(temp,from,to,TRUE);
  }
  set_pallete_range(dest,from,to,TRUE);
}

void my_fade_out(int spdd,int from,int to) {
  PALETTE temp;

  get_pallete(temp);
  my_fade_from_range(temp,black_pallete,spdd,from,to);
}

void FadeOut(int spdd) {
  my_fade_out(spdd,0,255);
}

void my_fade_in(PALLETE p, int speed) {
  my_fade_from_range(black_pallete,p,speed,0,255);
}

block fix_bitmap_size(block todubl) {
  if ((todubl->w==scrnwid) && (todubl->h==scrnhit)) return todubl;
  int oldw=todubl->w, oldh=todubl->h;
  block tempb=create_bitmap(thisroom.width*sxmult,thisroom.height*symult);
  set_clip(tempb,0,0,tempb->w-1,tempb->h-1);
  set_clip(todubl,0,0,oldw-1,oldh-1);
  clear(tempb);
  stretch_blit(todubl,tempb,0,0,oldw,oldh,0,0,tempb->w,tempb->h);
  destroy_bitmap(todubl); todubl=tempb;
  return todubl;
}

#define ToCodeINT(inst) ((int*)(inst)->code)
#define hdrDataSize 10
#define hdrStackSize 12
void save_room_data_segment () {
  int ff;
  if (play.next_screen_transition==0)
    FadeOut(5);
  else if (play.next_screen_transition==1) {
    clear(screen);
    set_pallete_range(black_pallete,0,255,0);
  }
  else {
    /* 2.20 transition 2 = dissolve; routine not reconstructed */
    clear(screen);
    set_pallete_range(black_pallete,0,255,0);
  }
  for (ff=0;ff<croom->numobj;ff++)
    objs[ff].moving=0;
  if (croom==NULL) return;
  if (roominst!=NULL) {
    croom->tsdatasize=ToCodeINT(roominst)[hdrDataSize];
    if (croom->tsdata!=NULL) free(croom->tsdata);
    croom->tsdata=(char*)malloc(croom->tsdatasize+10);
    memcpy(croom->tsdata,roominst->data_stack+256*4,croom->tsdatasize);
    scFree_Instance(roominst);
    roominst=NULL;
  }
  else croom->tsdatasize=0;
}

// forchar = playerchar on NewRoom, or NULL if restore saved game
void load_new_room(int newnum,CharacterInfo*forchar) {
  char rmfile[20];
  int cc,ee;
  // 2.20: before every room change game.options[OPT_FADETYPE] is copied into
  // play.next_screen_transition (measured at 0xa390 and 0x10601).
  play.next_screen_transition=game.options[OPT_FADETYPE];
  play.bg_frame=0;
  play.bg_frame_locked=0;
  displayed_room=newnum;
  sprintf(rmfile,"room%d.crm",newnum);
  if (newnum==0) {
    strcpy(rmfile,"intro.crm");
  }
  destroy_bitmap(thisroom.bscene);
  destroy_bitmap(thisroom.object);
  thisroom.bscene=create_bitmap(320,200);
  thisroom.object=create_bitmap(320,200);
  // load the room from disk
  load_room(rmfile,&thisroom);
  in_new_room=1;
  for (cc=0;cc<thisroom.walls->w;cc++) {
    for (ee=0;ee<thisroom.walls->h;ee++) {
      if (_getpixel(thisroom.walls,cc,ee)!=253) ;
      else _putpixel(thisroom.walls,cc,ee,0);
    }
  }
  // convert background to current res
  if (thisroom.resolution==sxmult) ;
  else {
    for (cc=0;cc<thisroom.num_bscenes;cc++) {
      thisroom.ebscene[cc]=fix_bitmap_size(thisroom.ebscene[cc]);
    }
  }
    // fix walk-behinds to current screen resolution
  thisroom.object=fix_bitmap_size(thisroom.object);
  thisroom.bscene=thisroom.ebscene[0];
  troom.beenhere=0;
  if ((newnum>=0) & (newnum<MAX_ROOMS))
    croom=&roomstats[newnum];
  else croom=&troom;
  if (croom->beenhere==0) {
    croom->numobj=thisroom.numsprs;
    for (cc=0;cc<croom->numobj;cc++) {
      croom->obj[cc].x=thisroom.sprs[cc].x;
      croom->obj[cc].y=thisroom.sprs[cc].y+spriteheight[thisroom.sprs[cc].sprnum]/symult;
      croom->obj[cc].num=thisroom.sprs[cc].sprnum;
      croom->obj[cc].on=thisroom.sprs[cc].on;
      croom->obj[cc].view=-1;
      croom->obj[cc].loop=0;
      croom->obj[cc].frame=0;
      croom->obj[cc].wait=0;
      croom->obj[cc].moving=-1;
      croom->obj[cc].baseline=-1;
      if (thisroom.objbaseline[cc]>=0)
//        croom->obj[cc].baseoffs=thisroom.objbaseline[cc]-thisroom.sprs[cc].y;
        croom->obj[cc].baseline=thisroom.objbaseline[cc];
    }
    for (cc=0;cc<MAX_FLAGS;cc++) croom->flagstates[cc]=0;
    // we copy these structs for the Score column to work
    croom->misccond=thisroom.misccond;
    for (cc=0;cc<MAX_HOTSPOTS;cc++)
      croom->hscond[cc]=thisroom.hscond[cc];
    for (cc=0;cc<MAX_INIT_SPR;cc++)
      croom->objcond[cc]=thisroom.objcond[cc];
    croom->beenhere=1;
    in_new_room=2;
  }
  objs=&croom->obj[0];
  for (cc=0;cc<PAL_SIZE;cc++) {
    if (game.paluses[cc]==PAL_BACKGROUND) palette[cc]=thisroom.pal[cc];
  }
  offsetx=0;
  offsety=0;
  if (forchar!=NULL) {
    forchar->prevroom=forchar->room;
    forchar->room=newnum;
    forchar->walking=0;
  }
  roominst=NULL;
  if (debug_flags & DBG_NOSCRIPT) ;
  else if (thisroom.compiled_script!=NULL) {
    roominst=scCreate_Instance(thisroom.compiled_script,"");
    if (croom->tsdatasize>0) {
      if (croom->tsdatasize!=ToCodeINT(roominst)[hdrDataSize])
        quit("room script data segment size has changed");
      memcpy(roominst->data_stack+256*4,croom->tsdata,croom->tsdatasize);
      }
    }
  if ((new_room_pos>0) & (forchar!=NULL)) {
    if (new_room_pos>=4000) {
      forchar->y=thisroom.top+1;
      forchar->x=new_room_pos%1000;
      if (forchar->x==0) forchar->x=thisroom.width/2;
      forchar->loop=0;
      }
    else if (new_room_pos>=3000) {
      forchar->y=thisroom.bottom-1;
      forchar->x=new_room_pos%1000;
      if (forchar->x==0) forchar->x=thisroom.width/2;
      forchar->loop=3;
      }
    else if (new_room_pos>=2000) {
      forchar->x=thisroom.right-1;
      forchar->y=new_room_pos%1000;
      if (forchar->y==0) forchar->y=thisroom.height/2;
      forchar->loop=1;
      }
    else if (new_room_pos>=1000) {
      forchar->x=thisroom.left+1;
      forchar->y=new_room_pos%1000;
      if (forchar->y==0) forchar->y=thisroom.height/2;
      forchar->loop=2;
      }
    // if starts on un-walkable area
    if (getpixel(thisroom.walls,forchar->x,forchar->y)==0) {
      if (new_room_pos>=3000) { // bottom or top of screen
        int tryleft=forchar->x-1,tryright=forchar->x+1;
        while (1) {
          if (getpixel(thisroom.walls,tryleft,forchar->y)>0) {
            forchar->x=tryleft; break; }
          if (getpixel(thisroom.walls,tryright,forchar->y)>0) {
            forchar->x=tryright; break; }
          int nowhere=0;
          if (tryleft>thisroom.left) { tryleft--; nowhere++; }
          if (tryright<thisroom.right) { tryright++; nowhere++; }
          if (nowhere==0) break;  // no place to go, so leave him
          }
        }
      else if (new_room_pos>=1000) { // left or right
        int tryleft=forchar->y-1,tryright=forchar->y+1;
        while (1) {
          if (getpixel(thisroom.walls,forchar->x,tryleft)>0) {
            forchar->y=tryleft; break; }
          if (getpixel(thisroom.walls,forchar->x,tryright)>0) {
            forchar->y=tryright; break; }
          int nowhere=0;
          if (tryleft>thisroom.top) { tryleft--; nowhere++; }
          if (tryright<thisroom.bottom) { tryright++; nowhere++; }
          if (nowhere==0) break;  // no place to go, so leave him
          }
        }
      }
    new_room_pos=0;
    }
  if (thisroom.options[ST_TUNE]>0)
    newmusic(thisroom.options[ST_TUNE]);
  if (forchar!=NULL) {
    if (thisroom.options[ST_MANDISABLED]==0) { forchar->on=1;
      enable_cursor_mode(0); }
    else {
      forchar->on=0;
      disable_cursor_mode(0);
    }
    if (forchar->flags & CHF_FIXVIEW) ;
    else if (thisroom.options[ST_MANVIEW]==0) forchar->view=forchar->defview;
    else forchar->view=thisroom.options[ST_MANVIEW]-1;
    forchar->frame=0;   // make him standing
    }
  update_music_volume();
  new_room_flags=0;
  remove_screen_overlay(-1);
  play.gscript_timer=-1;  // avoid screw-ups with changing screens
  // trash any input which they might have done while it was loading
  while (kbhit()) { getch(); }
  while (mgetbutton()!=NONE) ;
}

void new_room(int newnum,CharacterInfo*forchar) {
  save_room_data_segment();
  load_new_room(newnum,forchar);
}

void main_loop_until(int untilwhat,int udata,int mousestuff) {
  play.disabled_user_interface++;
  set_mouse_cursor(CURS_WAIT);
  restrict_until=untilwhat;
  user_disabled_data=udata;
  return;
}

// action  1: set object view
//         2: animate
//         3: move to
//         4: move to (ignore walls)
//         5: place at
void run_animation_stage(AnimationStruct*stage) {
  if (stage->action==0) quit("!undefined animation command");
  if ((stage->object>=MANOBJNUM) & (stage->object<game.numcharacters+100)) ;
  else if (stage->object>=10)
    quit("!invalid object number specified for animation. must be 0-9 or CHAR+100.");
  CharacterInfo*chin=NULL;
  if (stage->object==MANOBJNUM) chin=playerchar;
  else if (stage->object>=100) chin=&game.chars[stage->object-100];
  if (stage->action==1) { // set object view
    if (stage->data==0) stage->data=playerchar->defview;
    if (chin!=NULL) {
      chin->view=stage->data-1;
      chin->loop=0;
      chin->frame=0;
    }
    else SetObjectView(stage->object,stage->data);
  }
  else if (stage->action==2) { // animate
    if (chin!=NULL) {
      chin->animating=1;
      if ((stage->y & 1)!=0) chin->animating|=CHANIM_REPEAT;
      chin->animating|=stage->speed<<8;
      chin->loop=stage->data;
      chin->frame=0;
      chin->wait=views[chin->view].frames[chin->loop][0].speed+chin->animspeed;
      if (stage->wait)
        do_main_cycle(UNTIL_CHARIS0,(int)&chin->animating);
    }
    else {
      AnimateObject(stage->object,stage->data,stage->speed,stage->y & 1);
      if (stage->wait)
        do_main_cycle(UNTIL_CHARIS0,(int)&objs[stage->object].cycling);
    }
  }
  else if ((stage->action==3) | (stage->action==4)) { // move to
    int ignwal=0;
    if (stage->action==4) ignwal=1;
    if (chin==NULL) {
      move_object(stage->object,stage->x,stage->y,stage->speed,ignwal);
      if (stage->wait) do_main_cycle(UNTIL_MOVEEND,(int)&objs[stage->object].moving);
    } else {
      int chnum=game.playercharacter;
      if (stage->object>MANOBJNUM) chnum=stage->object-100;
      walk_character(chnum,stage->x,stage->y,ignwal,false);
      if (stage->wait) do_main_cycle(UNTIL_MOVEEND,(int)&chin->walking);
    }
  }
  else if (stage->action==5) { // place at
    if (chin!=NULL) {
      chin->x=stage->x;
      chin->y=stage->y;
    }
    else {
      objs[stage->object].x=stage->x;
      objs[stage->object].y=stage->y;
    }
  }
  else quit("unknown animation encountered");
}

void run_animation(FullAnimation*anim,int stage) {
  int ee;

  if (restrict_until!=0) ;
  else {
    for (ee=stage;ee<anim->numstages;ee++) {
      run_animation_stage(&anim->stage[ee]);
      if (restrict_until) {
        user_disabled_data=(int)anim;
        user_disabled_data2=ee+1;
        user_disabled_for=UNTIL_ANIMEND;
        break;
      }
      if (restrict_until) break;
    }
  }
}

// event list functions
void setevent(int evtyp,int ev1,int ev2,int ev3) {
  event[numevents].type=evtyp;
  event[numevents].data1=ev1;
  event[numevents].data2=ev2;
  event[numevents].data3=ev3;
  event[numevents].player=game.playercharacter;
  numevents++;
  if (numevents>=MAXEVENTS) quit("too many events posted");
}

void process_event(EventHappened*evp) {
  if (evp->type==EV_TEXTSCRIPT) {
    int resl=0; scErrorNo=0;
    if (evp->data2>-1000)
      resl=run_text_script_iparam(gameinst,tsnames[evp->data1],evp->data2);
    else
      resl=run_text_script(gameinst,tsnames[evp->data1]);
  }
  else if (evp->type==EV_RUNEVBLOCK) {
    EventBlock*evpt=NULL;
    if (evp->data1==EVB_HOTSPOT) {
      evpt=&croom->hscond[evp->data2];
      evblockbasename="hotspot%d";
      evblocknum=evp->data2;
    }
    else if (evp->data1==EVB_ROOM) {
      evpt=&croom->misccond;
      evblockbasename="room";
    }
    if (evpt==NULL)
      quit("process_event: RunEvBlock: unknown evb type");
    run_event_block(evpt,evp->data3,-1);
  }
  else if (evp->type==EV_FADEIN) {
    // 2.20: the transition type is play.next_screen_transition (0 fade,
    // 1 instant, >=2 dissolve). It is NOT reset here any more: the room-change
    // code copies game.options[OPT_FADETYPE] into it (see load_new_room).
    if (play.next_screen_transition==0)
      my_fade_in(palette,5);
    else if (play.next_screen_transition==1)
      set_pallete_range(palette,0,255,0);
    else {
      /* 2.20 transition 2 ("Dissolve", new in 2.20): the dissolve routine
         is not reconstructed; the instant path is used as a stand-in. */
      set_pallete_range(palette,0,255,0);
    }
  }
  else if (evp->type==EV_IFACECLICK)
    process_interface_click(evp->data1,evp->data2);
  else quit("process_event: unknown event to process");
}

int inside_processevent=0;
void processallevents(int numev,EventHappened*evlist) {
  int dd;
  if (inside_processevent) return;
  inside_processevent++;
  for (dd=0;dd<numev;dd++) {
    process_event(&evlist[dd]);
    if (in_new_room!=0) break;
  }
  inside_processevent--;
}

// mouse cursor functions:
// set_mouse_cursor: changes visual appearance to specified cursor
// set_mouse_cursor: make cursor number cursor_number the on-screen cursor.
// anchor: orig/ac_symbols.txt set_mouse_cursor 0xa534..0xa5cb.
void set_mouse_cursor(int cursor_number) {
  mousecurs[0]=images[game.mcurs[cursor_number].pic];
  msethotspot(game.mcurs[cursor_number].hotx,game.mcurs[cursor_number].hoty);
  cur_cursor=cursor_number;
  mouse_frame=0;
  mouse_delay=0;
}

// set_default_cursor: resets visual appearance to current mode (walk, look, etc)
void set_default_cursor() {
  set_mouse_cursor(cur_mode);
  }

void find_next_enabled_cursor(int startwith) {
  int testing=startwith;
  do {
    if ((game.mcurs[testing].flags & MCF_STANDARD)==0) ;
    else if ((game.mcurs[testing].flags & MCF_DISABLED)==0)
      break;
    testing++;
    if (testing>=MAX_CURSOR) testing=0;
  } while (testing!=startwith);
  if (testing!=startwith)
    set_cursor_mode(testing);
}

// set_cursor_mode: changes mode and appearance
void set_cursor_mode(int newmode) {
  if (game.mcurs[newmode].flags & MCF_DISABLED) {
    find_next_enabled_cursor(newmode);
    return; }
  cur_mode=newmode;
  set_default_cursor();
}

void enable_cursor_mode(int modd) {
  game.mcurs[modd].flags&=~MCF_DISABLED;
  // now search the interfaces for related buttons to re-enable
  int uu,ww;
  int mod=modd | (IBACT_SETMODE << 16);
  for (uu=0;uu<numguis;uu++) {
    for (ww=0;ww<guis[uu].numcontrols;ww++) {
      if ((guis[uu].controls[ww]->leftclick)!=mod) continue;
      guis[uu].controls[ww]->flags|=IBFLG_ENABLED;
      }
    }
  }

void disable_cursor_mode(int modd) {
  game.mcurs[modd].flags|=MCF_DISABLED;
  // now search the interfaces for related buttons to kill
  int uu,ww;
  int mod=modd | (IBACT_SETMODE << 16);
  for (uu=0;uu<numguis;uu++) {
    for (ww=0;ww<guis[uu].numcontrols;ww++) {
      if ((guis[uu].controls[ww]->leftclick)!=mod) continue;
      guis[uu].controls[ww]->flags&=~IBFLG_ENABLED;
      }
    }
  if (cur_mode==modd) find_next_enabled_cursor(modd);
  }

void remove_popup_interface(int ifacenum) {
  ifacepopped=-1;
  set_default_cursor();
  game_paused--;
  if (mousey<=guis[ifacenum].popupyp)
    msetgraphpos(mousex,guis[ifacenum].popupyp+2);
  if (play.disabled_user_interface!=0)
    set_mouse_cursor(CURS_WAIT);
  if (ifacenum==mouse_on_iface) mouse_on_iface=-1;
  }

void process_interface_click(int ifce,int btn) {
  int mod=guis[ifce].controls[btn]->leftclick;
  int rtype=(mod>>16) & 0x000ffff;
  int rdata=mod & 0x000ffff;
  if (rtype==0) ;
  else if (rtype==IBACT_SETMODE)
    set_cursor_mode(rdata);
  else if (rtype==IBACT_SCRIPT)
    run_text_script_2iparam(gameinst,"interface_click",ifce+1,btn);
}

int offset_over_inv() {
  int mover=mouse_ifacebut_xoffs/(sxmult*40)+(mouse_ifacebut_yoffs/(symult*22)*play.inv_numinline);
  mover+=play.inv_top;
  if ((mover<0) | (mover>=play.inv_numorder))
    return -1;
  return play.inv_order[mover];
}

void run_event_block_inv(EventBlock*evpt,int evnt,int invn=-1,int updd=1) {
  if (updd) {
    domouse(2);
    abuf=virtual_screen;
    wputblock(0,0,screen,0);
  }
  evblockbasename="inventory%d";
  run_event_block(evpt,evnt,invn);
  if (updd) {
    abuf=screen;
    domouse(1);
  }
}

// check_controls: checks mouse & keyboard interface
void check_controls() {
  int ll;
  for (ll=0;ll<numguis;ll++) {
    if (guis[ll].popup!=POPUP_MOUSEY) continue;
    if (is_complete_overlay>0) break;  // interfaces disabled
    if (guis[ll].on==0) continue;
    if (ifacepopped==ll) continue;
    if (mousey < guis[ll].popupyp) {
      set_mouse_cursor(CURS_ARROW);
      ifacepopped=ll; game_paused++;
      break;
    }
  }
  if ((mouse_pushed_iface>=0) && (mouse_on_iface_button!=mouse_pushed_iface))
    mouse_pushed_iface=-1;
  if (mouse_pushed_iface>=0) {
    if (misbuttondown(LEFT)==0) {
      int wasonie=mouse_on_iface, wasbutdown=mouse_pushed_iface;
      mouse_pushed_iface=-1;
      if ((guis[wasonie].popup==POPUP_MOUSEY) && (ifacepopped==wasonie))
        remove_popup_interface(wasonie);
      if ((guis[wasonie].controls[wasbutdown]->flags & IBFLG_INVBOX)!=0) {
        int iit=offset_over_inv();
        if (iit>=0) {
          if (cur_mode==MODE_LOOK) run_event_block_inv(&game.invcond[iit],0,-1,0);
          if (cur_mode==MODE_USE) {
            play.usedinv=playerchar->activeinv;
            run_event_block_inv(&game.invcond[iit],3,play.usedinv,0);
          }
        }
      } else setevent(EV_IFACECLICK,wasonie,wasbutdown,0);
    }
  }
  ll=mgetbutton();
  if (ll>NONE) {
    if (mouse_on_iface>=0) {
      InterfaceElement*iep=&guis[mouse_on_iface];
      int pushedie=-1;
      for (ll=0;ll<iep->numcontrols;ll++) {
        if ((iep->controls[ll]->flags & IBFLG_ENABLED)==0) continue;
        int xoffs=iep->x+iep->controls[ll]->x;
        int yoffs=iep->y+iep->controls[ll]->y;
        if ((iep->controls[ll]->flags & IBFLG_INVBOX)!=0) {
          if (ismouseinbox(xoffs,yoffs,xoffs+iep->controls[ll]->leftclick,
                yoffs+iep->controls[ll]->rightclick)==-1) {
            pushedie=ll;
            break;
          }
        } else {
          if (ismouseinbox(xoffs,yoffs,xoffs+spritewidth[iep->controls[ll]->pic],
                yoffs+spriteheight[iep->controls[ll]->pic])==-1) {
            pushedie=ll;
            break;
          }
        }
      }
      if (pushedie>=0)
        mouse_pushed_iface=pushedie;
    }
    else {
      if (is_text_overlay>0) {
        if (game.options[OPT_NOSKIPTEXT]!=0) ;
        else remove_screen_overlay(OVER_TEXTMSG);
      }
      else if (play.disabled_user_interface!=0) ;
      else setevent(EV_TEXTSCRIPT,TS_MCLICK,ll+1,0);
    }
  }
  // check keypresses
  if (kbhit()) {
    int kgn = getch();
    if (kgn==0) kgn=getch()+300;
    if ((kgn>='a') & (kgn<='z')) kgn-=32;
//    if (kgn==367) restart_game();
    if (kgn==2) Display("numover: %d character movesped: %d, animspd: %d",numscreenover,playerchar->walkspeed,playerchar->animspeed);
    if (is_text_overlay>0) remove_screen_overlay(OVER_TEXTMSG);
    else setevent(EV_TEXTSCRIPT,TS_KEYPRESS,kgn);
  }
  int edge=-1;
  if (playerchar->x<=thisroom.left) edge=0;
  else if (playerchar->x>=thisroom.right) edge=1;
  if (playerchar->y>=thisroom.bottom) edge=2;
  else if (playerchar->y<=thisroom.top) edge=3;
  if (edge>=0)
    setevent(EV_RUNEVBLOCK,EVB_ROOM,0,edge);
}  // end check_controls

MoveList mls[60];
int fix_player_sprite(MoveList*cmls) {
  int want_horiz=1,useloop=-1;
  if (abs(fixtoi(cmls->ypermove[cmls->onstage]))>abs(fixtoi(cmls->xpermove[cmls->onstage])))
    want_horiz=0;
  if ((want_horiz==1) & (fixtoi(cmls->xpermove[cmls->onstage])>0))
    useloop=2;
  else if ((want_horiz==1) & (fixtoi(cmls->xpermove[cmls->onstage])<0))
    useloop=1;
  else if (fixtoi(cmls->ypermove[cmls->onstage])<0)
    useloop=3;
  else useloop=0;
  return useloop;
}

void update_stuff() {
  int aa;
  // update graphics for object if cycling view
  for (aa=0;aa<croom->numobj;aa++) {
    if (objs[aa].on==0) continue;
    if (objs[aa].moving>0) {
      do_movelist_move(&objs[aa].moving,&objs[aa].x,&objs[aa].y);
      }
    if (objs[aa].cycling==0) continue;
    if (objs[aa].view<0) continue;
    if (objs[aa].wait>0) { objs[aa].wait--; continue; }
    objs[aa].frame++;
    if (objs[aa].frame>=views[objs[aa].view].numframes[objs[aa].loop]) {
      if (objs[aa].cycling==ANIM_ONCE) {
        // leave it on the last frame
        objs[aa].cycling=0;
        objs[aa].frame--;
        }
      else if (objs[aa].cycling==ANIM_ONCERESET) {
        objs[aa].cycling=0;
        objs[aa].frame=0;
        }
      else objs[aa].frame=0;
    }
    ViewFrame*vfptr=&views[objs[aa].view].frames[objs[aa].loop][objs[aa].frame];
    objs[aa].num=vfptr->pic;
    objs[aa].wait=vfptr->speed+objs[aa].overall_speed;
  }
  // shadow areas
  int onwalkarea=getpixel(thisroom.walls,playerchar->x,playerchar->y);
  if (onwalkarea<0) ;
  else if (playerchar->flags & CHF_FIXVIEW) ;
  else { onwalkarea=thisroom.shadinginfo[onwalkarea];
    if (onwalkarea>0) playerchar->view=onwalkarea-1;
    else if (thisroom.options[ST_MANVIEW]==0) playerchar->view=playerchar->defview;
    else playerchar->view=thisroom.options[ST_MANVIEW]-1;
  }
  // move & animate characters
  for (aa=0;aa<game.numcharacters;aa++) {
    if (game.chars[aa].on==0) continue;
    CharacterInfo*chi=&game.chars[aa];
    if (chi->walking>0) {
      MoveList*mlp=&mls[chi->walking]; int walk;
      if ((chi->wait>0) & (game.options[OPT_ANTIGLIDE]>0)) ;
      else { walk=0;
        if (do_movelist_move(&chi->walking,&chi->x,&chi->y)==2) { walk++;
          if (walk>0) chi->loop=fix_player_sprite(&mls[chi->walking]);
        }
      }
      if (chi->frame>views[chi->view].numframes[chi->loop])
        chi->frame=1;
      if (chi->walking<1) {
        chi->wait=0;
        chi->frame=0;
      }
      else if (chi->wait>0) chi->wait--;
      else {
        chi->frame++;
        if (chi->frame>=views[chi->view].numframes[chi->loop]) {
          // end of loop, so loop back round skipping the standing frame
          chi->frame=1;
        }
        chi->wait=views[chi->view].frames[chi->loop][chi->frame].speed+chi->animspeed;
      }
    }
    else {
      if (chi->animating!=0) {
        if (chi->wait>0) { chi->wait--; continue; }
        chi->frame++;
        if (chi->frame>=views[chi->view].numframes[chi->loop]) {
          if ((chi->animating & CHANIM_REPEAT)==0) {
            chi->animating=0;
            chi->frame--;
          }
          else chi->frame=0;
        }
        chi->wait=views[chi->view].frames[chi->loop][chi->frame].speed;
        chi->wait+=(chi->animating>>8) & 0x00ff;
      }
    }
  }
  // determine if speech text should be removed
  if (play.messagetime>=0) {
    play.messagetime--;
    if (play.messagetime<1)
      remove_screen_overlay(OVER_TEXTMSG);
  }
  // update sierra-style speech
  if (face_talking>=0) {
    if (facetalkwait>0) facetalkwait--;
    else {
      facetalkframe++;
      if (facetalkframe>=views[facetalkview].numframes[0])
        facetalkframe=0;
      facetalkwait=views[facetalkview].frames[0][facetalkframe].speed+5;
      clear(screenover[face_talking].pic);
      draw_sprite(screenover[face_talking].pic,images[views[facetalkview].frames[0][facetalkframe].pic],0,0);
    }
  }
  if (play.gscript_timer>0) play.gscript_timer--;
}

char oritext[50];
void printtext(int xx,int yy,int ww, char*text) {
  char*curptr=text; char tmpm[3];
  oritext[0]=0;
  int unk=2;
  int align=0;
  char*endat=curptr+strlen(text);
  char defalign[3];
  wgtfont font=cbuttfont;

  while (1) {
    if (curptr>=endat) {
      strcpy(defalign,"$l");
      curptr=defalign;
    }
    if (curptr[0]=='@') {
      char macroname[20]; int idd=0; curptr++;
      for (idd=0;idd<20;idd++) {
        if (curptr[0]=='@') {
          macroname[idd]=0;
          curptr++;
          break;
        }
        macroname[idd]=curptr[0];
        curptr++;
      }
      macroname[idd]=0; 
      char tempo[50];
      tempo[0]=0;
      if (stricmp(macroname,"score")==0)
        sprintf(tempo,"%d",play.score);
      else if (stricmp(macroname,"totalscore")==0)
        sprintf(tempo,"%d",MAXSCORE);
      else if (stricmp(macroname,"scoretext")==0)
        sprintf(tempo,get_language_text(29),play.score,MAXSCORE);
      else if (stricmp(macroname,"gamename")==0)
        strcpy(tempo, game.gamename);
      else if (stricmp(macroname,"overhotspot")==0) {
        GetLocationName(mousex/sxmult,mousey/sxmult,tempo);
      }
      strcat(oritext,tempo);
    }
    else if (curptr[0]=='$') {
      int ctrlcode;
      int outxp;
      ctrlcode=tolower(curptr[1]); curptr+=2;
      int outyp=2;
      if (align==0)
        outxp=2;
      else if (align==1)
        outxp=ww/2-wgettextwidth(oritext,font)/2;
      else
        outxp=ww-1-wgettextwidth(oritext,font);
      wouttextxy(outxp+xx,outyp+yy,font,oritext);
      oritext[0]=0;
      if (curptr==&defalign[2]) break;
      if (ctrlcode=='c')
        align=1; // centre
      else if (ctrlcode=='l')
        align=0; // left
      else
        align=2; // right
    }
    else {
      tmpm[0]=curptr[0]; tmpm[1]=0;
      strcat(oritext,tmpm);
      curptr++;
    }
  }
}

// update_invorder: rebuild play.inv_order[] as the list of inventory items
// the player currently owns.
// anchor: orig/ac_symbols.txt update_invorder 0xd468..0xd4d5.
void update_invorder() {
  int item;
  play.inv_numorder=0;
  // Iterate through all inv items, adding them once to the list.
  for (item=0;item<game.numinvitems;item++) {
    if (playerchar->inv[item]>0) {
      play.inv_order[play.inv_numorder]=item;
      play.inv_numorder++;
    }
  }
}

void draw_interface(InterfaceElement*iep,int ienum) {
  if (iep->on==0) return;
  if (iep->bgcol<0)
    wputblock(iep->x,iep->y,images[-iep->bgcol],0);
  else {
    currentcolor=iep->bgcol;
    wbar(iep->x,iep->y,iep->x2,iep->y2);
  }
  currentcolor=iep->bordercol;
  wrectangle(iep->x,iep->y,iep->x2,iep->y2);
  if (ismouseinbox(iep->x,iep->y,iep->x2,iep->y2)==-1)
    mouse_on_iface=ienum;

  int ee,pic;
  int tdxp,tdyp,offsx,offsy;
  char err[150];
  for (ee=0;ee<iep->numcontrols;ee++) {
    pic=iep->controls[ee]->pic;
    tdxp=iep->controls[ee]->x+iep->x;
    tdyp=iep->controls[ee]->y+iep->y;
    if ((iep->controls[ee]->flags & IBFLG_INVBOX)!=0) {
      offsx=iep->controls[ee]->leftclick;
      offsy=iep->controls[ee]->rightclick;
    } else {
      if ((pic<0) || (pic>=MAX_SPRITES) || (images[pic]==NULL)) {
        sprintf(err,"interface draw error: unknown pic (if %d, but %d, pic=%d, numbut=%d)",ienum,ee,pic,iep->numcontrols);
        quit(err);
      } else {
        offsx=spritewidth[iep->controls[ee]->pic];
        offsy=spriteheight[iep->controls[ee]->pic];
      }
    }
    if (mouse_on_iface!=ienum) ;
    else if ((iep->controls[ee]->flags & IBFLG_ENABLED)==0) ;
    else if (play.disabled_user_interface!=0) ;
    else {
      if (ismouseinbox(tdxp,tdyp,tdxp+offsx-1,tdyp+offsy-1)==-1) {
        mouse_on_iface_button=ee;
        mouse_ifacebut_xoffs=mousex-tdxp;
        mouse_ifacebut_yoffs=mousey-tdyp;
        if ((mouse_pushed_iface==ee) && (iep->controls[ee]->pushpic>0))
          pic=iep->controls[ee]->pushpic;
        else if (iep->controls[ee]->overpic>0)
          pic=iep->controls[ee]->overpic;
      }
    }
    if ((iep->controls[ee]->flags & IBFLG_INVBOX)!=0) {
      if (play.inv_numdisp==0) {
        play.inv_numinline=iep->controls[ee]->leftclick/(sxmult*40);
        play.inv_numdisp=play.inv_numinline*(iep->controls[ee]->rightclick/(symult*22));
      }
      if (play.inv_numorder<0) update_invorder();
      // draw the items
      int uu,cxp=tdxp,cyp=tdyp;
      for (uu=play.inv_top;uu<play.inv_numorder;uu++) {
        if (uu>=play.inv_top+play.inv_numdisp) break;
        // draw inv graphic
        wputblock(cxp,cyp,images[game.invinfo[play.inv_order[uu]].pic],0);
        cxp+=sxmult*40;
        // go to next row when appropriate
        if ((uu-play.inv_top) % play.inv_numinline==(play.inv_numinline-1)) {
          cxp=tdxp;
          cyp+=symult*22;
        }
      }
    } else {
      int is_disabled=0;
      if (((iep->controls[ee]->flags & IBFLG_ENABLED)==0) | (play.disabled_user_interface>0))
        is_disabled=1;
      if ((is_disabled==1) & (game.options[OPT_DISABLEOFF]!=0)) ;
      else wputblock(tdxp,tdyp,images[pic],0);
      if ((is_disabled==1) & (game.options[OPT_DISABLEOFF]==0)) {
        int wid,hit;
        for (wid=0;wid<images[pic]->w;wid++) { // grid pattern
          for (hit=wid%2;hit<images[pic]->h;hit+=2)
            putpixel(abuf,tdxp+wid,tdyp+hit,16);
        }
      }
    }
  }

  wgtfont fnt;
  int outxp,outyp;
  if (iep->vtext[0]!=0) {
    fnt=cbuttfont;
    outxp=iep->vtextxp+iep->x;
    outyp=iep->vtextyp+iep->y;
    int textwid=wgettextwidth(iep->vtext,fnt);
    if (iep->vtextalign==VTA_CENTRE)
      outxp-=textwid/2;
    if (iep->vtextalign==VTA_RIGHT)
      outxp-=textwid;
    wtextcolor(iep->fgcol);
    wtexttransparent(TEXTFG);
    printtext(outxp,outyp,iep->x2-iep->x,iep->vtext);
  }
}

void sort_out_walk_behinds(block sprit,int xx,int yy,int basel) {
  int ee,rr,tmm;
  for (ee=0;ee<sprit->w;ee++) {
    for (rr=0;rr<sprit->h;rr++) {
      tmm = getpixel(thisroom.object,ee+xx,rr+yy);
      if (tmm<1) continue;
      if (thisroom.objyval[tmm]<=basel) continue;
      _putpixel(sprit,ee,rr,_getpixel(thisroom.bscene,ee+xx,rr+yy));
    }
  }
}

void clear_sprite_list() {
  sprlistsize=0;
}

void add_to_sprite_list(block spp,int xx,int yy,int basel) {
  sprlist[sprlistsize].pic=spp;
  sprlist[sprlistsize].baseline=basel;
  sprlist[sprlistsize].x=xx;
  sprlist[sprlistsize].y=yy;
  sprlistsize++;
  if (sprlistsize>=MAX_SPRITES_ON_SCREEN-1)
    quit("ad_to_sprite_list: roo many sprite added");
}

void draw_sprite_list() {
  char sprs[40];
  int baselines[40];
  int ee,spr,ii,rr;
  for (ee=0;ee<40;ee++) {
    sprs[ee]=-1;
    baselines[ee]=9999;
  }
  for (ee=0;ee<sprlistsize;ee++) {
    for (ii=0;ii<sprlistsize;ii++) {
      if (sprlist[ee].baseline<baselines[ii]) {
        for (rr=sprlistsize-2;rr>=ii;rr--) {
          sprs[rr+1]=sprs[rr];
          baselines[rr+1]=baselines[rr];
        }
        sprs[ii]=ee;
        baselines[ii]=sprlist[ee].baseline;
        break;
      }
    }
  }
  for (ee=0;ee<sprlistsize;ee++) {
    spr=sprs[ee];
    wputblock(sprlist[spr].x,sprlist[spr].y,sprlist[spr].pic,1);
  }
}

// draw_screen_background: draws the background scene, all the interfaces
// and objects; basically, the entire screen
void draw_screen_background() {
  int aa,zoom_level,widd,hitt;
  int onarea,sppic;
  int atxp,atyp;
  if (is_complete_overlay!=0) return;
  if ((thisroom.width>320) | (thisroom.height>200)) {
    offsetx=playerchar->x*sxmult-scrnwid/2;
    offsety=playerchar->y*symult-scrnhit/2;
    if (offsetx<0) offsetx=0;
    if (offsety<0) offsety=0;
    if (offsetx+scrnwid>thisroom.width*sxmult)
      offsetx=thisroom.width*sxmult-scrnwid;
    if (offsety+scrnhit>thisroom.height*symult)
      offsety=thisroom.height*symult-scrnhit;
  }
  wputblock(-offsetx,-offsety,thisroom.ebscene[play.bg_frame],0);
  clear_sprite_list();
  if ((debug_flags & DBG_NOOBJECTS)==0) {
    int useindx;
    // draw objects
    for (aa=0;aa<croom->numobj;aa++) {
      if (objs[aa].on==0) continue;
      useindx=aa;
      if (actsps[useindx]!=NULL) wfreeblock(actsps[useindx]);
      atxp=objs[aa].x*sxmult-offsetx;
      atyp=objs[aa].y*symult-spriteheight[objs[aa].num]-offsety;
      actsps[useindx]=wallocblock(spritewidth[objs[aa].num],spriteheight[objs[aa].num]);
      clear(actsps[useindx]);
      draw_sprite(actsps[useindx],images[objs[aa].num],0,0);
      sort_out_walk_behinds(actsps[useindx],atxp+offsetx,atyp+offsety,objs[aa].y);
      add_to_sprite_list(actsps[useindx],atxp,atyp,(thisroom.objbaseline[aa]<1)?objs[aa].y:thisroom.objbaseline[aa]);
    }
    // draw characters
    for (aa=0;aa<game.numcharacters;aa++) {
      if (game.chars[aa].on==0) continue;
      if (game.chars[aa].room!=displayed_room) continue;
      useindx=aa+MAX_INIT_SPR;
      if (actsps[useindx]!=NULL) wfreeblock(actsps[useindx]);
      CharacterInfo*chin=&game.chars[aa];
      sppic=views[chin->view].frames[chin->loop][chin->frame].pic;
      onarea=getpixel(thisroom.walls,chin->x,chin->y);
      if (onarea==0) {
        // the path finder sometimes slightly goes into non-walkable areas;
        // so check for scaling in adjacent pixels
        const int TRYGAP=2;
        onarea=getpixel(thisroom.walls,chin->x+2,chin->y);
        if (onarea==0) onarea=getpixel(thisroom.walls,chin->x-2,chin->y);
        if (onarea==0) onarea=getpixel(thisroom.walls,chin->x,chin->y+2);
        if (onarea==0) onarea=getpixel(thisroom.walls,chin->x,chin->y-2);
      }
      zoom_level=100;
      if (chin->flags & CHF_MANUALSCALING) ;
      else if ((onarea>=0) & (onarea<MAX_WALK_AREAS)) {
        zoom_level=thisroom.walk_area_zoom[onarea]+100;
      }
      if (zoom_level!=100) {
        // it needs to be stretched, so calculate the new dimensions
        widd=(spritewidth[sppic]*zoom_level)/100;
        hitt=(spriteheight[sppic]*zoom_level)/100;
        atxp=(chin->x*sxmult)-offsetx-(widd/2);
        atyp=(chin->y*symult)-hitt-offsety;
        actsps[useindx]=wallocblock(widd,hitt);
        clear(actsps[useindx]);
        stretch_sprite(actsps[useindx],images[sppic],0,0,widd,hitt);
        sort_out_walk_behinds(actsps[useindx],atxp+offsetx,atyp+offsety,chin->y);
      }
      else {
        // draw at original size, so just use the sprite width and height
        atxp=(chin->x*sxmult)-offsetx-(spritewidth[sppic]/2);
        atyp=(chin->y*symult)-spriteheight[sppic]-offsety;
        actsps[useindx]=wallocblock(spritewidth[sppic],spriteheight[sppic]);
        clear(actsps[useindx]);
        draw_sprite(actsps[useindx],images[sppic],0,0);
        sort_out_walk_behinds(actsps[useindx],atxp+offsetx,atyp+offsety,chin->y);
      }
      add_to_sprite_list(actsps[useindx],atxp,atyp,chin->y);
      chin->actx=atxp+offsetx;
      chin->acty=atyp+offsety;
    }
    if ((debug_flags & DBG_NODRAWSPRITES)==0) {
      draw_sprite_list();
    }
  }
  // draw interfaces
  mouse_on_iface_button=-1;
  if ((debug_flags & DBG_NOIFACE)==0) {
    for (aa=0;aa<numguis;aa++) {
      if (guis[aa].popup==POPUP_MOUSEY) continue;
      draw_interface(&guis[aa],aa);
    }
  }
}

void draw_topbar() {
  int gg;
  for (gg=0;gg<numscreenover;gg++) {
    wputblock(screenover[gg].x,screenover[gg].y,screenover[gg].pic,1);
  }
  if ((ifacepopped>=0) & (is_complete_overlay==0)) {
    draw_interface(&guis[ifacepopped],ifacepopped);
    int wasoniface=ifacepopped;
    if (mousey>guis[ifacepopped].y2) ifacepopped=-1;
    if (ifacepopped==-1) remove_popup_interface(wasoniface);
  }
}

// update_screen: copies the contents of the virtual screen to the actual
// screen, and draws the mouse cursor on.
void update_screen() {
  // update animating mouse cursor
  if (game.mcurs[cur_cursor].view>=0) {
    mgetgraphpos();
    // only on mousemove, and it's not moving
    if (((game.mcurs[cur_cursor].flags & MCF_ANIMMOVE)!=0) &&
      (mousex==lastmx) && (mousey==lastmy)) ;
    else if (mouse_delay>0) mouse_delay--;
    else {
      int viewnum=game.mcurs[cur_cursor].view;
      int frame=0;
      mouse_frame++;
      if (mouse_frame>=views[viewnum].numframes[frame])
        mouse_frame=0;
      mousecurs[0]=images[views[viewnum].frames[frame][mouse_frame].pic];
      mouse_delay=views[viewnum].frames[frame][mouse_frame].speed+5;
    }
    lastmx=mousex; lastmy=mousey;
  }

  int mwasatx=mousex,mwasaty=mousey;
  domouse(1);
  abuf=screen;
  wputblock(0,0,virtual_screen,0);
  wsetscreen(virtual_screen);
  domouse(2);
  moffsx=offsetx+mousex;
  moffsy=offsety+mousey;
  if ((mwasatx!=mousex) | (mwasaty!=mousey)) {
    int onhs=getpixel(thisroom.lookat,moffsx/sxmult,moffsy/symult);
    setevent(EV_RUNEVBLOCK,EVB_HOTSPOT,onhs,6);
  }
}

void atexit_handler() {
  if (proper_exit==0) {
    sprintf(pexbuf,"\nError: the program has exited without requesting it.\n"
      "Program pointer: %+03d  (write this number down), ACI version " ACI_VERSION_TEXT "\n"
      "If you see a list of numbers above, please write them down and contact\n"
      "Chris Jones. Otherwise, note down any other information displayed.\n",
      our_eip);
    DisplayAlert(pexbuf);
  }
}

// quit - exits the engine, shutting down everything gracefully
// The parameter is the message to print. If this message begins with
// an '!' character, then it is printed as a "contact game author" error.
// If it begins with a '|' then it is treated as a "thanks for playing" type
// message. If it begins with anything else, it is treated as an internal
// error.
void quit(char*quitmsg) {
#ifndef WINDOWS_VERSION
  set_gfx_mode(GFX_TEXT,80,25,0,0);
#endif
  allegro_exit();

  if (quitmsg[0]=='|') ; //quitmsg++;
  else if (quitmsg[0]=='!') { 
    quitmsg++;
    DisplayAlert(
      "An error has occured. Please contact the game author for support, as this\n"
      "problem is caused by the game rather than the interpreter.\n"
      "(ACI version " ACI_VERSION_TEXT ")\n\nError: "
    );
  }
  else {
    DisplayAlert(
      "An internal error has occured. Please note down the following information.\n"
      "If the problem persists, contact Chris Jones.\n"
      "(ACI version " ACI_VERSION_TEXT ")\n\nError: "
    );
  }

  if (quitmsg[0]=='|') ;
  else {
    sprintf(pexbuf,"%s\n",quitmsg);
    DisplayAlert(pexbuf);
  }

#ifndef WINDOWS_VERSION
  if (play.debug_mode!=0)
    printf("Average fps: %d\n",fps);
#endif

  remove("agssave.999");
  system("del ~ac*.tmp");
  proper_exit=1;
  exit(3);
}

void setup_sierra_interface() {
  int rr; InterfaceElement*iep;
  // 2.20: the GUI array is allocated once (20 elements of 0x184 = 0x1e50).
  numguis=2;
  guis=(InterfaceElement*)malloc(sizeof(InterfaceElement)*MAX_GUIS);
  memset(guis,0,sizeof(InterfaceElement)*MAX_GUIS);
  iep=&guis[0];
  // top status bar
  iep->numcontrols=0;
  strcpy(iep->vtext,"@SCORETEXT@$r$@GAMENAME@");
  iep->vtextxp=2; iep->vtextyp=1;
  iep->vtextalign=VTA_LEFT;
  iep->x=0; iep->y=0;
  iep->x2=319; iep->y2=13;
  iep->popup=POPUP_NONE;
  iep->bordercol=0;
  iep->fgcol=0; iep->bgcol=8;
  // top popup panel
  iep=&guis[1];
  iep->popup=POPUP_MOUSEY; iep->popupyp=13;
  iep->x=0; iep->y=14;
  iep->x2=319; iep->y2=iep->y+32;
  iep->vtext[0]=0;
  iep->bordercol=8;
  iep->bgcol=8; iep->fgcol=15;
  iep->numcontrols=10;
  for (rr=0;rr<iep->numcontrols;rr++) {
    // 2.20: control objects are heap objects reached through controls[]
    iep->controls[rr]=(InterfaceButton*)malloc(sizeof(InterfaceButton));
    iep->controls[rr]->set(rr*32,0,rr+2043,0,0);
  }
  // default palette usage
  for (rr=0;rr<42;rr++) game.paluses[rr]=PAL_GAMEWIDE;
  for (rr=42;rr<256;rr++) game.paluses[rr]=PAL_BACKGROUND;
}

int load_game_file() {
  int ee;

  FILE*iii=clibfopen("ac2game.dta","rb");
  if (iii==NULL) return -1;

  our_eip=-16;
  char teststr[31];
  teststr[30]=0;
  fread(&teststr[0],30,1,iii);
  int filever=getw(iii);
  if (filever!=7) {
    fclose(iii);
    return -2;
  }
  fread(&game,sizeof(GameStruct),1,iii);

  // skip script source
  int cscriptsize=getw(iii);
  fseek(iii,cscriptsize,SEEK_CUR);

  cscriptsize=getw(iii);
  our_eip=-15;
  compiled_script=(scScript)malloc(cscriptsize+5);
  fread(compiled_script,cscriptsize,1,iii);

  views=(ViewStruct*)malloc(sizeof(ViewStruct)*game.numviews+20);
  fread(&views[0],sizeof(ViewStruct),game.numviews,iii);

  // skip sprites folders data
  cscriptsize=getw(iii);
  fseek(iii,cscriptsize*sizeof(SpritesFolder),SEEK_CUR);

  our_eip=-14;
  game.chars=(CharacterInfo*)calloc(1,sizeof(CharacterInfo)*game.numcharacters+5);
  fread(&game.chars[0],sizeof(CharacterInfo),game.numcharacters,iii);

  for (ee=0;ee<MAXGLOBALMES;ee++) {
    if (game.messages[ee]==NULL) continue;
    game.messages[ee]=(char*)malloc(500);
    fgetstring(game.messages[ee],iii);
  }

  our_eip=-13;
  dialog=(DialogTopic*)malloc(sizeof(DialogTopic)*game.numdialog+5);
  fread(&dialog[0],sizeof(DialogTopic),game.numdialog,iii);
  for (ee=0;ee<game.numdialog;ee++) {
    if (dialog[ee].optionscripts!=NULL) {
      dialog[ee].optionscripts=(unsigned char*)malloc(dialog[ee].codesize+10);
      fread(&dialog[ee].optionscripts[0],dialog[ee].codesize,1,iii);
    }
    // skip dialog source
    fseek(iii,getw(iii),SEEK_CUR);
  }

  our_eip=-12;
  for (ee=0;ee<game.numdlgmessage;ee++) {
    messages[ee]=(char *)malloc(200);
    fgetstring(messages[ee],iii);
  }

  fclose(iii);

  if (game.numfonts==0) return -2;

  our_eip=-11;
  for (ee=0;ee<game.numcharacters;ee++) {
    game.chars[ee].walking=0;
    game.chars[ee].animating=0;
  }

  for (ee=0;ee<numguis;ee++) {
    if (guis[ee].popup==POPUP_SCRIPT) guis[ee].on=0;
    else guis[ee].on=1;
  }

  our_eip=-21;
  scAdd_External_Symbol("character",&game.chars[0]);
  playerchar=&game.chars[game.playercharacter];
  scAdd_External_Symbol("player",playerchar);
  gameinst = (scInstance*)scCreate_Instance(compiled_script,"");
  if (gameinst == NULL) return -3;

  our_eip=-22;
  char filnm[20];
  for (ee=0;ee<game.numfonts;ee++) {
    sprintf(filnm,"agsfnt%d.wfn",ee);
    fonts[ee]=wloadfont(filnm);
    // actual font not found, try font 0 instead
    if (fonts[ee]==NULL) fonts[ee]=wloadfont("agsfnt0.wfn");
  }
  usetup.textheight=wgettextheight("ZHwypqhkilIK",fonts[0])+1;

  return 0;
}

void poll_mp3() {
  if (libamp_loaded!=0) {
    if (amp_decode()<0) {
      unload_amp();
      libamp_loaded=0;
    }
  }
}

void do_corner(int sprn,int xx1,int yy1,int typx,int typy) {
  if (sprn<0) return;
  block pic=images[sprn];
  wputblock(xx1+typx*spritewidth[sprn],yy1+typy*spriteheight[sprn],pic,0);
}

void draw_button_background(int xx1,int yy1,int xx2,int yy2,InterfaceElement*iep) {
  if (iep==NULL) {  // standard window
    rectfill(abuf,xx1,yy1,xx2,yy2,15);
    rect(abuf,xx1,yy1,xx2,yy2,0);
    }
  else {
    if (iep->bgcol>=0) wsetcolor(iep->bgcol);
    else wsetcolor(0); // black backrgnd behind picture
    wbar(xx1,yy1,xx2,yy2);
    if (iep->bgcol<0)
      wputblock(xx1,yy1,images[-iep->bgcol],0);
    int uu;
    for (uu=yy1;uu<=yy2;uu+=spriteheight[iep->controls[4]->pic]) {
      do_corner(iep->controls[4]->pic,xx1,uu,-1,0);   // left side
      do_corner(iep->controls[5]->pic,xx2+1,uu,0,0);  // right side
      }
    for (uu=xx1;uu<=xx2;uu+=spritewidth[iep->controls[6]->pic]) {
      do_corner(iep->controls[6]->pic,uu,yy1,0,-1);  // top side
      do_corner(iep->controls[7]->pic,uu,yy2+1,0,0); // bottom side
      }
    do_corner(iep->controls[0]->pic,xx1,yy1,-1,-1);  // top left
    do_corner(iep->controls[1]->pic,xx1,yy2+1,-1,0);  // bottom left
    do_corner(iep->controls[2]->pic,xx2+1,yy1,0,-1);  //  top right
    do_corner(iep->controls[3]->pic,xx2+1,yy2+1,0,0);  // bottom right
    }
  }

char lines[MAXLINE][100];
int numlines=0,longestline=0;
void break_up_text_into_lines(int wii,int fonnt,char *todis) {
  char*theline=todis;
  char*win=todis;
  numlines=0;
  int done=0;
  while (done==0) {
    if (win[0]=='[') {
      win[0]=0; strcpy(lines[numlines],theline);
      win[0]='['; numlines++;
      if (numlines>=MAXLINE)
        quit("!Display: message takes up too many lines");
      theline=&win[1];
    }
    if ((win[0]==0) | (win[0]==' ')) {
      if (win[0]==0) done=1;
      int chr=win[0]; win[0]=0;
      int cutline=0;
      if (wgettextwidth(theline,fonts[fonnt])>=wii) cutline=1;
      if (chr=='[') cutline=1;
      if (cutline) {
        if (!done) win[0]=' ';
        int rr=-1;
        while (win[rr]!=' ') {
          rr--;
          if (rr<-(int)strlen(theline))
            quit("!Display: single word longer than window width");
        }
        win[rr]=0; strcpy(lines[numlines],theline);
        numlines++;
        if (numlines>=MAXLINE)
          quit("!Display: message takes up too many lines");
        win[rr]=' ';
        theline=&win[rr+1];
        win=&theline[-1];
      }
      if (done==0) win[0]=chr;
      if (done==1) {
        strcpy(lines[numlines],theline);
        numlines++;
      }
    }
    win++;
  }
  longestline=0;
  int rr;
  for (rr=0;rr<numlines;rr++) {
    if (wgettextwidth(lines[rr],fonts[fonnt])>longestline)
      longestline=wgettextwidth(lines[rr],fonts[fonnt]);
  }
}

void ensure_text_valid(char*text) {
  while (text[0]!=0) {
    if ((unsigned char)text[0]>126)
      quit("!Display: Message contains invalid characters (ASCII >= 127)");
    text++;
  }
}

void _display_at(int xx,int yy,int wii,char*todis,int blocking,int asspch) {
  int usingfont=FONT_NORMAL;
  if (asspch) usingfont=FONT_SPEECHBACK;
  ensure_text_valid(todis);
  break_up_text_into_lines(wii-6,usingfont,todis);
  int texthit = wgettextheight("ZHwypqhkilIK",fonts[usingfont]);
  if (yy<0) yy=(scrnhit/2-(numlines*texthit)/2)-3;
  if (longestline<wii-6) wii=longestline+6;
  if (xx<-1) { xx=(-xx)-wii/2;
    if (xx<0) xx = 0;
    if (xx+wii>=scrnwid)
      xx=scrnwid-wii;
  }
  else if (xx<0) xx=scrnwid/2-wii/2;
  wtextcolor(15);
  remove_screen_overlay(OVER_TEXTMSG);
  int ee;
  block screenop=create_bitmap(wii,numlines*texthit+6);
  wsetscreen(screenop); clear(screenop);
  clear_to_color(abuf,0);
  if (asspch) {
    for (ee=0;ee<numlines;ee++) {
      int ttxp=wii/2 - wgettextwidth(lines[ee],fonts[usingfont])/2;
      int ttyp=ee*texthit+3;
      if (game.fontoutline[usingfont]>=0) {
        wtextcolor(16);
        wgtprintf(ttxp,ttyp,fonts[game.fontoutline[usingfont]],lines[ee]);
      }
      wtextcolor(asspch);
      wgtprintf(ttxp,ttyp,fonts[usingfont],lines[ee]);
    }
  }
  else {
    if (game.options[OPT_TWCUSTOM]==0) {
      draw_button_background(0,0,abuf->w-1,abuf->h-1,NULL);
      wtextcolor(0);
      for (ee=0;ee<numlines;ee++)
        wgtprintf(3,ee*texthit+3,fonts[usingfont],lines[ee]);
    }
    else {
      int ifnum=game.options[OPT_TWCUSTOM]-1;
      int tbnum=guis[ifnum].controls[0]->pic;
      wii+=spritewidth[tbnum]*2;
      xx-=spritewidth[tbnum];
      yy-=spriteheight[tbnum];
      wfreeblock(screenop);
      screenop=create_bitmap(wii,numlines*texthit+6+spriteheight[tbnum]*2);
      clear(screenop); wsetscreen(screenop);
      int xoffs=spritewidth[tbnum];
      int yoffs=spriteheight[tbnum];
      draw_button_background(xoffs,yoffs,(abuf->w-xoffs)-1,(abuf->h-yoffs)-1,&guis[ifnum]);
      wtextcolor(guis[ifnum].fgcol);
      for (ee=0;ee<numlines;ee++)
        wgtprintf(xoffs+3,yoffs+3+ee*texthit,fonts[usingfont],lines[ee]);
    }
  }
  add_screen_overlay(xx,yy,OVER_TEXTMSG,screenop);
  wsetscreen(virtual_screen);
  if (blocking) {
    write_screen();
    wputblock(xx,yy,screenop,0);
    remove_screen_overlay(OVER_TEXTMSG);
    domouse(1);
    while (1) {
      domouse(0);
      poll_mp3();
      if (mgetbutton()>NONE) break;
      if (kbhit()) {
        getch();
        break;
      }
    }
    domouse(2);
    cremovemenu();
  }
  else {
    do_main_cycle(UNTIL_NOOVERLAY,0);
  }
  play.messagetime=-1;
}

void DisplayAt(int xxp,int yyp,int widd,char*texx, ...) {
  char displbuf[300];
  va_list ap;
  va_start(ap,texx);
  vsprintf(displbuf,texx,ap);
  va_end(ap);
  xxp*=sxmult;
  yyp*=symult;
  widd*=sxmult;
  if (widd<1) widd=scrnwid/2;
  if (xxp<0) xxp=scrnwid/2-widd/2;
  _display_at(xxp,yyp,widd,displbuf,1,0);
  }

#define CHANIM_SPEED 5
void DisplaySpeech(char*texx,int askip,int aschar) {
  if (askip!=0)
    play.messagetime=(strlen(texx)/play.text_speed+1)*frames_per_second;
  int textcol=(game.chars[aschar].flags & OCHF_SPEECHCOL) >> OCHF_SPEECHCOLSHIFT;
  textcol&=0xff;
  int widd=scrnwid/2+scrnwid/4;
  int tdxp=-1,tdyp=-1;
  int oldview=-1;
  block closeupface=NULL;
  if (game.chars[aschar].room==displayed_room) {
    tdxp=game.chars[aschar].x*sxmult-offsetx;
    if (tdxp<2) tdxp=2;
    int sppic=views[game.chars[aschar].view].frames[game.chars[aschar].loop][game.chars[aschar].frame].pic;
    tdyp=game.chars[aschar].y*symult-spriteheight[sppic]-offsety-25;
    if (tdyp<5) tdyp=5;
    tdxp=-tdxp;  // tell it to centre it
    if ((game.chars[aschar].talkview>=0) && (game.options[OPT_SPEECHTYPE]==1)) {
      // Sierra-style close-up portrait
      int bigx=0,bigy=0,kk;
      ViewStruct*viptr=&views[game.chars[aschar].talkview];
      for (kk=0;kk<viptr->numframes[0];kk++) {
        int tw=spritewidth[viptr->frames[0][kk].pic];
        if (tw>bigx) bigx=tw;
        tw=spriteheight[viptr->frames[0][kk].pic];
        if (tw>bigy) bigy=tw;
      }
      closeupface=create_bitmap(bigx+1,bigy+1);
      clear(closeupface);
      draw_sprite(closeupface,images[viptr->frames[0][0].pic],0,0);
      face_talking=add_screen_overlay(10,20,OVER_PICTURE,closeupface);
      facetalkframe=0;
      facetalkwait=viptr->frames[0][0].speed+5;
      facetalkview=game.chars[aschar].talkview;
      tdxp=bigx+15; tdyp=23;
      if (widd>scrnwid-5-tdxp)
        widd=scrnwid-5-tdxp;
    }
    else if (game.chars[aschar].talkview>=0) {
      // Lucasarts-style speech
      oldview=game.chars[aschar].view;
      game.chars[aschar].animating=(1 | CHANIM_REPEAT | (CHANIM_SPEED << 8));
      game.chars[aschar].view=game.chars[aschar].talkview;
      game.chars[aschar].frame=0;
      game.chars[aschar].flags|=CHF_FIXVIEW;
    }
  }
  _display_at(tdxp,tdyp,widd,texx,0,textcol);
  if (closeupface!=NULL)
    remove_screen_overlay(OVER_PICTURE);
  face_talking=-1;
  if (oldview>=0) {
    game.chars[aschar].flags&=(~CHF_FIXVIEW);
    game.chars[aschar].view=oldview;
    game.chars[aschar].animating=0;
    game.chars[aschar].frame=0;
  }
}

void Display(char*texx, ...) {
  char displbuf[340];
  va_list ap;
  va_start(ap,texx);
  vsprintf(displbuf,texx,ap);
  va_end(ap);
  if (game.options[OPT_ALWAYSSPCH])
    DisplaySpeech(displbuf,1,game.playercharacter);
  else
    _display_at(-1,-1,scrnwid/2+scrnwid/4,displbuf,1,0);
}

void __sc_displayspeech(int chid,char *texx)
{
  if ((chid<0) || (chid>=game.numcharacters))
    quit("!DisplaySpeech: invalid character specified");
  DisplaySpeech(texx,1,chid);
}

void DisplayMessage(int msnum) {
  if (msnum>=500) { //quit("global message requseted, nto yet supported");
    if (game.messages[msnum-500]==NULL)
      quit("!DisplayGlobalMessage: message not exist");
    Display(game.messages[msnum-500]);
    return;
  }
  else {
    if (msnum>=thisroom.nummes)
      quit("!DisplayMessage: Invalid message number to display");
    int repeatloop=1;
    while (repeatloop) {
      if (thisroom.msgi[msnum].displayas>0) {
        DisplaySpeech(thisroom.message[msnum],
          thisroom.msgi[msnum].flags & MSG_TIMELIMIT,
          thisroom.msgi[msnum].displayas-1);
      }
      else Display(thisroom.message[msnum]);
      if (thisroom.msgi[msnum].flags & MSG_DISPLAYNEXT) {
        msnum++;
        repeatloop=1;
      }
      else repeatloop=0;
    }
  }
}

void CaptureScreen(int clr) {
  remove_screen_overlay(OVER_COMPLETE);
  block screenop=wallocblock(scrnwid,scrnhit);
  if (clr==0) clr=16;
  clear_to_color(screenop,clr);
  add_screen_overlay(0,0,OVER_COMPLETE,screenop);
}

void EndCapture() {
  if (is_complete_overlay==0)
    quit("!EndCapture: The screen is not currently captured.");
  remove_screen_overlay(OVER_COMPLETE);
}

void CapturedPrint(int xx,int yy,char*texx,...) {
  char displbuf[300];
  if (is_complete_overlay==0)
    quit("!CapturedPrint: The screen is not currently captured.");
  xx*=sxmult; yy*=symult;
  va_list ap;
  va_start(ap,texx);
  vsprintf(displbuf,texx,ap);
  va_end(ap);
  int aa;
  for (aa=0;aa<numscreenover;aa++) {
    if (screenover[aa].type==OVER_COMPLETE) {
      wsetscreen(screenover[aa].pic);
      break;
    }
  }
  wtexttransparent(TEXTFG);
  wtextcolor(16);
  wouttextxy(xx,yy,cbuttfont,displbuf);
  wsetscreen(virtual_screen);
}

int SaveScreenShot(char*namm) {
  if (save_bitmap(namm,virtual_screen,palette)!=0)
    return 0; // failed
  return 1;  // successful
}

void SetObjectView(int obn,int vii) {
  if (!is_valid_object(obn)) quit("!SetObjectView: invalid object number specified");
  vii--;
  if (vii>=game.numviews) quit("!SetObjectView: invalid view number used");
  objs[obn].view=vii;
  objs[obn].frame=0;
  objs[obn].loop=0;
  objs[obn].cycling=0;
  objs[obn].num=views[vii].frames[0][0].pic;
  }

void SetObjectFrame(int obn,int viw,int lop,int fra) {
  if (!is_valid_object(obn)) quit("!SetObjectFrame: invalid object number specified");
  viw--;
  if (viw>=game.numviews) quit("!SetObjectFrame: invalid view number used");
  if (lop>=views[viw].numloops) quit("!SetObjectFrame: invalid loop number used");
  objs[obn].view=viw;
  objs[obn].frame=fra;
  objs[obn].loop=lop;
  objs[obn].cycling=0;
  objs[obn].num=views[viw].frames[lop][fra].pic;
  }

void AnimateCharacter(int chh,int loopn,int sppd,int rept) {
  CharacterInfo*ci;
  if (chh==MANOBJNUM) ci=playerchar;
  else ci=&game.chars[chh-100];
  ci->walking=0;
  ci->animating=1;
  if (rept) ci->animating|=CHANIM_REPEAT;
  ci->animating|=((sppd << 8) & 0xff00);
  ci->loop=loopn;
  ci->frame=0;
  ci->wait=sppd+views[ci->view].frames[loopn][0].speed;
  }

void AnimateObject(int obn,int loopn,int spdd,int rept) {
  if (objs[obn].view<0) quit("!AnimateObject: object has not been assigned a view");
  if (obn>=MANOBJNUM) {
    AnimateCharacter(obn,loopn,spdd,rept);
    return;
  }
  if (!is_valid_object(obn))
    quit("!AnimateObject: invalid object number specified");
  objs[obn].cycling=rept+1;
  objs[obn].loop=loopn;
  objs[obn].frame=0;
  objs[obn].overall_speed=spdd;
  objs[obn].wait=spdd+views[objs[obn].view].frames[loopn][0].speed;
  }

void ObjectOff(int obn) {
  if (!is_valid_object(obn)) quit("!ObjectOff: invalid object specified");
  objs[obn].on=0;
  }

void ObjectOn(int obn) {
  if (!is_valid_object(obn)) quit("!ObjectOn: invalid object specified");
  objs[obn].on=1;
  }

void SetObjectGraphic(int obn,int slott) {
  if (!is_valid_object(obn)) quit("!SetObjectGraphic: invalid object specified");
  objs[obn].num=slott;
  objs[obn].cycling=0;
  }

int AreCharObjColliding(int charid,int objid) {
  if (!is_valid_object(objid))
    quit("!AreCharObjColliding: invalid object number");
  if ((charid<0) | (charid>=game.numcharacters))
    quit("!AreCharObjColliding: invalid character");

  CharacterInfo *chin=&game.chars[charid];
  if (chin->room!=displayed_room) return 0;

  int sppic=views[chin->view].frames[chin->loop][chin->frame].pic;
  int w1=spritewidth[sppic]/sxmult;
  int h1=spriteheight[sppic]/symult;
  int o1x=objs[objid].x;
  int o1y=objs[objid].y-spriteheight[objs[objid].num]/symult;
  int o2x=chin->x-w1/2;
  int o2y=chin->y-5;

  if ((o2x>=o1x-w1) &&
      (o2x<=o1x+spritewidth[objs[objid].num]/sxmult) &&
      (o2y>=o1y-h1) &&
      (o2y<=o1y+spriteheight[objs[objid].num]/symult))
    return 1;
  return 0;
}

int AreObjectsColliding(int obj1,int obj2) {
  if ((!is_valid_object(obj1)) | (!is_valid_object(obj2)))
    quit("!AreObjectsColliding: invalid object specified");
  int y1=objs[obj1].y-spriteheight[objs[obj1].num]/symult;
  int y2=objs[obj2].y-spriteheight[objs[obj2].num]/symult;
  if (objs[obj2].x>=(objs[obj1].x-spritewidth[objs[obj2].num]/sxmult)
    && (objs[obj2].x<=(objs[obj1].x+spritewidth[objs[obj1].num]/sxmult))
    && (y2>=(y1-spriteheight[objs[obj2].num]/symult))
    && (y2<=(y1+spriteheight[objs[obj1].num]/symult))) ;
  else return 0;
  return 1;
}

char bname[40],bne[40];
char* make_ts_func_name(char*base,int iii,int subd) {
  sprintf(bname,base,iii);
  sprintf(bne,"%s_%c",bname,subd+'a');
  return &bne[0];
}

// FLIC player start
block fli_buffer;
short fliwidth,fliheight;
int canabort=0;
int fli_callback() {
  stretch_blit(fli_buffer,screen,0,0,fliwidth,fliheight,0,0,scrnwid,scrnhit);
  if (kbhit()) {
    if ((getch()==27) && (canabort==1))
      return 1;
  }
  return 0;
}

void play_flc_file(int numb,int playflags) {
  color oldpal[256];
  wreadpalette(0,255,oldpal);
  canabort=playflags;
  char flicnam[20]; sprintf(flicnam,"flic%d.flc",numb);
  FILE*iii=clibfopen(flicnam,"rb");
  if (iii==NULL) { sprintf(flicnam,"flic%d.fli",numb);
    iii=clibfopen(flicnam,"rb"); }
  if (iii==NULL) {
    quit("!FLIC animation not found");
    }
  fseek(iii,8,SEEK_CUR);
  fread(&fliwidth,2,1,iii);
  fread(&fliheight,2,1,iii);
  fclose(iii);
  fli_buffer=create_bitmap(640,400); //scrnwid,scrnhit);
  if (fli_buffer==NULL) quit("Not enough memory to play animation");
  clear(screen);
  if (play_fli(flicnam,fli_buffer,0,fli_callback)==FLI_ERROR)
    quit("FLI/FLC animation play error");
  wfreeblock(fli_buffer);
  wsetpalette(0,255,oldpal);
}
// FLIC player end

SAMPLE*soundfx=NULL;
// 2.06: WAV background music sample (BSS 0xc2438). The spelling "wavptr" is
// descriptive/provisional - the 2.06 binary has no symbol for this global.
SAMPLE*wavptr=NULL;
void play_sound(char*val1) {
  if (soundfx!=NULL) destroy_sample(soundfx);
  soundfx=load_sample(val1);
  if (soundfx==NULL) {
    char err[50];
    sprintf(err,"!Sound sample load failure: '%s'",val1);
    quit(err);
  }
  play_sample(soundfx,255,128,1000,0);
}

void play_audio_clip_by_index(int indx) {
  if (indx>=1000) {
    newmusic(indx-1000);
    return;
  }
  if ((debug_flags & DBG_NOSFX)!=0) return;
  char sndnam[20];
  sprintf(sndnam,"sound%d.wav",indx);
  PACKFILE*sndfil=pack_fopen(sndnam,"rb");
  if (sndfil==NULL) {
    sprintf(sndnam,"sound%d.voc",indx);
    sndfil=pack_fopen(sndnam,"rb");
  }
  if (sndfil!=NULL) pack_fclose(sndfil);
  play_sound(sndnam);
}

void add_inventory(int inum) {
  if ((inum<0) | (inum>=MAX_INV))
    quit("!AddInventory: invalid invnetory number");
  playerchar->inv[inum]++;
  update_invorder();
}

void RunDialog(int tum) {
  if ((tum<0) | (tum>=game.numdialog))
    quit("!RunDialog: invalid topic number specified");
  if (inside_script)  request_dialog=tum;
  else do_conversation(tum);
}

void run_event_block(EventBlock*evpt,int evnt,int invnum) {
  int ee;
  for (ee=0;ee<evpt->numcmd;ee++) {
    if (evpt->list[ee]!=evnt) continue;
    if (evpt->data[ee]==99) ;
    else if ((invnum>=0) && (evpt->data[ee]==0))
      quit("!ProcessEvent: An inventory event was used, but the Data column\n"
        "was not set. See section 6.1 in the documentation for information.");
    else if ((invnum>=0) && (evpt->data[ee]!=invnum)) continue;
    if (game.options[OPT_NOLOSEINV]==0)
    if ((evpt->data[ee]>=0) & (evpt->data[ee]<MAX_INV-1) & (invnum>=0)) {
      // 2.20: game.options[OPT_NOLOSEINV] skips this block (measured 0x15707)
      playerchar->inv[invnum]--;
      if (playerchar->inv[invnum]==0) {
        playerchar->activeinv=-1;
        if (GetCursorMode()==MODE_USE)
          set_cursor_mode(MODE_WALK);
      }
      update_invorder();
    }
    if (evpt->score[ee]!=0) {
      GiveScore(evpt->score[ee]);
      evpt->score[ee]=0;
    }
    if (evpt->respond[ee]==SHOW_MESSAGE)
      DisplayMessage(evpt->respondval[ee]);
    else if (evpt->respond[ee]==NO_ACTION) ;
    else if (evpt->respond[ee]==NO_WALK)
      StopMoving(game.playercharacter);
    else if (evpt->respond[ee]==GO_TO_SCREEN) {
      new_room_pos=evpt->data[ee];
      // auto place on other side of screen
      if ((new_room_pos==0) & (evpt==&croom->misccond) & (evpt->list[ee]<4)) {
        int edge=evpt->list[ee]+1;
        if (edge==1) edge=2; // left->right
        else if (edge==2) edge=1; // right->left
        else if (edge==3) edge=4; // bottom->top
        else edge=3; // top->bottom
        new_room_pos=edge*1000;
        if (edge<3) new_room_pos+=playerchar->y;
        else new_room_pos+=playerchar->x;
      }
      NewRoom(evpt->respondval[ee]);
      break;
    }
    else if (evpt->respond[ee]==RUNSCRIPT) {
      if ((strstr(evblockbasename,"character")!=0) | (strstr(evblockbasename,"inventory")!=0)) {
        // Character or Inventory (global script)
        char*torun=make_ts_func_name(evblockbasename,evblocknum,evpt->respondval[ee]);
        // we are already inside the mouseclick event of the script, can't nest calls
        if (inside_script) 
          strcpy(request_func,torun);
        else run_text_script(gameinst,torun);
      }
      else {
        // Other (room script)
        run_text_script(roominst,make_ts_func_name(evblockbasename,evblocknum,evpt->respondval[ee]));
      }
    }
    else if (evpt->respond[ee]==RUN_ANIMATE) {
      if (evpt->respondval[ee]>=MAXANIMSTAGES)
        quit("!run_animate: undefined animation was run");
      if (thisroom.anims[evpt->respondval[ee]].numstages==0)
        quit("!Run_animate: empty animation was run");
      run_animation(&thisroom.anims[evpt->respondval[ee]],0);
    }
    else if (evpt->respond[ee]==ADD_INV)
      add_inventory(evpt->data[ee]);
    else if (evpt->respond[ee]==OBJECT_INV) {
      ObjectOff(evpt->respondval[ee]);
      add_inventory(evpt->data[ee]);
    }
    else if (evpt->respond[ee]==OBJECT_OFF)
      ObjectOff(evpt->respondval[ee]);
    else if (evpt->respond[ee]==OBJECT_ON)
      ObjectOn(evpt->respondval[ee]);
    else if (evpt->respond[ee]==PLAY_SOUND)
      play_audio_clip_by_index(evpt->respondval[ee]);
    else if (evpt->respond[ee]==PLAY_FLI)
      play_flc_file(evpt->respondval[ee],evpt->data[ee]);
    else if (evpt->respond[ee]==GRAPHSCRIPT)
      run_graph_script(evpt->respondval[ee]);
    else if (evpt->respond[ee]==RUN_DIALOG)
      RunDialog(evpt->respondval[ee]);
    else quit("unknown response encountered in block");
  }
}

int isposinbox(int mmx,int mmy,int lf,int tp,int rt,int bt) {
  if ((mmx>=lf) & (mmx<=rt) & (mmy>=tp) & (mmy<=bt)) return TRUE;
  else return FALSE;
  }

// xx,yy is the position in room co-ordinates that we are checking
// arx,ary is the sprite x/y co-ordinates
int is_pos_in_sprite(int xx,int yy,int arx,int ary,int pic) {
  if (isposinbox(xx,yy,arx,ary,arx+(spritewidth[pic]/sxmult-1),ary+(spriteheight[pic]/symult-1))==FALSE)
    return FALSE;

  if (game.options[OPT_PIXPERFECT]==0) ;
  else if (getpixel(images[pic],(xx-arx)*sxmult,(yy-ary)*symult)==FALSE)
    return FALSE;
  return TRUE;
}

// X and Y co-ordinates must be in 320x200 format
int check_click_on_object(int xx,int yy,int mood) {
  int aa;
  // Iterate through all objects in the room
  for (aa=0;aa<croom->numobj;aa++) {
    if (objs[aa].on==0) continue;
    int xxx=objs[aa].x,yyy=objs[aa].y;
    if (is_pos_in_sprite(xx,yy,xxx,yyy-spriteheight[objs[aa].num]/symult,
      objs[aa].num)==FALSE) ;
    else {
      int passon=-1,cdata=-1;
      if (mood==MODE_LOOK) passon=0;
      else if (mood==MODE_HAND) passon=1;
      else if (mood==MODE_TALK) passon=2;
      else if (mood==MODE_USE) { passon=3;
        cdata=playerchar->activeinv;
        play.usedinv=cdata; }
      if (passon>=0) { evblockbasename="object%d"; evblocknum=aa;
        run_event_block(&croom->objcond[aa],passon,cdata); }
      return 1;
    }
  }
  return 0;
  }

int is_pos_on_character(int xx,int yy) {
  int cc,sppic,lowestyp=0,lowestwas=-1;
  for (cc=0;cc<game.numcharacters;cc++) {
    if (game.chars[cc].room!=displayed_room) continue;
    if (game.chars[cc].on==0) continue;
    if (game.chars[cc].flags & CHF_NOINTERACT) continue;
    CharacterInfo*chin=&game.chars[cc];
    sppic=views[chin->view].frames[chin->loop][chin->frame].pic;
    int xxx=chin->x-spritewidth[sppic]/sxmult/2;
    int yyy=chin->y-spriteheight[sppic]/symult;
    if (is_pos_in_sprite(xx,yy,xxx,yyy,sppic)==FALSE) continue;
    if (chin->y<lowestyp) continue;
    lowestyp=chin->y;
    lowestwas=cc;
  }
  return lowestwas;
}

int check_click_on_character(int xx,int yy,int mood) {
  int lowestwas=is_pos_on_character(xx,yy);
  if (lowestwas>=0) {
    int cc=lowestwas;
    int passon=-1,cdata=-1;
    if (mood==MODE_LOOK) passon=0;
    else if (mood==MODE_HAND) passon=1;
    else if (mood==MODE_TALK) passon=2;
    else if (mood==MODE_USE) { passon=3;
      cdata=playerchar->activeinv;
      play.usedinv=cdata;
      }
    evblockbasename="character%d"; evblocknum=cc;
    if (passon>=0)
      run_event_block(&game.charcond[cc],passon,cdata);
    run_event_block(&game.charcond[cc],4);  // any click on char
    return 1;
  }
  return 0;
}

void move_object(int objj,int tox,int toy,int spee,int ignwal) {
  if (!is_valid_object(objj))
    quit("!MoveObject: invalid object number");
  if (objj>=9)
    quit("Object 9 can't move. Use a lower object number");
  if (spee==-1) {
    objs[objj].x=tox;
    objs[objj].y=toy;
  }
  else {
    move_speed=spee;
    int mslot=find_route(objs[objj].x,objs[objj].y,tox,toy,thisroom.walls,objj+1,1,ignwal);
    if (mslot>0) {
      objs[objj].moving=mslot;
    }
  }
}

void walk_character(int chac,int tox,int toy,int ignwal,int blk) {
  CharacterInfo*chin=&game.chars[chac];
  if (chin->room!=displayed_room)
    quit("!MoveCharacter: character not in current room");
  move_speed=chin->walkspeed;
  int mslot=find_route(chin->x,chin->y,tox,toy,thisroom.walls,chac+5,1,ignwal);
  if (mslot>0) {
    chin->walking=mslot;
    chin->loop=fix_player_sprite(&mls[mslot]);
  }
  if (blk!=0) {
    quit("error: breakseer set");
  }
}

void ProcessClick(int xx,int yy,int mood) {
  xx+=offsetx/sxmult;
  yy+=offsety/symult;
  if ((mood==MODE_WALK) && (game.options[OPT_NOWALKMODE]==0)) {
    int hsnum=getpixel(thisroom.lookat,xx,yy);
    if (hsnum<1) ;
    else if (thisroom.hswalkto[hsnum].x<1) ;
    else {
      xx=thisroom.hswalkto[hsnum].x;
      yy=thisroom.hswalkto[hsnum].y;
    }
    walk_character(game.playercharacter,xx,yy,0,0);
    return;
  }
  play.usedmode=mood;
  if (check_click_on_character(xx,yy,mood)) return;
  if (check_click_on_object(xx,yy,mood)) return;
  int hotspothere=getpixel(thisroom.lookat,xx,yy);
  int passon=-1,cdata=-1;
  if (mood==MODE_TALK) passon=4;
  else if (mood==MODE_WALK) passon=0;
  else if (mood==MODE_LOOK) passon=1;
  else if (mood==MODE_HAND) passon=2;
  else if (mood==MODE_USE) { passon=3;
    cdata=playerchar->activeinv;
    play.usedinv=cdata;
  }
  if ((game.options[OPT_WALKONLOOK]==0) & (mood==MODE_LOOK)) ;
  else if (mood!=MODE_WALK)
    MoveCharacterToHotspot(game.playercharacter,hotspothere);
  evblockbasename="hotspot%d";
  evblocknum=hotspothere;
  if (passon>=0)
    run_event_block(&croom->hscond[hotspothere],passon,cdata);
  run_event_block(&croom->hscond[hotspothere],5);
}

int do_movelist_move(short*mlnum,int*xx,int*yy) {
  int need_to_fix_sprite=0;
  if (mlnum[0]<1) quit("movelist_move: attempted to move on a non-exist movelist");
  MoveList*cmls; cmls=&mls[mlnum[0]];
  fixed xpermove=cmls->xpermove[cmls->onstage],ypermove=cmls->ypermove[cmls->onstage];

  int xps=xx[0],yps=yy[0];
  if (cmls->doneflag & 1) {
    // if the X-movement has finished, and the Y-per-move is < 1, finish
    // This can cause jump at the end, but without it the character will
    // walk on the spot for a while if the Y-per-move is for example 0.2
    int ypmm=(ypermove >> 16) & 0x0000ffff;
    if ((ypmm==0) | (ypmm==0xffff)) cmls->doneflag|=2;
  }
  else xps=cmls->fromx+(int)(fixtof(xpermove)*(float)cmls->onpart);

  if (cmls->doneflag & 2) {
    // Y-movement has finished
    int xpmm=(xpermove >> 16) & 0x0000ffff;
    if ((xpmm==0) | (xpmm==0xffff)) cmls->doneflag|=1;
  }
  else yps=cmls->fromy+(int)(fixtof(ypermove)*(float)cmls->onpart);

  // check if finished horizontal movement
  if ((xpermove>0) & (xps>=((cmls->pos[cmls->onstage+1] >> 16) & 0x00ffff)))
    cmls->doneflag|=1;
  else if ((xpermove<0) & (xps<=((cmls->pos[cmls->onstage+1] >> 16) & 0x00ffff)))
    cmls->doneflag|=1;

  // check if finished vertical movement
  if ((ypermove>0) & (yps>=(cmls->pos[cmls->onstage+1] & 0x00ffff)))
    cmls->doneflag|=2;
  else if ((ypermove<0) & (yps<=(cmls->pos[cmls->onstage+1] & 0x00ffff)))
    cmls->doneflag|=2;

  if (cmls->xpermove[cmls->onstage]==0)
    cmls->doneflag|=1;
  if (cmls->ypermove[cmls->onstage]==0)
    cmls->doneflag|=2;

  if ((cmls->doneflag & 0x03)==3) {
    // this stage is done, go on to the next stage
    cmls->fromx=((cmls->pos[cmls->onstage+1] >> 16) & 0x000ffff);
    cmls->fromy=(cmls->pos[cmls->onstage+1] & 0x000ffff);
    cmls->onstage++; cmls->onpart=-1; cmls->doneflag&=0xf0;
    cmls->lastx=-1;
    if (cmls->onstage < cmls->numstage) {
      xps=cmls->fromx; yps=cmls->fromy; }
    if (cmls->onstage>=cmls->numstage-1) {  // last stage is just dest pos
      cmls->numstage=0;
      mlnum[0]=0;
      need_to_fix_sprite=1;
      }
    else need_to_fix_sprite=2;
    }
  cmls->onpart++;
  xx[0]=xps; yy[0]=yps;
  return need_to_fix_sprite;
  }

void stopmusic() {
  play.cur_music_number=-1;      /* 2.20: stopmusic sets it to -1 */
  if (libamp_loaded!=0) {
    libamp_loaded=0;
    unload_amp();
  }
  if (wavptr!=NULL) {
    destroy_sample(wavptr);
    wavptr=NULL;
  }
  if (opts.mod_player!=0) {
    if (is_mod_playing()!=0) {
      stop_mod();
      if (modptr!=NULL) destroy_mod(modptr);
      modptr=NULL;
    }
  }
  if (midiptr!=NULL) {
    stop_midi();
    destroy_midi(midiptr);
    midiptr=NULL;
  }
}

void update_music_volume() {
  // 2.20: play.music_master_volume (already biased by +60) + music_volume*30,
  // clamped to 0..255 (measured in update_music_volume 0x177ae).
  int newvol=play.music_master_volume + ((int)music_volume)*30;
  if (newvol<0) newvol=0;
  if (newvol>255) newvol=255;
  if (libamp_loaded)
    amp_setvolume(newvol);
  else if ((opts.mod_player!=0) && (is_mod_playing()!=0))
    set_mod_volume(newvol);
  else if (wavptr!=NULL)
    adjust_sample(wavptr,newvol,128,1000,1);
  else set_volume(-1,newvol);
}

void newmusic(int mnum) {
  if ((debug_flags & DBG_NOMUSIC)!=0) return;
  if (mnum<0) {
    stopmusic();
    return;
  }
  char fname[20];
  sprintf(fname,"music%d.mid",mnum);

  if (wavptr!=NULL) {
    destroy_sample(wavptr);
    wavptr=NULL;
  }
  if (libamp_loaded!=0) unload_amp();
  libamp_loaded=0;
  if (opts.mod_player!=0) {
    if (is_mod_playing()!=0) stop_mod();
    if (modptr!=NULL) {
      destroy_mod(modptr);
      modptr=NULL;
    }
  }
  if (midiptr!=NULL) destroy_midi(midiptr);

  // now that all the previous music is unloaded, load in the new one
  midiptr=load_midi(fname);
  if(midiptr!=NULL) {
    play.cur_music_number=mnum;
    if (play_midi(midiptr,-1)!=0) quit("!Couldn't play MIDI file");
  }
  else {
    if (opts.mp3_player!=0) {
      sprintf(fname,"music%d.mp3",mnum);
      if (load_amp(fname,1)!=0)
        libamp_loaded=1;
    }
  }

  if (libamp_loaded!=0) ;
  else if (midiptr!=NULL) ;
  else {
    sprintf(fname,"music%d.wav",mnum);
    wavptr=load_sample(fname);
    if (wavptr!=NULL)
      play_sample(wavptr,150,128,1000,1);
    else {
      if (opts.mod_player==0) play.cur_music_number=0;
      else {
        play.cur_music_number=0;
        sprintf(fname,"music%d.mod",mnum);
        modptr=load_mod(fname);
        if(modptr==NULL) {
          sprintf(fname,"music%d.xm",mnum);
          modptr=load_mod(fname);
        }
        if (modptr!=NULL) play_mod(modptr,-1);
      }
    }
  }

  update_music_volume();
}

void SetPlayerCharacter(int newchar) {
  if ((newchar<0) | (newchar>=game.numcharacters))
    quit("!SetPlayerCharacter: Invalid character specified");
  game.playercharacter=newchar;
  playerchar=&game.chars[newchar];
  update_invorder();
  NewRoom(playerchar->room);
}

void QuitGame(int dialog) {
  if (dialog) {
    int rcode;
    setup_for_dialog();
    rcode=quitdialog();
    restore_after_dialog();
    if (rcode==0) return;
    }
  quit("|You have exited.");
  }

FILE* FileOpen(const char*fnmm, const char* mode) {
  return fopen(fnmm,mode);
  }
void FileClose(FILE*hha) {
  fclose(hha);
  }
void FileWrite(FILE*haa, const char *towrite) {
  putw(strlen(towrite)+1,haa);
  fwrite(towrite,strlen(towrite)+1,1,haa);
  }
void FileRead(FILE*haa,char*toread) {
  int lle=getw(haa);
  if ((lle>=200) | (lle<1)) quit("!FileRead: file was not written by FileWrite");
  fread(toread,lle,1,haa);
  }

void InterfaceOn(int ifn) {
  if (ifn<1)
    quit("!InterfaceOn: invalid interface specified");
  ifn--;
  guis[ifn].on=1;
  // modal interface
  if (guis[ifn].popup==POPUP_SCRIPT) game_paused++;
}

void InterfaceOff(int ifn) {
  if (ifn<1)
    quit("!InterfaceOff: invalid interface specified");
  ifn--;
  guis[ifn].on=0;
  // modal interface
  if (guis[ifn].popup==POPUP_SCRIPT) game_paused--;
}

int IsGamePaused() {
  if (game_paused>0) return 1;
  return 0;
  }

void NewRoom(int nrnum) {
  if ((inside_script==0) & (in_graph_script==0)) {
    new_room(nrnum,playerchar);
    return;
  }
  if (request_newroom>=0)
    quit("!NewRoom: requested 2 room changes within one script");
  request_newroom=nrnum;
}

void NewRoomEx(int nrnum,int newx,int newy) {
  if ((newx<0) | (newx>=320) | (newy<0) | (newy>=200))
    quit("!NewRoomEx: invalid co-ordinates specified");
  new_room_pos=0;
  playerchar->x=newx;
  playerchar->y=newy;
  NewRoom(nrnum);
}

void SetGameSpeed(int newspd) {
  if (newspd>100) newspd=100;
  if (newspd<10) newspd=10;
  set_game_speed(newspd);
}

void SetDialogOption(int dlg,int opt,int onoroff) {
  if ((dlg<0) | (dlg>=game.numdialog))
    quit("!SetDialogOption: Invalid topic number specified");
  if ((opt<1) | (opt>dialog[dlg].numoptions))
    quit("!SetDialogOption: Invalid option number specified");
  opt--;

  dialog[dlg].optionflags[opt]&=~DFLG_ON;
  if ((onoroff==1) & ((dialog[dlg].optionflags[opt] & DFLG_OFFPERM)==0))
    dialog[dlg].optionflags[opt]|=DFLG_ON;
  else if (onoroff==2)
    dialog[dlg].optionflags[opt]|=DFLG_OFFPERM;
}

void CyclePalette(int strt,int eend) {
  wcolrotate(strt,eend,0,palette);
  wsetpalette(strt,eend,palette);
}
void SetPalRGB(int inndx,int rr,int gg,int bb) {
  wsetrgb(inndx,rr,gg,bb,palette);
  wsetpalette(inndx,inndx,palette);
}
// 2.20 removed the GetPalette / SetPalette script functions (both were
// registered in 2.05-2.07 and are absent from the 2.20 export table); the
// palette is now the script data export palette[] + UpdatePalette().
void FadeIn(int sppd) {
  my_fade_in(palette,sppd);
}

int __Rand(int upto) {
  // 2.10 delta (CHANGES.TXT:31): Random now returns 0..MAX, not 0..MAX-1
  return rand()%(upto+1);
  }

void RefreshMouse() {
  mgetgraphpos();
  scmouse.x=mousex/sxmult;
  scmouse.y=mousey/symult;
}

int GetCursorMode() {
  return cur_mode;
}

void GiveScore(int amnt) {
  play.score+=amnt;
  if ((amnt>0) && (game.options[OPT_SCORESOUND]>0))
    play_audio_clip_by_index(game.options[OPT_SCORESOUND]);
}

void GetLocationName(int xxx,int yyy,char*tempo) {
  if (mouse_on_iface>=0) {
    tempo[0]=0;
    if ((mouse_on_iface_button>=0) && (guis[mouse_on_iface].controls[mouse_on_iface_button]->flags & IBFLG_INVBOX)!=0) {
      int mover=offset_over_inv();
      if (mover<0) return;
      strcpy(tempo,inv_item_names[mover]);
    }
    return;
  }
  xxx+=offsetx/sxmult;
  yyy+=offsety/symult;
  if ((xxx>=thisroom.width) | (xxx<0) | (yyy<0) | (yyy>=thisroom.height)) {
    tempo[0]=0;
    return;
  }
  tempo[0]=0;
  int onhs,aa;
  // on character
  onhs=is_pos_on_character(xxx,yyy);
  if (onhs>=0) {
    strcpy(tempo,game.chars[onhs].name);
    return;
  }
  // on object
  for (aa=0;aa<croom->numobj;aa++) {
    if (objs[aa].on==0) continue;
    int xx=objs[aa].x,yy=objs[aa].y;
    if (isposinbox(xxx,yyy,xx,yy-spriteheight[objs[aa].num]/symult,xx+spritewidth[objs[aa].num]/sxmult,yy)==0) continue;
    if (thisroom.objectnames[aa][0]==0)
      sprintf(tempo,"OBJECT %d",aa);
    else strcpy(tempo,thisroom.objectnames[aa]);
    return;
  }
  onhs=getpixel(thisroom.lookat,xxx,yyy);
  if (onhs>0) strcpy(tempo,thisroom.hotspotnames[onhs]);
}

void GetInvName(int indx,char*buff) {
  if ((indx<0) | (indx>=game.numinvitems)) quit("!GetInvName: invalid inventory item specified");
  strcpy(buff,inv_item_names[indx]);
}

void MoveCharacter(int cc,int xx,int yy) {
  walk_character(cc,xx,yy,0,0);
  }

void MoveObject(int objj,int xx,int yy,int spp) {
  move_object(objj,xx,yy,spp,0);
  }

int GetPlayerCharacter() {
  return game.playercharacter;
  }

void SetCharacterView(int chaa,int vii) {
  if (!is_valid_character(chaa))
    quit("!SetCharacterView: invalid character specified");
  vii--;
  CharacterInfo*chap=&game.chars[chaa];
  chap->view=vii;
  chap->walking=0;
  chap->animating=0;
  chap->loop=0;
  chap->frame=0;
  chap->wait=0;
  chap->flags|=CHF_FIXVIEW;
}

void ReleaseCharacterView(int chat) {
  if (!is_valid_character(chat))
    quit("!ReleaseCahracterView: invalid character supplied");
  game.chars[chat].flags&=~CHF_FIXVIEW;
}

void FaceLocation(int cha,int xx,int yy) {
  if (!is_valid_character(cha))
    quit("!FaceLocation: Invalid character specified");
  CharacterInfo*chap=&game.chars[cha];
  int diffrx=xx-chap->x;
  int diffry=yy-chap->y;
  int useloop=-1,wanthoriz=0;
  if (abs(diffry)<abs(diffrx)) wanthoriz=1;
  if ((wanthoriz==1) && (diffrx>0)) useloop=2;
  else if ((wanthoriz==1) && (diffrx<0)) useloop=1;
  else if (diffry>0) useloop=0;
  else if (diffry<0) useloop=3;
  chap->loop=useloop;
  chap->frame=0;
}

void FaceCharacter(int cha,int toface) {
  if (!is_valid_character(cha) || !is_valid_character(toface))
    quit("!FaceCharacter: Invalid character specified");
  CharacterInfo*char1=&game.chars[cha];
  CharacterInfo*char2=&game.chars[toface];
  if (char1->room!=char2->room)
    quit("!FaceCharacter: characters are in different rooms");
  FaceLocation(cha,char2->x,char2->y);
}

void MoveCharacterToObject(int chaa,int obbj) {
  walk_character(chaa,objs[obbj].x+5,objs[obbj].y+6,0,0);
  do_main_cycle(UNTIL_MOVEEND,(int)&game.chars[chaa].walking);
}

void MoveCharacterToHotspot(int chaa,int hotsp) {
  if ((hotsp<0) || (hotsp>=MAX_HOTSPOTS))
    quit("!MovecharacterToHotspot: invalid hotspot");
  if (thisroom.hswalkto[hotsp].x<1) return;
  walk_character(chaa,thisroom.hswalkto[hotsp].x,thisroom.hswalkto[hotsp].y,0,0);
  do_main_cycle(UNTIL_MOVEEND,(int)&game.chars[chaa].walking);
  }

void StopMoving(int chaa) {
  game.chars[chaa].walking=0;
  game.chars[chaa].frame=0;
}

void GetLanguageString(int indxx,char*buffr) {
  char*bptr=get_language_text(indxx);
  if (bptr==NULL) strcpy(buffr,"[language string error]");
  else strncpy(buffr,bptr,199);
  buffr[199]=0;
  }

void script_debug(int cmdd) {
  if (play.debug_mode==0) return;
  int rr;
  if (cmdd==0) {
    for (rr=0;rr<game.numinvitems;rr++)
      playerchar->inv[rr]=1;
    update_invorder();
  }
  else if (cmdd==1) {
    Display("Adventure Game Studio run-time engine[ACI version " ACI_VERSION_TEXT
      "[Compiled on " __DATE__ " at " __TIME__);
  }
  else if (cmdd==2) { // show walkable areas from here
    block tempw=create_bitmap(thisroom.walls->w,thisroom.walls->h);
    blit(thisroom.walls,tempw,0,0,0,0,tempw->w,tempw->h);
    if (getpixel(tempw,playerchar->x,playerchar->y)==0)
      destroy_bitmap(tempw);
    else {
      int ww,hh;
      for (ww=0;ww<tempw->w;ww++) {
        for (hh=0;hh<tempw->h;hh++) {
          if (_getpixel(tempw,ww,hh)>0)
            _putpixel(tempw,ww,hh,1);
        }
      }
      floodfill(tempw,playerchar->x,playerchar->y,14);
      stretch_sprite(screen,tempw,-offsetx,-offsety,tempw->w*sxmult,tempw->h*symult);
      destroy_bitmap(tempw);
      while (!kbhit()) ;
      getch();
    }
  }
  else if (cmdd==3) {
    setup_for_dialog();
    int rnum=enternumberwindow("Enter room to teleport to:");
    restore_after_dialog();
    if (rnum>=0)
      NewRoom(rnum);
  }
  else quit("!Debug: unknown command code");
}

int cd_player_control(int cmdd,int datt) {
#ifndef WINDOWS_VERSION
  if (cmdd==0) return use_cdplayer;
  if (use_cdplayer==0) return 0;
  if (cmdd==1) return cd_isplayingaudio(cddrive);
  else if (cmdd==2) cd_playtrack(cddrive,datt);
  else if (cmdd==3) cd_stopmusic(cddrive);
  else if (cmdd==4) cd_resumemusic(cddrive);
  else if (cmdd==5) {
    if ((cd_getstatus(cddrive) & (CDS_DRIVEOPEN | CDS_DRIVEEMPTY))!=0)
      return 0;
    return cd_getlasttrack(cddrive);
  }
  else if (cmdd==6) cd_eject(cddrive);
  else if (cmdd==7) cd_uneject(cddrive);
  else if (cmdd==8) return numcddrives;
  else if (cmdd==9) {
    if ((datt<1) | (datt>numcddrives)) return 0;
    cddrive=cd_driveletters[datt-1];
  }
  else quit("!CDAudio: Unknown command code");
#endif
  return 0;
}

void _sc_strcat(char*s1,char*s2) {
  int MAXSTRLEN=MAX_MAXSTRLEN;
  if (((long)&s1[0]>(long)&guis[0]) && ((long)&s1[0]<(long)&guis[10+1]))
    MAXSTRLEN=40;
  int mosttocopy=(MAXSTRLEN-strlen(s1))-1;
  strncpy(&s1[strlen(s1)],s2,mosttocopy);
  s1[MAXSTRLEN-1]=0;
}

int get_graph_variable(int indx) {
  // 2.20 reads play.globalscriptvars (GameState+0x114), not play.globalvars
  // (measured at 0x12b63: guard 0x63, [eax+edx+0x114]).
  if (indx>=100) return play.globalscriptvars[indx-100];
  return croom->flagstates[indx];
}

void set_graph_variable(int indx,int val) {
  if (indx>=100) play.globalscriptvars[indx-100]=val;
  else croom->flagstates[indx]=val;
}

int run_graph_commandlist(int ct) {
  int ee;
  if (restrict_until!=0) return 0;
  for (ee=0;ee<scnf[ct].numevents;ee++) {
    if (restrict_until!=0) return 0;
    ScriptEvent*gse=&scnf[ct].events[ee];
    if (gse->type==0) continue;
    switch (gse->type) {
      case 1: // go to screen
        new_room_pos=gse->with;
        NewRoom(gse->_using);
        return 0;
      case 2: // give score
        GiveScore(gse->_using);
        break;
      case 3: // stop man
        StopMoving(game.playercharacter);
        break;
      /*case 4: // lose game
        do_condition(3,0,gse->with,0);
        break;*/
      case 5: // run animation
        run_animation(&thisroom.anims[gse->_using],0);
        break;
      case 8: // run dialog
        RunDialog(gse->_using);
        break;
      case 6: // display message
        DisplayMessage(gse->_using);
        break;
      case 7: // remove object
        ObjectOff(gse->_using);
        break;
      case 16: // play sound effect
        play_audio_clip_by_index(gse->_using);
        break;
      case 17: // play fli/flc animation
        play_flc_file(gse->_using,gse->with);
        break;
      case 18: // turn object on
        ObjectOn(gse->_using);
        break;
      case 9: // add object inv
        add_inventory(gse->_using);
        break;
      /*case 10: // run text script
        break;*/
      case 11: // set flag
        if ((gse->_using>=15) & (gse->_using<100))
          quit("!graph_script: SET_FLAG used with invalid flag number");
        set_graph_variable(gse->_using,1);
        break;
      case 12: // clear flag
        if ((gse->_using>=15) & (gse->_using<100))
          quit("!graph_script: CLEAR_FLAG used with invalid flag number");
        set_graph_variable(gse->_using,0);
        break;
      case 14: // if flag is clear
        if (get_graph_variable(gse->_using)!=0) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 15: // if flag is set
        if (get_graph_variable(gse->_using)==0) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 19: // if player has inv
        if (playerchar->inv[gse->_using]==0) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 22: // random chance 1 in %d
        if ((rand() % gse->_using)!=0) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 21: // every %d loops
        if (((int)loopcounter % gse->_using)!=0) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 20: // lose inventory
        if (playerchar->inv[gse->_using]<1)
          quit("!lose_inventory: doesn't have the object");
        playerchar->inv[gse->_using]--;
        if ((playerchar->activeinv==gse->_using) & (playerchar->inv[gse->_using]<1))
          playerchar->activeinv=-1;
        update_invorder();
        break;
      case 13: // stop script
        return 0;
      case 23: // set timer
        play.gscript_timer=gse->_using;
        if (gse->_using==0) play.gscript_timer=-1;
        break;
      case 24: // if timer expired
        if (play.gscript_timer!=0) break;
        play.gscript_timer=-1;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 26: // if inventory %d was used
        if (play.usedinv!=gse->_using) break;
        if (run_graph_commandlist(gse->branchto)==0)
          return 0;
        break;
      case 25: // move man to obj
        MoveCharacterToObject(game.playercharacter,gse->_using);
        break;
      default:
        char msg[50];
        sprintf(msg,"run_graph_script: unknown evnt %d",(int)gse->type-1);
        quit(msg);
    }
  }
  return 1;
}

long fget_long(FILE*iii) { long tmpp;
  fread(&tmpp,4,1,iii);
  return tmpp;
}

void run_graph_script(int ct) {
  char thisscn[50];
  sprintf(thisscn,scripttempn,ct);
  FILE*iii=fopen(thisscn,"rb");
  if (iii==NULL) {
    quit(thisscn);
    quit("Run_Graph_script: temp file not found");
  }
  if (fget_long(iii)!=2)
    quit("run_graph_script: invalid script version");
  if (fget_long(iii)!=sizeof(ScriptBlock))
    quit("run_graph_script: invalid block version");
  long cnt=fget_long(iii);
  scnf=(ScriptBlock*)malloc(cnt*sizeof(ScriptBlock));
  fread(scnf,cnt,sizeof(ScriptBlock),iii);
  fclose(iii);
  in_graph_script++;
  run_graph_commandlist(0);
  in_graph_script--;
  if (inside_script>0) ;
  else if (request_newroom>=0) {
    new_room(request_newroom,playerchar);
    request_newroom=-1;
  }
  free(scnf);
}

#define RUN_DIALOG_STOP_DIALOG -2

int run_dialog_request(DialogTopic*dtop,int topic) {
  if (topic<0) return -1;
  unsigned char*optn=&dtop->optionscripts[topic];
  while (1) {
    unsigned char dlgcmd=optn[0];
    short*opt=(short*)&optn[1];
    if (dlgcmd==DCMD_SAY) {
      DisplaySpeech(messages[opt[1]],1,opt[0]);
      optn+=5;
    }
    else if (dlgcmd==DCMD_OPTOFF) {
      dtop->optionflags[opt[0]]&=~DFLG_ON;
      optn+=3;
    }
    else if (dlgcmd==DCMD_OPTON) {
      if ((dtop->optionflags[opt[0]] & DFLG_OFFPERM)!=0) ;
      else dtop->optionflags[opt[0]]|=DFLG_ON;
      optn+=3;
    }
    else if (dlgcmd==DCMD_OPTOFFFOREVER) {
      dtop->optionflags[opt[0]]&=~DFLG_ON;
      dtop->optionflags[opt[0]]|=DFLG_OFFPERM;
      optn+=3;
    }
    else if (dlgcmd==DCMD_RUNTEXTSCRIPT) {
      run_text_script_iparam(gameinst,"dialog_request",opt[0]);
      optn+=3;
    }
    else if (dlgcmd==DCMD_GOTODIALOG)
      return opt[0];
    else if (dlgcmd==DCMD_RETURN)
      return -1;
    else if (dlgcmd==DCMD_STOPDIALOG)
      return RUN_DIALOG_STOP_DIALOG;
    else if (dlgcmd==DCMD_ENDSCRIPT)
      return -1;
    else quit("unknown dialog command");
  }
}

void do_conversation(int dlgnum) {
  int dlgxp=1,dlgyp=symult*160,usingfont=FONT_NORMAL;
  int txthit=wgettextheight("ZHwypqhkilIK",fonts[usingfont]);
  int dlgnumwas=-1,curwas=cur_cursor;
  DialogTopic*dtop=&dialog[dlgnum];
  // run the startup script
  int tocar=run_dialog_request(dtop,dtop->startupentrypoint);
  if (tocar==RUN_DIALOG_STOP_DIALOG) return;
  else if (tocar>=0) dlgnum=tocar;
  while (dlgnum>=0) {
    set_mouse_cursor(CURS_ARROW);
    dtop=&dialog[dlgnum];
    int ww,chose=-1,numdisp=0;
    if (dlgnumwas!=dlgnum) dlgnumwas=dlgnum;
    write_screen();
    wtexttransparent(TEXTFG);
    char disporder[MAXTOPICOPTIONS];
    short dispyp[MAXTOPICOPTIONS];
    int areawid;
    numdisp=0;
    for (ww=0;ww<dtop->numoptions;ww++) {
      if ((dtop->optionflags[ww] & DFLG_ON)==0) ;
      else {
        disporder[numdisp]=ww;
        numdisp++;
      }
    }
    if (numdisp<1) quit("!DoDialog: all options have been turned off");
    if (numdisp>1) {
      currentcolor=0;
      if (game.options[OPT_DIALOGIFACE]>0) {
        InterfaceElement*iep=&guis[game.options[OPT_DIALOGIFACE]-1];
        dlgxp=iep->x; dlgyp=iep->y;
        rectfill(abuf,dlgxp,dlgyp,iep->x2,iep->y2,currentcolor);
        areawid=iep->x2-dlgxp-5;
      }
      else {
        dlgyp=scrnhit-numdisp*txthit-1;
        rectfill(abuf,0,dlgyp-1,scrnwid-1,scrnhit-1,currentcolor);
        areawid=scrnwid-5;
      }
      int mouseison=-1,curyp;
      int cc;
      int mousewason=-10; mouseison=-10;
redraw_options:
      curyp=dlgyp+1;
      for (ww=0;ww<numdisp;ww++) {
        wtextcolor((playerchar->flags & OCHF_SPEECHCOL) >> OCHF_SPEECHCOLSHIFT);
        if (mouseison==ww) wtextcolor(14);
        break_up_text_into_lines(areawid-5,1,dtop->optionnames[disporder[ww]]);
        dispyp[ww]=curyp;
        for (cc=0;cc<numlines;cc++) {
          wouttextxy(dlgxp+((cc==0)?0:6),curyp,fonts[usingfont],lines[cc]);
          curyp+=txthit;
        }
        curyp+=game.options[OPT_DIALOGGAP];
      }
      domouse(1);
      while (1) {
        domouse(0);
        poll_mp3();
        mousewason=mouseison;
        mouseison=-1;
        if ((mousey<=dlgyp) | (mousey>curyp)) ;
        else {
          mouseison=numdisp-1;
          for (ww=0;ww<numdisp;ww++) {
            if (mousey<dispyp[ww]) { mouseison=ww-1; break; }
          }
          if ((mouseison<0) | (mouseison>=numdisp)) mouseison=-1;
        }
        if (mgetbutton()!=NONE) {
          if (mouseison<0) continue;
          chose=disporder[mouseison];
          break;
        }
        if (mousewason!=mouseison) {
          domouse(2);
          goto redraw_options;
        }
      }
      domouse(2);
    }
    else chose=disporder[0]; // only one choice, so select it
    while (kbhit()) getch(); // empty keyboard buffer
    cremovemenu();
    DisplaySpeech(dtop->optionnames[chose],1,game.playercharacter);
    tocar=run_dialog_request(dtop,dtop->entrypoints[chose]);
    if (tocar==RUN_DIALOG_STOP_DIALOG) break;
    else if (tocar>=0) dlgnum=tocar;
  }
  set_mouse_cursor(curwas);
}

// save game functions
#define SGVERSION 7
const char* sgnametemplate = "agssave.%03d";
char*sgsig="Adventure Game Studio saved game";
int sgsiglen=32;
int find_highest_room_entered() {
  int qq,fndas=-1;
  for (qq=0;qq<MAX_ROOMS;qq++) {
    if (roomstats[qq].beenhere!=0) fndas=qq;
  }
  if (fndas<0) quit("find_highest_room: been in no rooms?");
  return fndas;
}

void save_game(int slotn,char*descript) {
  char nametouse[20];
  int bb;
  sprintf(nametouse,sgnametemplate,slotn);
  FILE*ooo=fopen(nametouse,"wb");
  fwrite(sgsig,sgsiglen,1,ooo);
  fputstring(descript,ooo);
  putw(SGVERSION,ooo);
  fwrite(ACI_VERSION_TEXT,8,1,ooo);
  putw(scrnhit,ooo);
  putw(frames_per_second,ooo);
  putw(cur_mode,ooo);
  putw(cur_cursor,ooo);
  putw(offsetx,ooo); putw(offsety,ooo);
  putw(loopcounter,ooo);
  // write the data segment of the global script
  int gdatasize=ToCodeINT(gameinst)[hdrDataSize];
  putw(gdatasize,ooo);
  fwrite(&scVar(gameinst,0,void*),gdatasize,1,ooo);
  if (roominst!=NULL) {
    // update the current room script's data segment copy
    croom->tsdatasize=ToCodeINT(roominst)[hdrDataSize];
    if (croom->tsdata!=NULL)
      free(croom->tsdata);
    croom->tsdata=(char*)malloc(croom->tsdatasize+10);
    memcpy(croom->tsdata,&scVar(roominst,0,void*),croom->tsdatasize);
  }
  int roomnum=find_highest_room_entered()+1;
  putw(roomnum,ooo);
  fwrite(roomstats,sizeof(RoomStatus),roomnum,ooo);
  for (bb=0;bb<roomnum;bb++) {
    if (roomstats[bb].tsdatasize>0)
      fwrite(&roomstats[bb].tsdata[0],roomstats[bb].tsdatasize,1,ooo);
  }
  fwrite(&play,sizeof(GameState),1,ooo);
  fwrite(&mls[0],sizeof(MoveList),60,ooo);
  fwrite(&game,sizeof(GameStruct),1,ooo);
  fwrite(&game.chars[0],sizeof(CharacterInfo),game.numcharacters,ooo);
  putw(displayed_room,ooo);
  fwrite(&palette[0],sizeof(color),256,ooo);
  for (bb=0;bb<game.numdialog;bb++)
    fwrite(&dialog[bb].optionflags[0],sizeof(int),MAXTOPICOPTIONS,ooo);
  putw(mouse_on_iface,ooo);
  putw(mouse_on_iface_button,ooo);
  putw(mouse_pushed_iface,ooo);
  fclose(ooo);
}

int load_game(int slotn) {
  char nametouse[20];
  char rbuffer[100];
  int vv;
  sprintf(nametouse,sgnametemplate,slotn);
  FILE*ooo=fopen(nametouse,"rb");
  if (ooo==NULL)
    return -1;
  fread(rbuffer,sgsiglen,1,ooo);
  rbuffer[sgsiglen]=0;
  if (strcmp(rbuffer,sgsig)!=0) {
    // not a save game
    fclose(ooo);
    return -2;
  }
  fgetstring(rbuffer,ooo);
  if (getw(ooo)!=SGVERSION) {
    fclose(ooo);
    return -3;
  }
  fread(rbuffer,8,1,ooo);
  rbuffer[8]=0;
  if (strcmp(rbuffer,ACI_VERSION_TEXT)!=0) {
    fclose(ooo);
    return -4;
  }
  if (getw(ooo)!=scrnhit)
    quit("This game was saved with the interpreter running at a different\n"
      "resolution. It can not be restored.\n");
  remove_screen_overlay(-1);
  is_complete_overlay=0;
  is_text_overlay=0;
  set_game_speed(getw(ooo));
  cur_mode=getw(ooo);
  cur_cursor=getw(ooo);
  offsetx=getw(ooo); offsety=getw(ooo);
  loopcounter=getw(ooo);
  int gdatasize=ToCodeINT(gameinst)[hdrDataSize];
  if (getw(ooo)!=gdatasize)
    quit("!Restore_game: Global script changed, cannot restore game");
  fread(&scVar(gameinst,0,void*),gdatasize,1,ooo);
  // now the rooms
  for (vv=0;vv<MAX_ROOMS;vv++) {
    if (roomstats[vv].tsdata==NULL) ;
    else if (roomstats[vv].tsdatasize>0) {
      free(roomstats[vv].tsdata);
      roomstats[vv].tsdatasize=0; roomstats[vv].tsdata=NULL;
      }
    roomstats[vv].beenhere=0;
    }
  save_room_data_segment();
  int numtoread=getw(ooo);
  if (numtoread>MAX_ROOMS)
    quit("too many roomsentered: bug?");
  for (vv=0;vv<MAX_ROOMS;vv++) {
    if ((roomstats[vv].tsdatasize>0) & (roomstats[vv].tsdata!=NULL))
      free(roomstats[vv].tsdata);
    roomstats[vv].tsdatasize=0;
    roomstats[vv].tsdata=NULL;
  }
  fread(&roomstats[0],sizeof(RoomStatus),numtoread,ooo);
  for (vv=0;vv<numtoread;vv++) {
    if (roomstats[vv].tsdatasize>0) {
      roomstats[vv].tsdata=(char*)malloc(roomstats[vv].tsdatasize+5);
      fread(&roomstats[vv].tsdata[0],roomstats[vv].tsdatasize,1,ooo);
      }
    else roomstats[vv].tsdata=NULL;
    }
  fread(&play,sizeof(GameState),1,ooo);
  fread(&mls[0],sizeof(MoveList),60,ooo);
  // save pointer members before reading
  char*gswas=game.globalscript;
  scScript compsc=game.compiled_script;
  CharacterInfo*chwas=game.chars;
  char*mesbk[MAXGLOBALMES];
  int numchwas=game.numcharacters;
  for (vv=0;vv<MAXGLOBALMES;vv++) mesbk[vv]=game.messages[vv];
  int numdiwas=game.numdialog;
  fread(&game,sizeof(GameStruct),1,ooo);
  if (game.numdialog!=numdiwas)
    quit("!Restore_Game: Game has changed (dlg), unable to restore");
  // restore pointer members
  game.globalscript=gswas;
  game.compiled_script=compsc;
  game.chars=chwas;
  for (vv=0;vv<MAXGLOBALMES;vv++) game.messages[vv]=mesbk[vv];
  if (numchwas!=game.numcharacters)
    quit("!Restore_Game: Game has changed, unable to restore position");
  fread(&game.chars[0],sizeof(CharacterInfo),game.numcharacters,ooo);
  if (roominst!=NULL) {  // so it doesn't overwrite the tsdata
    scFree_Instance(roominst);
    roominst=NULL;
  }
  displayed_room=getw(ooo);
  fread(&palette[0],sizeof(color),256,ooo);
  for (vv=0;vv<game.numdialog;vv++)
    fread(&dialog[vv].optionflags[0],sizeof(int),MAXTOPICOPTIONS,ooo);
  mouse_on_iface=getw(ooo);
  mouse_on_iface_button=getw(ooo);
  mouse_pushed_iface=getw(ooo);
  fclose(ooo);
  int curwas=cur_cursor;
  set_cursor_mode(cur_mode);
  set_mouse_cursor(curwas);
  int gstimer=play.gscript_timer;
  load_new_room(displayed_room,NULL);
  play.gscript_timer=gstimer;
  in_new_room=3;
  return 0;
}

#define ICONSPERLINE 4

struct DisplayInvItem {
  int num;
  int sprnum;
  };
int __actual_invscreen() {
  write_screen();
start_actinv:
  DisplayInvItem dii[MAX_INV];
  int numitems=0,ww,widest=0,highest=0;
  for (ww=0;ww<game.numinvitems;ww++) {
    if ((playerchar->inv[ww]>0) && (inv_item_names[ww][0]!=0)) {
      dii[numitems].num=ww;
      dii[numitems].sprnum=game.invinfo[ww].pic;
      int snn=dii[numitems].sprnum;
      if (spritewidth[snn]>widest) widest=spritewidth[snn];
      if (spriteheight[snn]>highest) highest=spriteheight[snn];
      numitems++;
      }
    }
  if (numitems<1) {
    char msg[60];
    strcpy(msg,get_language_text(28));
    strcat(msg," ");
    strcat(msg,get_language_text(24));
    Display(msg);
    cremovemenu();
    return -1;
  }
  widest+=sxmult*4;
  highest+=symult*4;
  int windowhit=highest*(numitems/ICONSPERLINE)+symult*30+symult*4;
  if ((numitems%ICONSPERLINE) !=0) windowhit+=highest;
  int windowwid=widest*ICONSPERLINE + sxmult*4;
  if (windowwid<(sxmult*105)) windowwid=sxmult*105;
  int windowxp=scrnwid/2-windowwid/2;
  int windowyp=scrnhit/2-windowhit/2;
  int buttonyp=windowyp+windowhit-(symult*30);
  wbutt(windowxp,windowyp,windowxp+windowwid,windowyp+windowhit);
  wsetcolor(0);
  int bartop=windowyp+symult*2;
  int barxp=windowxp+sxmult*2;
  wbar(barxp,bartop,windowxp+windowwid-sxmult*2,buttonyp-1);
  for (ww=0;ww<numitems;ww++) {
    block spof=images[dii[ww].sprnum];
    wputblock(barxp+1+(ww%4)*widest+widest/2-wgetblockwidth(spof)/2,
      bartop+1+(ww/4)*highest+highest/2-wgetblockheight(spof)/2,spof,1);
    }
  #define BUTTONWID spritewidth[2042]
  // Draw select, look and OK buttons
  wputblock(windowxp+2,buttonyp+symult*2,images[2041],0);
  wputblock(windowxp+3+BUTTONWID,buttonyp+symult*2,images[2042],0);
  wputblock(windowxp+4+BUTTONWID*2,buttonyp+symult*2,images[2043],0);
  domouse(1);
  set_mouse_cursor(CURS_ARROW);
  int toret=-1,wasonitem=-1;
  int cmode=CURS_ARROW;
  while (!kbhit()) {
    domouse(0);
    poll_mp3();
    int isonitem=((mousey-bartop)/highest)*ICONSPERLINE+(mousex-barxp)/widest;
    if (mousey<=bartop) isonitem=-1;
    if ((isonitem<0) | (isonitem>=numitems)) isonitem=-1;
    if (mgetbutton()==LEFT) {
      if ((mousey<windowyp) | (mousey>windowyp+windowhit) | (mousex<windowxp) | (mousex>windowxp+windowwid))
        continue;
      if (mousey<buttonyp) {
        int clickedon=isonitem;
        if (clickedon<0) continue;
        evblocknum=dii[clickedon].num;
        if (cmode==MODE_LOOK) {
          run_event_block_inv(&game.invcond[dii[clickedon].num],0);
          // in case the script did anything to the screen, redraw it
          domouse(2);
          cremovemenu();
          mainloop();
          write_screen();
          goto start_actinv;
          continue;
          }
        else if (cmode==MODE_USE) {
          // use objects on each other
          play.usedinv=toret;
          run_event_block_inv(&game.invcond[dii[clickedon].num],3,toret);
          domouse(2);
          goto start_actinv;
//          continue;
          }
        toret=dii[clickedon].num;
        game.mcurs[MODE_USE].pic=game.invinfo[toret].pic;
        game.mcurs[MODE_USE].hotx=spritewidth[game.invinfo[toret].pic]/2;
        game.mcurs[MODE_USE].hoty=spriteheight[game.invinfo[toret].pic]/2;
        set_mouse_cursor(MODE_USE);
        cmode=MODE_USE;
//        break
        continue;
        }
      else {
        int buton=(mousex-windowxp)-2;
        if (buton<0) continue;
        buton/=BUTTONWID;
        if (buton>=3) continue;
        if (buton==0) { toret=-1; cmode=MODE_LOOK; }
        else if (buton==1) { cmode=CURS_ARROW; toret=-1; }
        else break;
        set_mouse_cursor(cmode);
        }
      }
    else if (isonitem!=wasonitem) { domouse(2);
      int rectxp=barxp+1+(wasonitem%4)*widest;
      int rectyp=bartop+1+(wasonitem/4)*highest;
      if (wasonitem>=0) {
        wsetcolor(0);
        wrectangle(rectxp,rectyp,rectxp+widest-1,rectyp+highest-1);
        }
      if (isonitem>=0) { wsetcolor(14);//opts.invrectcol);
        rectxp=barxp+1+(isonitem%4)*widest;
        rectyp=bartop+1+(isonitem/4)*highest;
        wrectangle(rectxp,rectyp,rectxp+widest-1,rectyp+highest-1);
        }
      domouse(1);
      }
    wasonitem=isonitem;
  }
  while (kbhit()) getch();
  set_default_cursor();
  domouse(2);
  cremovemenu();
  return toret;
}

int invscreen() {
  int selt=__actual_invscreen();
  if (selt<0) return -1;
  playerchar->activeinv=selt;
  set_cursor_mode(MODE_USE);
  return selt;
  }

void sc_invscreen() {
  request_invscreen=1;
  }

void Wait(int n) {
  play.wait_counter=n;
  do_main_cycle(UNTIL_MOVEEND,(long)&play.wait_counter);
}

void DisableInterface() {
  play.disabled_user_interface++;
  set_mouse_cursor(CURS_WAIT);
}

void EnableInterface() {
  play.disabled_user_interface--;
  if (play.disabled_user_interface<1) {
    play.disabled_user_interface=0;
    set_default_cursor();
  }
}

void SetBackgroundFrame(int frnum) {
  if ((frnum<-1) | (frnum>=thisroom.num_bscenes))
    quit("!SetBackgrondFrame: invalid frame number specified");
  if (frnum<0) {
    play.bg_frame_locked=0;
    return;
  }
  play.bg_frame_locked=1;
  play.bg_frame=frnum;
}

void SetGlobalInt(int index,int valu) {
  if ((index<0) | (index>=MAXGSVALUES))
    quit("!SetGlobalInt: invalid index");
  play.globalscriptvars[index]=valu;
}

int GetGlobalInt(int index) {
  if ((index<0) | (index>=MAXGSVALUES))
    quit("!GetGlobalInt: invalid index");
  return play.globalscriptvars[index];
}

// ===========================================================================
// 2.20 script functions.
//
// Bodies follow the annotated disassembly of the 2.20 image in
// work/ags220/DELTA.md 3.4 (60 functions added in 2.20) and
// work/ags207/DELTA.md 3.4 (the 16 functions added in 2.07 and kept in 2.20;
// where the 2.20 body differs it is the 2.20 one that is written here).
// quit() strings are verbatim, including the original copy/paste bugs.
//
// NOT derived yet (so this file does not build as-is: nothing is instruction-
// matched and the 2.20 script engine rewrite, SCOM3/AGSScript, is not
// reconstructed):
//   * several callees changed signature in 2.20:
//       is_pos_in_sprite(x,y,ox,oy_top,pic,0,0,0)      (8 args; 2.06 has 5)
//       _display_at(xx,yy,wii,text,saved,fontid,-clr)  (7 args; 2.06 has 6)
//       the varargs formatter 0x94c04 (behaves like vsprintf, see 5.2)
//   * helpers known only by address are named helper_0xXXXX.
// ===========================================================================
extern void  delay(int ms);
extern block wnewblock(int x1, int y1, int x2, int y2);
extern int   get_region_at(int x, int y);
extern int   get_hotspot_at(int x, int y);
extern int   can_see_from(int x1, int y1, int x2, int y2);
extern void  mod_seek_pattern(int patnum);
extern int   audio_clip_is_playing(int slot);
extern int   read_save_slot_description(int slot, char *desc);
extern void  do_input_box(char *prompt, char *buf);
extern void  restore_game(int mode, int slot);
extern int   get_control_type(InterfaceElement *g, int objn);
extern int   find_overlay_of_type(int id);
extern void  helper_0xdc48(int object);       /* 2.20 0xdc48: per-object pre-step (5.2) */
extern void  blit_0xd92c(int x, int y, block bmp);  /* 2.20 0xd92c: blit sprite into abuf */
extern void  volume_all_channels(int vol, int chan); /* 2.20 0x54768 */
extern void  update_inv_cursor(int item);     /* 2.20 0xa464 */
extern void  save_guis(FILE *f);              /* 2.20 0x683c */
extern void  wdestroy_bitmap(block bmp);      /* 2.20 0x482cc */
extern int   walking_speed;                   /* 2.20 0xaf210 */
extern int   move_speed_global;               /* 2.20 0xf8c14 */
extern char  music_volume;                    /* 2.20 0xafb51 (1..5) */
extern int   pause_count;                     /* 2.20 0xbff58 */
extern int   crover_id;                       /* 2.20 0xc0390 */
extern scInstance *curscript;                 /* 2.20 0xc0240 */

// 2.20 helper 0x94c04: the varargs formatter used by CreateTextOverlay,
// SetTextOverlay and StrFormat.  Its exact identity is unresolved (5.2).
#define helper_0x94c04 vsprintf

// 2.20 helper 0x248c0: type code of control objn of GUI g (1 button,
// 2 label, 4 slider).  The 2.20 type field was not located; InterfaceButton's
// reserved_for_future is used as the placeholder slot.
int get_control_type(InterfaceElement *g, int objn) {
  return g->controls[objn]->reserved_for_future;
}

// 2.20 helper 0x7828: index of the overlay of the given (type) id, -1 if none.
int find_overlay_of_type(int id) {
  int cc;
  for (cc = 0; cc < numscreenover; cc++) {
    if (screenover[cc].type == id) return cc;
  }
  return -1;
}

// 2.20 helper 0x8060: called after every walkable-area change; the 2.06
// reconstruction rebuilds the walkable mask from play.walkable_areas_on.
// The 2.20 body is not reconstructed (5.2).
void helper_0x8060() {
  int cc;
  if (croom == NULL) return;
  for (cc = 1; cc <= MAX_WALK_AREAS; cc++) {
    if (play.walkable_areas_on[cc] == 0) ;   /* mask rebuild not derived */
  }
}

// ---------------------------------------------------------------------------
// AreCharactersColliding - 0x149f0 (NEW in 2.20)
// ---------------------------------------------------------------------------
int AreCharactersColliding(int cchar1, int cchar2) {
  if (!is_valid_character(cchar1)) quit("!AreCharactersColliding: invalid char1");
  if (!is_valid_character(cchar2)) quit("!AreCharactersColliding: invalid char2");

  CharacterInfo *chi1 = &game.chars[cchar1];
  CharacterInfo *chi2 = &game.chars[cchar2];

  if (chi1->room != chi2->room) return 0;
  if (chi1->y <= chi2->y - 5) return 0;
  if (chi1->y >= chi2->y + 5) return 0;

  int w1;
  if (play.char_sprwidth[cchar1] == 0) {
    int pic = views[chi1->view].frames[chi1->loop][chi1->frame].pic;
    w1 = spritewidth[pic];
  }
  else
    w1 = play.char_sprwidth[cchar1];

  int w2;
  if (play.char_sprwidth[cchar2] == 0) {
    int pic = views[chi2->view].frames[chi2->loop][chi2->frame].pic;
    w2 = spritewidth[pic];
  }
  else
    w2 = play.char_sprwidth[cchar2];

  w1 /= sxmult;
  w2 /= sxmult;

  int cx1 = chi1->x - w1 / 2;
  int cx2 = chi2->x - w2 / 2;
  return (cx1 >= cx2 - w1) && (cx1 <= cx2 + w2);
}

// ---------------------------------------------------------------------------
// CallGlobalScript - 0x18e6c (NEW in 2.20)
// ---------------------------------------------------------------------------
struct ScInstanceTail { char pad[0x34]; char *pending; };  /* measured +0x34 store */
void CallGlobalScript(char *scriptname) {
  if (inside_script) {
    /* 0x18e8b: sprintf(curscript+0x14, "!%s", "gscript_request"), then the
       pending pointer store at curscript+0x34 (0x18e9b). */
    sprintf((char *)curscript + 0x14, "!%s", "gscript_request");
    ((ScInstanceTail *)curscript)->pending = scriptname;
  }
  else
    /* 0x18eaf: 3-arg call (add $0xc) to run_text_script_iparam (0x7604), not 2iparam. */
    run_text_script_iparam(gameinst, "gscript_request", (int)scriptname);
}

// ---------------------------------------------------------------------------
// ChangeCharacterView - 0x1a014 (added in 2.07, 2.20 body)
// ---------------------------------------------------------------------------
void ChangeCharacterView(int charid, int viewnum) {
  if (!is_valid_character(charid))
    quit("!ChangeCharacterView: invalid character specified");
  viewnum--;
  CharacterInfo *chi = &game.chars[charid];
  chi->defview = viewnum;
  chi->view = viewnum;
  chi->animating = 0;
  chi->frame = 0;
  chi->wait = 0;
  // 2.20 extra vs 2.07: reset the loop if the new view has fewer loops
  if (views[viewnum].numframes[0] <= chi->loop)   /* 2.20: numloops at views+0 */
    chi->loop = 0;
}

// ---------------------------------------------------------------------------
// CreateGraphicOverlay - 0x11660 (NEW in 2.20)
// ---------------------------------------------------------------------------
int CreateGraphicOverlay(int xx, int yy, int slot, int trans) {
  int bmp = (int)create_bitmap(spritewidth[slot], spriteheight[slot]);
  wsetscreen((block)bmp);
  clear_to_color((block)bmp, bitmap_mask_color((block)bmp));
  wputblock(0, 0, images[slot], trans);
  int id = add_screen_overlay(xx, yy, 100 /*OVER_CUSTOM*/, (block)bmp);
  wsetscreen((block)abuf);
  return screenover[id].type;
}

// ---------------------------------------------------------------------------
// CreateTextOverlay - 0x11734 (NEW in 2.20)
// ---------------------------------------------------------------------------
int CreateTextOverlay(int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[0x1fc];
  va_list ap; va_start(ap, texx);
  helper_0x94c04(buf, texx, ap);
  va_end(ap);
  if (xx != 0x7530 /*OVR_AUTOPLACE*/) {
    xx  *= sxmult;
    yy  *= symult;
    wii *= sxmult;
  }
  if (wii <= 7) wii = scrnwid / 2;
  if (xx < 0)   xx = scrnwid / 2 - wii / 2;
  if (clr == 0) clr = 0x10;
  int saved = crover_id;
  crover_id = 2;
  _display_at(xx, yy, wii, texx, saved, fontid);
  /* UNRESOLVED: 7-arg tail call in the draft (_display_at(...,fontid,-clr)); the _display_at
     in this tree takes 6 args and is void. CreateTextOverlay return value not recovered. */
  return 0;
}

// ---------------------------------------------------------------------------
// DisableHotspot - 0x174b4 (NEW in 2.20)
// ---------------------------------------------------------------------------
void DisableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 19))
    quit("!DisableHotspot: invalid hotspot specified");
  *(char *)((char *)croom + 0x135c + hotspot) = 0;   // measured 0x174e6: mov BYTE PTR [edx+eax*1+0x135c],0
}

// ---------------------------------------------------------------------------
// DisplaySpeechBackground - 0x119a0 (NEW in 2.20)
// ---------------------------------------------------------------------------
int DisplaySpeechBackground(int charid, char *text) {
  int talkcolour = (game.chars[charid].flags & 0xff000000) >> 24;
  int ovrl = CreateTextOverlay(0x7530 /*OVR_AUTOPLACE; measured 0x119f8: push 0x7530*/, charid, scrnwid / 2, 1, -talkcolour, text);
  int idx = find_overlay_of_type(ovrl);
  screenover[idx].timeout =
      (strlen(text) / play.text_speed + 1) * frames_per_second;
  return ovrl;
}

// ---------------------------------------------------------------------------
// EnableHotspot - 0x1751c (NEW in 2.20)
// ---------------------------------------------------------------------------
void EnableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 19))
    quit("!EnableHotspot: invalid hotspot specified");
  *(char *)((char *)croom + 0x135c + hotspot) = 1;   // measured 0x1754e: mov BYTE PTR [edx+eax*1+0x135c],1
}

// ---------------------------------------------------------------------------
// FileReadInt / FileReadRawChar / FileReadRawInt / FileWriteInt
// (FileReadInt and FileWriteInt added in 2.07; the two Raw ones in 2.20)
// ---------------------------------------------------------------------------
int FileReadInt(FILE *f) {
  int ch = fgetc(f);
  if (ch != 'I') quit("!FileReadInt: File read back in wrong order");
  return getw(f);                    /* 2.20: get_int (0x94f38) */
}

int FileReadRawChar(FILE *f) { return fgetc(f); }

int FileReadRawInt(FILE *f) { return getw(f); }

void FileWriteInt(FILE *f, int valuetoWrite) {
  fputc('I', f);
  putw(valuetoWrite, f);             /* 2.20: putw (0x94edc) */
}

// ---------------------------------------------------------------------------
// FlipScreen - 0x175fc (NEW in 2.20)
// ---------------------------------------------------------------------------
void FlipScreen(int way) {
  if ((way < 0) || (way > 3)) quit("!FlipScreen: invalid argument (0-3)");
  play.screen_flipped = (short)way;
}

// ---------------------------------------------------------------------------
// FollowCharacter / FollowCharacterEx - 0x17e50 / 0x17dbc (NEW in 2.20)
// ---------------------------------------------------------------------------
void FollowCharacterEx(int cchar, int follow, int dist, int info) {
  if ((cchar < 0) || (cchar >= game.numcharacters) ||
      (follow < -1) || (follow >= game.numcharacters))
    quit("!FollowCharacter: Invalid character specified");
  *(short *)((char *)&game.chars[cchar] + 0x24) = (short)follow;
  *(short *)((char *)&game.chars[cchar] + 0x26) = (short)((dist << 8) | info);
}

void FollowCharacter(int cchar, int follow) {
  FollowCharacterEx(cchar, follow, 0x0a, 0x61);
}

// ---------------------------------------------------------------------------
// GetBackgroundFrame - 0x1a73c (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetBackgroundFrame(void) { return play.bg_frame; }

// ---------------------------------------------------------------------------
// GetCurrentMusic - 0x179a8 (added in 2.07, 2.20 body)
// ---------------------------------------------------------------------------
int GetCurrentMusic(void) { return play.cur_music_number; }

// ---------------------------------------------------------------------------
// GetGameSpeed - 0x18ee8 (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetGameSpeed(void) { return frames_per_second; }

// ---------------------------------------------------------------------------
// GetHotspotAt - 0x193bc (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetHotspotAt(int x, int y) {
  x += offsetx / sxmult;
  y += offsety / symult;
  if ((x >= thisroom.width) || (x < 0) || (y < 0) || (y >= thisroom.height))
    return 0;
  return get_hotspot_at(x, y);
}

// ---------------------------------------------------------------------------
// GetLocationType - 0x1943c (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetObjectAt(int, int);   /* defined below (0x16108) */
int GetLocationType(int x, int y) {
  if (*(int *)0xc0298 >= 0) return 0;   /* 2.20 global at 0xc0298 (unresolved) */
  x += offsetx / sxmult;
  y += offsety / symult;
  if ((x >= thisroom.width) || (x < 0) || (y < 0) || (y >= thisroom.height)) return 0;
  if (get_region_at(x, y) >= 0) return 2;
  if (GetObjectAt(x - offsetx / sxmult, y - offsety / symult) >= 0) return 3;
  if (get_hotspot_at(x, y) > 0) return 1;
  return 0;
}

// ---------------------------------------------------------------------------
// GetObjectAt - 0x16108 (NEW in 2.20; 2.20 rewrote it to pick the top object)
// ---------------------------------------------------------------------------
int GetObjectAt(int x, int y) {
  int best = -1, bestbase = -1;
  x += offsetx / sxmult;
  y += offsety / symult;
  for (int i = 0; i < croom->numobj; i++) {
    if (objs[i].on != 1) continue;
    int ox = objs[i].x;
    int oy = objs[i].y;
    int pic = objs[i].num;
    if (!is_pos_in_sprite(x, y, ox, oy - spriteheight[pic] / symult,
                          pic) /* UNRESOLVED: draft passed 3 extra 0 args */)
      continue;
    int base = objs[i].baseline;
    if (base <= 0) base = objs[i].y;
    if (bestbase > base) continue;
    best = i; bestbase = base;
  }
  return best;
}

// ---------------------------------------------------------------------------
// GetObjectX / GetObjectY - 0x168e8 / 0x1694c (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetObjectX(int object) {
  if (!is_valid_object(object)) quit("!GetObjectX: invalid object number");
  return objs[object].x;
}

int GetObjectY(int object) {
  if (!is_valid_object(object)) quit("!GetObjectY: invalid object number");
  return objs[object].y;
}

// ---------------------------------------------------------------------------
// GetSaveSlotDescription - 0x6eb8 (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetSaveSlotDescription(int slnum, char *description) {
  if (!read_save_slot_description(slnum, description)) {
    strcpy(description, "INVALID SLOT");
    return 0;
  }
  return 1;
}

// ---------------------------------------------------------------------------
// GetSliderValue - 0x18844 (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetSliderValue(int guin, int objn) {
  if ((guin < 0) || (guin >= numguis)) quit("!GetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) != 4 /*kButtonSlider*/)
    quit("!GetSliderValue: specified control is not a slider");
  return *(int *)((char *)guis[guin].controls[objn] + 0x28);   /* value */
}

// ---------------------------------------------------------------------------
// GetTime - 0x14d34 (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetTime(int what) {
  struct time t;
  struct date d;
  gettime(&t);
  getdate(&d);
  switch (what) {
    case 1: return (unsigned char)t.ti_hour;
    case 2: return (unsigned char)t.ti_min;
    case 3: return (unsigned char)t.ti_sec;
    case 4: return (signed char)d.da_day;
    case 5: return (signed char)d.da_mon;
    default: quit("!GetTime: invalid parameter passed");
  }
  return 0;
}

// ---------------------------------------------------------------------------
// GetViewportX / GetViewportY - 0x1a668 / 0x1a68c (NEW in 2.20)
// ---------------------------------------------------------------------------
int GetViewportX(void) { return offsetx / sxmult; }
int GetViewportY(void) { return offsety / symult; }

// ---------------------------------------------------------------------------
// InputBox - 0x17f60 (NEW in 2.20)
// ---------------------------------------------------------------------------
void InputBox(char *prompt, char *buffer) {
  setup_for_dialog();
  do_input_box(prompt, buffer);
  restore_after_dialog();
}

// ---------------------------------------------------------------------------
// IsMusicPlaying - 0x176e4 (NEW in 2.20)
// ---------------------------------------------------------------------------
int IsMusicPlaying(void) {
  if (*(int *)0xc0348) return 1;                                   /* CD audio */
  if (*(int *)0xc0310 && *(int *)0xfadc0 >= 0) return 1;           /* MOD/stream */
  if (*(int *)0xbff48 && (poll_mp3(), 1) /*UNRESOLVED: poll_mp3 is void here*/) return 1;
  if (*(int *)0xc03a8 && *(int *)0xc03ac >= 0 &&
      audio_clip_is_playing(*(int *)0xc03a4) >= 0) return 1;
  return 0;
}

// ---------------------------------------------------------------------------
// IsObjectAnimating - 0x169b4 (NEW in 2.20)
// ---------------------------------------------------------------------------
int IsObjectAnimating(int object) {
  if (!is_valid_object(object)) quit("!IsObjectAnimating: invalid object number");
  return objs[object].cycling != 0;
}

// ---------------------------------------------------------------------------
// IsSoundPlaying - 0x15230 (NEW in 2.20)
// ---------------------------------------------------------------------------
int IsSoundPlaying(void) {
  if (*(int *)0xc03a4 < 0) return 0;   // measured 0x15233: cmp DWORD PTR ds:0xc03a4,0
  return audio_clip_is_playing(*(int *)0xc03a4) >= 0;
}

// ---------------------------------------------------------------------------
// LoseInventory - 0x153f4 (added in 2.07; 2.20 body)
// ---------------------------------------------------------------------------
void LoseInventory(int item) {
  if ((item < 0) || (item > 99)) quit("!LoseInventory: invalid inventory number");
  if (playerchar->inv[item] > 0)
    playerchar->inv[item]--;
  if ((item == playerchar->activeinv) && (playerchar->inv[item] <= 0)) {
    playerchar->activeinv = -1;
    if (GetCursorMode() == MODE_USE)
      set_cursor_mode(MODE_WALK);
  }
  update_invorder();
}

// ---------------------------------------------------------------------------
// MergeObject - 0x13fc0 (NEW in 2.20)
// ---------------------------------------------------------------------------
void MergeObject(int object) {
  if (!is_valid_object(object)) quit("!MergeObject: invalid object specified");
  helper_0xdc48(object);                 /* per-object pre-step, 2.20 0xdc48 (5.2) */
  int oldabuf = (int)abuf;
  abuf = thisroom.ebscene[play.bg_frame];
  if (bitmap_color_depth(abuf) != bitmap_color_depth(images[object]))
    quit("!MergeObject: unable to merge object due to color depth differences");
  blit_0xd92c(objs[object].x * sxmult,
              objs[object].y * symult - spriteheight[objs[object].num],
              images[object]);
  abuf = (block)oldabuf;
  objs[object].on = 2;                   /* merged into the background */
}

// ---------------------------------------------------------------------------
// MoveCharacterBlocking - 0x1a528 (NEW in 2.20)
// ---------------------------------------------------------------------------
void MoveCharacterDirect(int, int, int);   /* defined below (0x19990) */
void MoveCharacterBlocking(int cchar, int x, int y, int direct) {
  if (direct) MoveCharacterDirect(cchar, x, y);
  else        MoveCharacter(cchar, x, y);
  do_main_cycle(2, &game.chars[cchar].walking);
}

// ---------------------------------------------------------------------------
// MoveCharacterDirect - 0x19990 (added in 2.07, 2.20 body)
// ---------------------------------------------------------------------------
void MoveCharacterDirect(int cchar, int x, int y) {
  walk_character(cchar, x, y, 1, 0);
}

// ---------------------------------------------------------------------------
// MoveCharacterStraight - 0x19a24 (NEW in 2.20)
// ---------------------------------------------------------------------------
void MoveCharacterStraight(int cchar, int x, int y) {
  if (!is_valid_character(cchar)) quit("!MoveCharacterStraight: invalid character specified");
  if (game.chars[cchar].room != displayed_room)
    quit("!MoveCharacterStraight: specified character not in current room");
  int x1 = x, y1 = y;
  move_speed_global = walking_speed;             /* 2.20 globals 0xf8c14 / 0xaf210 */
  if (!can_see_from(game.chars[cchar].x, game.chars[cchar].y, x, y)) {
    x1 = *(int *)0xf8c18;
    y1 = *(int *)0xf8c1c;
  }
  walk_character(cchar, x1, y1, 1, 0);
}

// ---------------------------------------------------------------------------
// MoveObjectDirect - 0x19b20 (NEW in 2.20)
// ---------------------------------------------------------------------------
void MoveObjectDirect(int object, int x, int y, int blocking) {
  move_object(object, x, y, blocking, 1);
}

// ---------------------------------------------------------------------------
// MoveOverlay - 0x11920 (NEW in 2.20)
// ---------------------------------------------------------------------------
void MoveOverlay(int id, int x, int y) {
  x *= sxmult;
  y *= symult;
  int idx = find_overlay_of_type(id);
  if (idx < 0) quit("!MoveOverlay: invalid overlay ID specified");
  screenover[idx].x = x;
  screenover[idx].y = y;
}

// ---------------------------------------------------------------------------
// PauseGame / UnPauseGame / IsGamePaused - 0x184ec / 0x184f8 / 0x184d0
// ---------------------------------------------------------------------------
void PauseGame(void) { pause_count++; }

void UnPauseGame(void) { pause_count--; }    /* unconditional in 2.20/2.07 */

// ---------------------------------------------------------------------------
// ReleaseViewport / SetViewport - 0x1a658 / 0x1a62c (NEW in 2.20)
// ---------------------------------------------------------------------------
void ReleaseViewport(void) { play.offsets_locked = 0; }

void SetViewport(int x, int y) {
  offsetx = x * sxmult;
  offsety = y * symult;
  play.offsets_locked = 1;
}

// ---------------------------------------------------------------------------
// RemoveOverlay - 0x11630 (NEW in 2.20)
// ---------------------------------------------------------------------------
void RemoveOverlay(int id) {
  if (find_overlay_of_type(id) < 0) quit("!RemoveOverlay: invalid overlay id passed");
  remove_screen_overlay(id);
}

// ---------------------------------------------------------------------------
// RemoveWalkableArea / RestoreWalkableArea - 0x173c8 / 0x17448
// (added in 2.07; 2.20 body uses play.walkable_areas_on at +0x440)
// ---------------------------------------------------------------------------
void RemoveWalkableArea(int area) {
  if ((area <= 0) || (area > MAX_WALK_AREAS))
    quit("!RemoveWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 0;
  helper_0x8060();
}

void RestoreWalkableArea(int area) {
  if ((area <= 0) || (area > MAX_WALK_AREAS))
    quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 1;
  helper_0x8060();
}

// ---------------------------------------------------------------------------
// ResetRoom - 0x18d00 (NEW in 2.20)
// ---------------------------------------------------------------------------
void ResetRoom(int roomnum) {
  if (roomnum == displayed_room) quit("!ResetRoom: cannot reset current room");
  if ((roomnum < 0) || (roomnum > MAX_ROOMS - 1)) quit("!ResetRoom: invalid room number");
  RoomStatus *rs = &roomstats[roomnum];
  if (rs->beenhere != 0) {
    if (rs->tsdata != NULL) free(rs->tsdata);
    rs->tsdata = NULL;
    rs->tsdatasize = 0;
  }
  rs->beenhere = 0;
}

// ---------------------------------------------------------------------------
// RestoreGameSlot - 0x6e7c (NEW in 2.20)
// ---------------------------------------------------------------------------
void RestoreGameSlot(int slot) {
  if (inside_script)
    *(int *)((char *)curscript + 0x0c) = slot;
  else
    restore_game(0, slot);
}

// ---------------------------------------------------------------------------
// SaveGameSlot - 0x1c454 (NEW in 2.20; 459 instructions)
// The 2.20 save header: signal, description, version 7, "2.20.154", screen
// height, fps, the two cursor-state ints, viewport x/y, loopcounter, global
// script data, rooms, GameState (0x468), MoveLists (60 * 0x110), GameStruct
// (0xBF84), characters, displayed room, palette (256 ints), dialog option
// flags, ... The steps marked ??? could not be transcribed (see 3.4.47).
// ---------------------------------------------------------------------------
void SaveGameSlot(int slot, char *descript) {
  char nametouse[20];
  sprintf(nametouse, "agssave.%03d", slot);
  FILE *f = fopen(nametouse, "wb");
  fwrite(sgsig, sgsiglen, 1, f);
  fputstring(descript, f);
  putw(7, f);                                  /* SGVERSION */
  fwrite("2.20.154", 8, 1, f);
  putw(scrnhit, f);   /* scrnheight does not exist in this tree; the screen height global is scrnhit */
  putw(frames_per_second, f);
  putw(cur_cursor, f);                         /* 0xc5b1c (unresolved which) */
  putw(cur_mode, f);                           /* 0xc5b20, provably cur_mode */
  putw(offsetx, f);
  putw(offsety, f);
  putw(loopcounter, f);
  int gdatasize = ToCodeINT(gameinst)[hdrDataSize];
  putw(gdatasize, f);
  fwrite(&scVar(gameinst, 0, void*), gdatasize, 1, f);
  if (roominst != NULL) {
    croom->tsdatasize = ToCodeINT(roominst)[hdrDataSize];
    if (croom->tsdata != NULL) free(croom->tsdata);
    croom->tsdata = (char*)malloc(croom->tsdatasize + 10);
    memcpy(croom->tsdata, &scVar(roominst, 0, void*), croom->tsdatasize);
  }
  int roomnum = find_highest_room_entered() + 1;
  putw(roomnum, f);
  fwrite(roomstats, sizeof(RoomStatus), roomnum, f);
  for (int i = 0; i < roomnum; i++)
    if (roomstats[i].tsdatasize > 0)
      fwrite(roomstats[i].tsdata, roomstats[i].tsdatasize, 1, f);

  fwrite(&play, sizeof(GameState), 1, f);      /* 0x468 bytes */
  fwrite(&mls[0], sizeof(MoveList), 60, f);
  fwrite(&game, sizeof(GameStruct), 1, f);     /* 0xBF84 bytes */
  fwrite(&game.chars[0], sizeof(CharacterInfo), game.numcharacters, f);
  putw(displayed_room, f);
  fwrite(&palette[0], sizeof(int), 0x100, f);
  for (int i = 0; i < game.numdialog; i++)
    fwrite(&dialog[i].optionflags[0], sizeof(int), MAXTOPICOPTIONS, f);
  putw(*(int *)0xc0298, f); putw(*(int *)0xc029c, f); putw(*(int *)0xc02a0, f);   /* measured 0x1c7f4/0x1c806/0x1c818: mov eax,ds:0xc0298 / 0xc029c / 0xc02a0 */
  putw(pause_count, f);
  putw(0x131158, f);                         /* ??? (see 3.4.47) */
  save_guis(f);                              /* 2.20: save_guis (0x683c) */
  putw(numscreenover, f);
  fwrite(screenover, 0x14, numscreenover, f);
  for (int i = 0; i < numscreenover; i++) {
    if (screenover[i].pic) {
      putw(screenover[i].pic->w, f);
      putw(screenover[i].pic->h, f);
      putw(bitmap_color_depth(screenover[i].pic), f);
      int bytes_per_pixel = (bitmap_color_depth(screenover[i].pic) + 7) / 8;
      for (int y = 0; y < screenover[i].pic->h; y++)
        fwrite(screenover[i].pic->line[y], 1, screenover[i].pic->w * bytes_per_pixel, f);
    }
  }
  fclose(f);
}

// ---------------------------------------------------------------------------
// SeekMODPattern - 0x17768 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SeekMODPattern(int patnum) {
  if (*(int *)0xbff48 && (poll_mp3(), 1) /*poll_mp3 is void here*/)
    mod_seek_pattern(patnum);
}

// ---------------------------------------------------------------------------
// SetActiveInventory - 0xae30 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetActiveInventory(int ninv) {
  if (ninv == -1) {
    playerchar->activeinv = -1;
    if (GetCursorMode() == MODE_USE) set_cursor_mode(MODE_WALK);
  }
  else {
    if ((ninv <= 0) || (ninv > 100)) quit("!SetActiveInventory: invalid inventory number");
    if (playerchar->inv[ninv] <= 0)
      quit("!SetActiveInventory: player doesn't have any of that inventory");
    update_inv_cursor(ninv);
    playerchar->activeinv = ninv;
    set_cursor_mode(MODE_USE);
  }
}

// ---------------------------------------------------------------------------
// SetButtonPic - 0x18994 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetButtonPic(int guin, int objn, int pictype, int newpic) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetButtonPic: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numcontrols))
    quit("!SetButtonPic: invalid object number");
  if (get_control_type(&guis[guin], objn) != 1 /*kButton*/)
    quit("!SetButtonPic: specified control is not a button");
  if ((pictype <= 0) || (pictype > 3)) quit("!SetButtonPic: invalid pic type");
  char *but = (char *)guis[guin].controls[objn];
  if (pictype == 1) {
    if (*(int *)(but + 0x68) == 0 && *(int *)(but + 0x64) == 0)
      *(int *)(but + 0x60) = newpic;          /* default pic, if none set */
    *(int *)(but + 0x54) = newpic;
  }
  else if (pictype == 2) {
    if (*(int *)(but + 0x68) != 0 && *(int *)(but + 0x64) == 0)
      *(int *)(but + 0x60) = newpic;
    *(int *)(but + 0x58) = newpic;
  }
  else {
    if (*(int *)(but + 0x64) != 0)
      *(int *)(but + 0x60) = newpic;
    *(int *)(but + 0x5c) = newpic;
  }
}

// ---------------------------------------------------------------------------
// SetCharacterClickable - 0x1a104 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetCharacterClickable(int charid, int clickable) {
  if (!is_valid_character(charid)) quit("!SetCharacterClickable: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->flags &= ~CHF_NOINTERACT;
  if (!clickable) chi->flags |= CHF_NOINTERACT;
}

// ---------------------------------------------------------------------------
// SetCharacterIdle - 0x17e98 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetCharacterIdle(int charid, int idleview, int timeout) {
  if (!is_valid_character(charid)) quit("!SetCharacterIdle: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->reserved[0] = idleview - 1;                 /* +0x28 idleview (2.06: reserved[0]) */
  *(short *)((char *)chi + 0x2c) = (short)timeout; /* idletime */
  *(short *)((char *)chi + 0x2e) = (short)timeout; /* idleleft */
}

// ---------------------------------------------------------------------------
// SetCharacterSpeed - 0x19bd8 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetCharacterSpeed(int charid, int speed) {
  if (!is_valid_character(charid)) quit("!SetCharacterSpeed: invalid character");
  if ((speed <= 0) || (speed > 50)) quit("!SetCharacterSpeed: invalid speed value");
  CharacterInfo *chi = &game.chars[charid];
  if (chi->walking != 0)
    quit("!SetCharacterSpeed: cannot change speed while walking");
  chi->walkspeed = (short)speed;
}

// ---------------------------------------------------------------------------
// SetCharacterTransparency - 0x13a10 (NEW in 2.20; quit strings say "object")
// ---------------------------------------------------------------------------
void SetCharacterTransparency(int charid, int trans) {
  if (!is_valid_character(charid)) quit("!SetCharTransparent: invalid object number specified");
  if ((trans < 0) || (trans > 100))
    quit("!SetCharTransparent: transparency value must be between 0 and 100");
  CharacterInfo *chi = &game.chars[charid];
  if (trans == 0)
    *(short *)((char *)chi + 0x30) = 0;
  else
    *(short *)((char *)chi + 0x30) = (short)((100 - trans) * 25 / 10);
}

// ---------------------------------------------------------------------------
// SetGUIPosition - 0x18410 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetGUIPosition(int guin, int x, int y) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetGUIPosition: invalid GUI number");
  if ((x < 0) || (y < 0) || (x > 319) || (y > 199))
    quit("!SetGUIPosition: co-ordinates must lie in range (0,0) - (319,199)");
  guis[guin].x = x * sxmult;
  guis[guin].y = y * symult;
}

// ---------------------------------------------------------------------------
// SetInvItemPic - 0xa71c (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetInvItemPic(int item, int newpic) {
  if ((item <= 1) || (item > game.numinvitems))
    quit("!SetInvItemPic: invalid inventory item specified");
  game.invinfo[item].pic = newpic;          /* stride 0x14, field 0 */
  if (cur_mode == MODE_USE && playerchar->activeinv == item) {
    update_inv_cursor(item);
    set_mouse_cursor(cur_mode);
  }
}

// ---------------------------------------------------------------------------
// SetLabelText - 0x18598 (added in 2.07, 2.20 body; typo "SetLabelTexT")
// ---------------------------------------------------------------------------
void SetLabelText(int guin, int objn, char *text) {
  if (strlen(text) > 190) quit("!SetLabelText: text too long");
  if ((guin < 0) || (guin >= numguis)) quit("!SetLabelText: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numcontrols))
    quit("!SetLabelTexT: invalid object number");     /* capital T verbatim */
  if (get_control_type(&guis[guin], objn) != 2 /*kLabel*/)
    quit("!SetLabelText: specified control is not a label");
  strcpy((char *)guis[guin].controls[objn] + 0x20, text);
}

// ---------------------------------------------------------------------------
// SetMusicMasterVolume - 0x178f8 (added in 2.07; quit string says
// "SetSoundVolume" in 2.07 and in 2.20 - verbatim)
// ---------------------------------------------------------------------------
void SetMusicMasterVolume(int vol) {
  if ((vol < 0) || (vol > 100))
    quit("!SetSoundVolume: invalid volume - must be from 0-100");
  play.music_master_volume = vol + 60;
  update_music_volume();
}

// ---------------------------------------------------------------------------
// SetMusicRepeat - 0x179bc (added in 2.07)
// ---------------------------------------------------------------------------
void SetMusicRepeat(int repeat) { play.music_repeat = repeat; }

// ---------------------------------------------------------------------------
// SetMusicVolume - 0x17890 (added in 2.07; 2.20 writes the music_volume global)
// ---------------------------------------------------------------------------
void SetMusicVolume(int vol) {
  if ((vol <= 0) || (vol > 5))
    quit("!SetMusicVolume: invalid volume number. Must be from 1 to 5.");
  music_volume = (char)vol;
  update_music_volume();
}

// ---------------------------------------------------------------------------
// SetObjectTransparency - 0x138a0 (NEW in 2.20; quit string says "object" too)
// ---------------------------------------------------------------------------
/* Measured 2.20 ObjectInfo: bases 0xcf76c, stride 0x20 (shl $5 at 0x13917),
   int transparency at +0x08 (dword stores 0x1392c / 0x1398d).  RoomObject in
   acruntim.h is the 2.06 28-byte layout; this mirrors the measured 2.20 one. */
struct Objs20 { int x, y; int transparency; char pad[0x14]; };
void SetObjectTransparency(int object, int trans) {
  if (!is_valid_object(object)) quit("!SetObjectTransparent: invalid object number specified");
  if ((trans < 0) | (trans > 100))
    quit("!SetObjectTransparent: transparency value must be between 0 and 100");
  if (trans == 0) {
    ((Objs20 *)objs)[object].transparency = 0;
    return;
  }
  ((Objs20 *)objs)[object].transparency = (100 - trans) * 25 / 10;
}

// ---------------------------------------------------------------------------
// SetScreenTransition - 0x12ba0 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetScreenTransition(int newtrans) {
  if ((newtrans < 0) || (newtrans > 2)) quit("!SetScreenTransition: invalid transition type");
  play.next_screen_transition = newtrans;
}

// ---------------------------------------------------------------------------
// SetSkipSpeech - 0x12c00 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetSkipSpeech(int newmode) {
  if ((newmode < 0) || (newmode > 2))
    quit("!SetSkipSpeech: invalid skip mode specified (0,1,2)");
  play.skip_display = newmode;
}

// ---------------------------------------------------------------------------
// SetSliderValue - 0x18710 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetSliderValue(int guin, int objn, int value) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) != 4 /*kButtonSlider*/)
    quit("!SetSliderValue: specified control is not a slider");
  char *sl = (char *)guis[guin].controls[objn];
  if (value > *(int *)(sl + 0x24)) value = *(int *)(sl + 0x24);   /* max */
  if (value < *(int *)(sl + 0x20)) value = *(int *)(sl + 0x20);   /* min */
  *(int *)(sl + 0x28) = value;                                     /* value */
}

// ---------------------------------------------------------------------------
// SetSoundVolume - 0x1796c (added in 2.07; 2.20 calls one volume helper)
// ---------------------------------------------------------------------------
void SetSoundVolume(int vol) {
  if ((vol < 0) || (vol > 255)) quit("!SetSoundVolume: invalid volume - must be from 0-255");
  volume_all_channels(vol, -1);
}

// ---------------------------------------------------------------------------
// SetTalkingColor - 0x19cb8 (NEW in 2.20; typo "SetTAlkingColor" verbatim)
// ---------------------------------------------------------------------------
void SetTalkingColor(int charid, int color) {
  if (!is_valid_character(charid)) quit("!SetTalkingColor: invalid character");
  if ((color < 0) || (color > 255)) quit("!SetTAlkingColor: invalid colour specified");
  game.chars[charid].flags = (game.chars[charid].flags & 0x00ffffff) | (color << 24);
}

// ---------------------------------------------------------------------------
// SetTextOverlay - 0x1187c (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetTextOverlay(int ovrid, int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[0x1fc];
  va_list ap; va_start(ap, texx);
  helper_0x94c04(buf, texx, ap);
  va_end(ap);
  RemoveOverlay(ovrid);
  crover_id = ovrid;
  if (CreateTextOverlay(xx, yy, wii, fontid, clr, buf) != ovrid)
    quit("SetTextOverlay internal error: inconsistent type ids");
}

// ---------------------------------------------------------------------------
// SetVoiceMode - 0x11cf8 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetVoiceMode(int newmod) {
  if ((newmod < 0) || (newmod > 2))
    quit("!SetVoiceMode: invalid mode number (must be 0,1,2)");
  if (play.want_speech >= 0)
    play.want_speech = newmod;
}

// ---------------------------------------------------------------------------
// SetWalkBehindBase - 0x17590 (NEW in 2.20)
// ---------------------------------------------------------------------------
void SetWalkBehindBase(int area, int baseline) {
  if ((area <= 0) || (area > 14)) quit("!SetWalkBehindBase: invalid walk-behind area specified");
  *(short *)((char *)croom + 0x1370 + area * 2) = (short)baseline;   // measured 0x175ce: mov WORD PTR [edx+eax*1+0x1370],cx
}

// ---------------------------------------------------------------------------
// ShakeScreen - 0x191d0 (added in 2.07; 2.20 body rewritten)
// ---------------------------------------------------------------------------
void ShakeScreen(int amount) {
  int oldabuf = (int)abuf;
  amount *= symult;
  abuf = _old_screen;                          /* 2.20 0xf9f9c screen block */
  block tmp = wnewblock(0, 0, scrnwid - 1, scrnhit - 1);
  for (int i = 0; i <= 39; i++) {
    delay(50);
    if ((i & 1) == 0) wputblock(0, 0, tmp, 0);
    else              wputblock(0, amount, tmp, 0);
  }
  wputblock(0, 0, tmp, 0);
  destroy_bitmap(tmp);
  abuf = (block)oldabuf;
}

// ---------------------------------------------------------------------------
// StopDialog - 0x18f20 (NEW in 2.20)
// ---------------------------------------------------------------------------
void StopDialog(void) {
  if (play.stop_dialog_at_end == 0)
    quit("!StopDialog: not in a dialog script");
  play.stop_dialog_at_end = DIALOG_STOP;
}

// ---------------------------------------------------------------------------
// StrFormat - 0x1ac58 (NEW in 2.20)
// ---------------------------------------------------------------------------
void StrFormat(char *dest, char *fmt, ...) {
  char buf[0x190];
  va_list ap; va_start(ap, fmt);
  helper_0x94c04(buf, fmt, ap);
  va_end(ap);
  strncpy(dest, buf, 200);
  dest[199] = 0;
}

// ---------------------------------------------------------------------------
// StringToInt - 0x14cf4 (NEW in 2.20)
// ---------------------------------------------------------------------------
int StringToInt(char *s) { return atoi(s); }

// ---------------------------------------------------------------------------
// UpdatePalette - 0x6bcc (NEW in 2.20; registered as setpal in 2.20)
// ---------------------------------------------------------------------------
void UpdatePalette(void) {
  set_pallete_range(palette, 0, 255, 0);
}

void setup_script_exports() {
  scAdd_External_Symbol("AddInventory",(void *)add_inventory);
  scAdd_External_Symbol("AnimateObject",(void *)AnimateObject);
  scAdd_External_Symbol("AreCharactersColliding",(void *)AreCharactersColliding);
  scAdd_External_Symbol("AreCharObjColliding",(void *)AreCharObjColliding);
  scAdd_External_Symbol("AreObjectsColliding",(void *)AreObjectsColliding);
  scAdd_External_Symbol("CallGlobalScript",(void *)CallGlobalScript);
  scAdd_External_Symbol("CapturedPrint",(void *)CapturedPrint);
  scAdd_External_Symbol("CaptureScreen",(void *)CaptureScreen);
  scAdd_External_Symbol("CDAudio",(void *)cd_player_control);
  scAdd_External_Symbol("ChangeCharacterView",(void *)ChangeCharacterView);
  scAdd_External_Symbol("CreateGraphicOverlay",(void *)CreateGraphicOverlay);
  scAdd_External_Symbol("CreateTextOverlay",(void *)CreateTextOverlay);
  scAdd_External_Symbol("CyclePalette",(void *)CyclePalette);
  scAdd_External_Symbol("Debug",(void *)script_debug);
  scAdd_External_Symbol("DisableCursorMode",(void *)disable_cursor_mode);
  scAdd_External_Symbol("DisableHotspot",(void *)DisableHotspot);
  scAdd_External_Symbol("DisableInterface",(void *)DisableInterface);
  scAdd_External_Symbol("Display",(void *)Display);
  scAdd_External_Symbol("DisplayAt",(void *)DisplayAt);
  scAdd_External_Symbol("DisplayMessage",(void *)DisplayMessage);
  scAdd_External_Symbol("DisplaySpeech",(void *)__sc_displayspeech);
  scAdd_External_Symbol("DisplaySpeechBackground",(void *)DisplaySpeechBackground);
  scAdd_External_Symbol("EnableCursorMode",(void *)enable_cursor_mode);
  scAdd_External_Symbol("EnableHotspot",(void *)EnableHotspot);
  scAdd_External_Symbol("EnableInterface",(void *)EnableInterface);
  scAdd_External_Symbol("EndCapture",(void *)EndCapture);
  scAdd_External_Symbol("FaceCharacter",(void *)FaceCharacter);
  scAdd_External_Symbol("FaceLocation",(void *)FaceLocation);
  scAdd_External_Symbol("FadeIn",(void *)FadeIn);
  scAdd_External_Symbol("FadeOut",(void *)FadeOut);
  scAdd_External_Symbol("FileClose",(void *)FileClose);
  scAdd_External_Symbol("FileOpen",(void *)FileOpen);
  scAdd_External_Symbol("FileRead",(void *)FileRead);
  scAdd_External_Symbol("FileReadInt",(void *)FileReadInt);
  scAdd_External_Symbol("FileReadRawChar",(void *)FileReadRawChar);
  scAdd_External_Symbol("FileReadRawInt",(void *)FileReadRawInt);
  scAdd_External_Symbol("FileWrite",(void *)FileWrite);
  scAdd_External_Symbol("FileWriteInt",(void *)FileWriteInt);
  scAdd_External_Symbol("FlipScreen",(void *)FlipScreen);
  scAdd_External_Symbol("FollowCharacter",(void *)FollowCharacter);
  scAdd_External_Symbol("FollowCharacterEx",(void *)FollowCharacterEx);
  scAdd_External_Symbol("GetBackgroundFrame",(void *)GetBackgroundFrame);
  scAdd_External_Symbol("GetCurrentMusic",(void *)GetCurrentMusic);
  scAdd_External_Symbol("GetCursorMode",(void *)GetCursorMode);
  scAdd_External_Symbol("GetGameSpeed",(void *)GetGameSpeed);
  scAdd_External_Symbol("GetGlobalInt",(void *)GetGlobalInt);
  scAdd_External_Symbol("GetHotspotAt",(void *)GetHotspotAt);
  scAdd_External_Symbol("GetInvName",(void *)GetInvName);
  scAdd_External_Symbol("GetLanguageString",(void *)GetLanguageString);
  scAdd_External_Symbol("GetLocationName",(void *)GetLocationName);
  scAdd_External_Symbol("GetLocationType",(void *)GetLocationType);
  scAdd_External_Symbol("GetObjectAt",(void *)GetObjectAt);
  scAdd_External_Symbol("GetObjectX",(void *)GetObjectX);
  scAdd_External_Symbol("GetObjectY",(void *)GetObjectY);
  scAdd_External_Symbol("GetPlayerCharacter",(void *)GetPlayerCharacter);
  scAdd_External_Symbol("GetSaveSlotDescription",(void *)GetSaveSlotDescription);
  scAdd_External_Symbol("GetSliderValue",(void *)GetSliderValue);
  scAdd_External_Symbol("GetTime",(void *)GetTime);
  scAdd_External_Symbol("GetViewportX",(void *)GetViewportX);
  scAdd_External_Symbol("GetViewportY",(void *)GetViewportY);
  scAdd_External_Symbol("GiveScore",(void *)GiveScore);
  scAdd_External_Symbol("InputBox",(void *)InputBox);
  scAdd_External_Symbol("InterfaceOff",(void *)InterfaceOff);
  scAdd_External_Symbol("InterfaceOn",(void *)InterfaceOn);
  scAdd_External_Symbol("InventoryScreen",(void *)sc_invscreen);
  scAdd_External_Symbol("IsGamePaused",(void *)IsGamePaused);
  scAdd_External_Symbol("IsMusicPlaying",(void *)IsMusicPlaying);
  scAdd_External_Symbol("IsObjectAnimating",(void *)IsObjectAnimating);
  scAdd_External_Symbol("IsSoundPlaying",(void *)IsSoundPlaying);
  scAdd_External_Symbol("LoseInventory",(void *)LoseInventory);
  scAdd_External_Symbol("MergeObject",(void *)MergeObject);
  scAdd_External_Symbol("MoveCharacter",(void *)MoveCharacter);
  scAdd_External_Symbol("MoveCharacterBlocking",(void *)MoveCharacterBlocking);
  scAdd_External_Symbol("MoveCharacterDirect",(void *)MoveCharacterDirect);
  scAdd_External_Symbol("MoveCharacterStraight",(void *)MoveCharacterStraight);
  scAdd_External_Symbol("MoveCharacterToHotspot",(void *)MoveCharacterToHotspot);
  scAdd_External_Symbol("MoveCharacterToObject",(void *)MoveCharacterToObject);
  scAdd_External_Symbol("MoveObject",(void *)MoveObject);
  scAdd_External_Symbol("MoveObjectDirect",(void *)MoveObjectDirect);
  scAdd_External_Symbol("MoveOverlay",(void *)MoveOverlay);
  scAdd_External_Symbol("NewRoom",(void *)NewRoom);
  scAdd_External_Symbol("NewRoomEx",(void *)NewRoomEx);
  scAdd_External_Symbol("ObjectOff",(void *)ObjectOff);
  scAdd_External_Symbol("ObjectOn",(void *)ObjectOn);
  scAdd_External_Symbol("PauseGame",(void *)PauseGame);
  scAdd_External_Symbol("PlayFlic",(void *)play_flc_file);
  scAdd_External_Symbol("PlayMusic",(void *)newmusic);
  scAdd_External_Symbol("PlaySound",(void *)play_audio_clip_by_index);
  scAdd_External_Symbol("ProcessClick",(void *)ProcessClick);
  scAdd_External_Symbol("QuitGame",(void *)QuitGame);
  scAdd_External_Symbol("Random",(void *)__Rand);
  scAdd_External_Symbol("RefreshMouse",(void *)RefreshMouse);
  scAdd_External_Symbol("ReleaseCharacterView",(void *)ReleaseCharacterView);
  scAdd_External_Symbol("ReleaseViewport",(void *)ReleaseViewport);
  scAdd_External_Symbol("RemoveOverlay",(void *)RemoveOverlay);
  scAdd_External_Symbol("RemoveWalkableArea",(void *)RemoveWalkableArea);
  scAdd_External_Symbol("ResetRoom",(void *)ResetRoom);
  scAdd_External_Symbol("RestartGame",(void *)restart_game);
  scAdd_External_Symbol("RestoreGameDialog",(void *)restore_game_dialog);
  scAdd_External_Symbol("RestoreGameSlot",(void *)RestoreGameSlot);
  scAdd_External_Symbol("RestoreWalkableArea",(void *)RestoreWalkableArea);
  scAdd_External_Symbol("RunDialog",(void *)RunDialog);
  scAdd_External_Symbol("SaveGameDialog",(void *)save_game_dialog);
  scAdd_External_Symbol("SaveGameSlot",(void *)SaveGameSlot);
  scAdd_External_Symbol("SaveScreenShot",(void *)SaveScreenShot);
  scAdd_External_Symbol("SeekMODPattern",(void *)SeekMODPattern);
  scAdd_External_Symbol("SetActiveInventory",(void *)SetActiveInventory);
  scAdd_External_Symbol("SetBackgroundFrame",(void *)SetBackgroundFrame);
  scAdd_External_Symbol("SetButtonPic",(void *)SetButtonPic);
  scAdd_External_Symbol("SetCharacterClickable",(void *)SetCharacterClickable);
  scAdd_External_Symbol("SetCharacterIdle",(void *)SetCharacterIdle);
  scAdd_External_Symbol("SetCharacterSpeed",(void *)SetCharacterSpeed);
  scAdd_External_Symbol("SetCharacterTransparency",(void *)SetCharacterTransparency);
  scAdd_External_Symbol("SetCharacterView",(void *)SetCharacterView);
  scAdd_External_Symbol("SetCursorMode",(void *)set_cursor_mode);
  scAdd_External_Symbol("SetDefaultCursor",(void *)set_default_cursor);
  scAdd_External_Symbol("SetDialogOption",(void *)SetDialogOption);
  scAdd_External_Symbol("SetGameSpeed",(void *)SetGameSpeed);
  scAdd_External_Symbol("SetGlobalInt",(void *)SetGlobalInt);
  scAdd_External_Symbol("SetGUIPosition",(void *)SetGUIPosition);
  scAdd_External_Symbol("SetInvItemPic",(void *)SetInvItemPic);
  scAdd_External_Symbol("SetLabelText",(void *)SetLabelText);
  scAdd_External_Symbol("SetMouseCursor",(void *)set_mouse_cursor);
  scAdd_External_Symbol("SetMusicMasterVolume",(void *)SetMusicMasterVolume);
  scAdd_External_Symbol("SetMusicRepeat",(void *)SetMusicRepeat);
  scAdd_External_Symbol("SetMusicVolume",(void *)SetMusicVolume);
  scAdd_External_Symbol("SetObjectFrame",(void *)SetObjectFrame);
  scAdd_External_Symbol("SetObjectGraphic",(void *)SetObjectGraphic);
  scAdd_External_Symbol("SetObjectTransparency",(void *)SetObjectTransparency);
  scAdd_External_Symbol("SetObjectView",(void *)SetObjectView);
  scAdd_External_Symbol("SetPalRGB",(void *)SetPalRGB);
  scAdd_External_Symbol("SetPlayerCharacter",(void *)SetPlayerCharacter);
  scAdd_External_Symbol("SetScreenTransition",(void *)SetScreenTransition);
  scAdd_External_Symbol("SetSkipSpeech",(void *)SetSkipSpeech);
  scAdd_External_Symbol("SetSliderValue",(void *)SetSliderValue);
  scAdd_External_Symbol("SetSoundVolume",(void *)SetSoundVolume);
  scAdd_External_Symbol("SetTalkingColor",(void *)SetTalkingColor);
  scAdd_External_Symbol("SetTextOverlay",(void *)SetTextOverlay);
  scAdd_External_Symbol("SetViewport",(void *)SetViewport);
  scAdd_External_Symbol("SetVoiceMode",(void *)SetVoiceMode);
  scAdd_External_Symbol("SetWalkBehindBase",(void *)SetWalkBehindBase);
  scAdd_External_Symbol("ShakeScreen",(void *)ShakeScreen);
  scAdd_External_Symbol("StopDialog",(void *)StopDialog);
  scAdd_External_Symbol("StopMoving",(void *)StopMoving);
  scAdd_External_Symbol("StrCat",(void *)_sc_strcat);
  scAdd_External_Symbol("StrComp",(void *)strcmp);
  scAdd_External_Symbol("StrCopy",(void *)strcpy);
  scAdd_External_Symbol("StrFormat",(void *)StrFormat);
  scAdd_External_Symbol("StringToInt",(void *)StringToInt);
  scAdd_External_Symbol("StrLen",(void *)strlen);
  scAdd_External_Symbol("UnPauseGame",(void *)UnPauseGame);
  scAdd_External_Symbol("UpdatePalette",(void *)UpdatePalette);
  scAdd_External_Symbol("Wait",(void *)Wait);
  scAdd_External_Symbol("interface",&game.iface);
  scAdd_External_Symbol("game",&play);
  scAdd_External_Symbol("gs_globals",&play.globalvars[0]);
  scAdd_External_Symbol("mouse",&scmouse);
  scAdd_External_Symbol("palette",&palette[0]);
  scAdd_External_Symbol("system",&scsystem);
}
void mainloop() {
  our_eip=1;
  timerloop=0;
  setevent(EV_TEXTSCRIPT,TS_REPEAT);
  setevent(EV_RUNEVBLOCK,EVB_ROOM,0,6);
  // run this immediately to make sure it gets done before fade-in
  // (player enters screen)
  if ((in_new_room>0) & (in_new_room!=3))
    setevent(EV_RUNEVBLOCK,EVB_ROOM,0,5);
  // check if he's standing on a hotspot
  int onhs=getpixel(thisroom.lookat,playerchar->x,playerchar->y);
  // run Stands on Hotspot event
  setevent(EV_RUNEVBLOCK,EVB_HOTSPOT,onhs,0);
  check_controls();
  our_eip=2;
  if ((debug_flags & DBG_NOUPDATE)!=0) ;
  else if (game_paused==0) update_stuff();
  mouse_on_iface=-1;
  our_eip=3;
  draw_screen_background();
  if (libamp_loaded!=0) {
    if (amp_decode()<0) {
      unload_amp();
      libamp_loaded=0;
    }
  }
  our_eip=4;
  draw_topbar();
  our_eip=5;
  update_screen();
  our_eip=6;
  if (in_new_room>0) {
    setevent(EV_FADEIN,0,0,0);
    if (in_new_room==2)  // first time enters screen
      setevent(EV_RUNEVBLOCK,EVB_ROOM,0,4);
    if (in_new_room!=3)  // enters screen after fade-in
      setevent(EV_RUNEVBLOCK,EVB_ROOM,0,7);
  }
  in_new_room=0;
  processallevents(numevents,event);
  numevents=0;
  our_eip=7;
  poll_mp3();
  if (play.bg_anim_delay>0) play.bg_anim_delay--;
  else if (play.bg_frame_locked==0) {
    play.bg_anim_delay=thisroom.bscene_anim_speed;
    play.bg_frame++;
    if (play.bg_frame>=thisroom.num_bscenes)
      play.bg_frame=0;
  }
  loopcounter++;
  if (play.wait_counter>0) play.wait_counter--;
#ifndef WINDOWS_VERSION
  gettime(&t2);
  if (wtimer(t1,t2)>100) {
    gettime(&t1);
    fps=loopcounter-lastcounter;
    lastcounter=loopcounter;
  }
#endif
  while (timerloop==0) ;
}

int check_write_access() {
  struct diskfree_t df;
  unsigned long freebytes=0;
  if (!_dos_getdiskfree(0,&df)) {
    freebytes = (unsigned long)df.avail_clusters *
                (unsigned long)df.bytes_per_sector *
                (unsigned long)df.sectors_per_cluster;
  }
  if (freebytes<200000) return 0;
  FILE*yy=fopen("~tmptest.tmp","wb");
  if (yy==NULL)
    return 0;
  fwrite("just to test the drive free space",30,1,yy);
  fclose(yy);
  if (remove("~tmptest.tmp"))
    return 0;
  return 1;
}

void run_setup() {
#ifndef WINDOWS_VERSION
  setupmain();
#endif
  }

int main_game_loop() {
  mainloop();
  if (restrict_until==0) ;
  else {
    if (restrict_until==UNTIL_MOVEEND) {
      short*wkptr=(short*)user_disabled_data;
      if (wkptr[0]<1) restrict_until=0; }
    else if (restrict_until==UNTIL_CHARIS0) {
      char*chptr=(char*)user_disabled_data;
      if (chptr[0]==0) restrict_until=0; }
    else if (restrict_until==UNTIL_NEGATIVE) {
      short*wkptr=(short*)user_disabled_data;
      if (wkptr[0]<0) restrict_until=0; }
    else if (restrict_until==UNTIL_NOOVERLAY) {
      if (is_text_overlay<1) restrict_until=0; }
    else quit("loop_until: unknown until event");
    if (restrict_until==0) {
      set_default_cursor();
      play.disabled_user_interface--;
      if (user_disabled_for==FOR_ANIMATION)
        run_animation((FullAnimation*)user_disabled_data2,user_disabled_data3);
      else if (user_disabled_for==FOR_EXITLOOP) {
        user_disabled_for=0; return -1; }
      else if (user_disabled_for==FOR_SCRIPT) {
        quit("err: user_dis: FOR_SCript");
      }
      user_disabled_for=0;
    }
  }
  return 0;
}

void do_main_cycle(int untilwhat,int daaa) {
  main_loop_until(untilwhat,daaa,0);
  user_disabled_for=FOR_EXITLOOP;
  while (main_game_loop()==0) ;
}

int init_cd_player()
{
#ifndef WINDOWS_VERSION
  use_cdplayer=0;
  numcddrives=cd_installed();
  if (numcddrives==0) return -1;
  if (cd_getversion()<MSCDEX_MIN_VERSION) return -2;
  cd_getdriveletters(cd_driveletters);
  cddrive=cd_driveletters[0];
  use_cdplayer=1;
  return 0;
#else
  use_cdplayer=0;
  return -1;
#endif
}

//char datname[80]="ac.clb";
char*ac_config_file="acsetup.cfg";
char conffilebuf[80];

int main(int argc,char*argv[]) {
  cfopenpriority=2;
  int ee,bb;
#ifndef WINDOWS_VERSION
  printf("Adventure Creator v" AC_VERSION_TEXT "Interpreter\n"
         "Copyright (c) 1999 Chris Jones\n"
         "ACI version " ACI_VERSION_TEXT "\n");
#endif
  if ((argc>1) && (argv[1][1]=='?'))
    return 0;
  debug_flags=0;
  for (ee=1;ee<argc;ee++) {
    if (argv[ee][1]=='?') return 0;
    if (stricmp(argv[ee],"-noiface")==0) debug_flags|=DBG_NOIFACE;
    else if (stricmp(argv[ee],"-nosprdisp")==0) debug_flags|=DBG_NODRAWSPRITES;
    else if (stricmp(argv[ee],"-nospr")==0) debug_flags|=DBG_NOOBJECTS;
    else if (stricmp(argv[ee],"-noupdate")==0) debug_flags|=DBG_NOUPDATE;
    else if (stricmp(argv[ee],"-nosound")==0) debug_flags|=DBG_NOSFX;
    else if (stricmp(argv[ee],"-nomusic")==0) debug_flags|=DBG_NOMUSIC;
    else if (stricmp(argv[ee],"-noscript")==0) debug_flags|=DBG_NOSCRIPT;
    else if (stricmp(argv[ee],"-dbgscript")==0) debug_flags|=DBG_DBGSCRIPT;
  }
  strcpy(conffilebuf,argv[0]);
  for (ee=0;ee<strlen(conffilebuf);ee++) {
    if (conffilebuf[ee]=='/') conffilebuf[ee]='\\';
  }
  INIgetdirec(conffilebuf,ac_config_file);
  ac_config_file=&conffilebuf[0];
  FILE*ppp=fopen(ac_config_file,"rt");
  if (ppp!=NULL) {
    strcpy(filetouse,ac_config_file);
    fclose(ppp);
    usetup.digicard=INIreadint("sound","digiid");
    usetup.midicard=INIreadint("sound","midiid");
    usetup.screenres=INIreadint("misc","screenres");
  }
  int errcod=csetlib(argv[0],"");  // assume it's appended to exe
  if (errcod!=0) { // it's not
    errcod = csetlib("ac2game.dat","");
  }
  if (errcod!=0) {  // there's a problem
    DisplayAlert("Error ST02: could not load game file 'AC2GAME.DAT'.\n");
    if (errcod==-1) { // file not found
      DisplayAlert("You must create and save a game first in the Room Editor before you\n"
        "can use this engine.\n");
    } else {
      DisplayAlert("The file is corrupt. Make sure you have the correct version of the\n"
        "Room Editor.\n");
    }
    return 8;
  }
  scInit_SeeR();
  allegro_init();
  if (debug_flags & DBG_DBGSCRIPT)
    scSeeR_Set(scSeeR_OpenDebug, "scrptdbg.log");
  if (init_cd_player()==0) {
#ifndef WINDOWS_VERSION
    printf("CD-ROM Audio support enabled.\n");
#endif
  }
  check_cpu();
  const char*cpu_families[4]={
    "386",
    "486",
    "Pentium",
    "Pentium Pro"
  };
  if (cpu_family>6) cpu_family=6;
#ifndef WINDOWS_VERSION
  printf("%s CPU detected.\n", cpu_families[cpu_family-3]);
#endif
  if (cpu_family<5) usetup.mp3_player=0;
#ifndef WINDOWS_VERSION
  if (cpu_family<4)
#endif
    usetup.mod_player=0;
  if ((argc>1) && (stricmp(argv[1],"--setup")==0)) {
    run_setup();
    return 0;
  }
  init_language_text("en");
  if (check_write_access()==0) {
    DisplayAlert("Unable to write to the current directory. Do not run this game off a\n"
      "network or CD-ROM drive. Also check drive free space (you need 1 Mb free).\n");
    return 6;
  }
  if (minstalled()==0) {
    DisplayAlert("This game requires a mouse. You need to load a DOS mouse driver to\n"
      "play this game. Try typing 'MOUSE'.\n");
    return 3;
  }
  char*memcheck=(char*)malloc(4000000);
  if (memcheck==NULL) {
    DisplayAlert("There is not enough memory available to run this game. You need 4 Mb free\n"
      "extended memory to run the game.\n"
      "If you are running from Windows, check the 'DPMI memory' setting on the DOS box\n"
      "properties.\n");
    return 9;
    }
  free(memcheck);
  roomstats=(RoomStatus*)calloc(sizeof(RoomStatus),MAX_ROOMS);
  for (ee=0;ee<MAX_ROOMS;ee++) {
    roomstats[ee].beenhere=0;
    roomstats[ee].numobj=0;
    roomstats[ee].tsdatasize=0;
    roomstats[ee].tsdata=NULL;
    }
#ifdef WINDOWS_VERSION
  install_keyboard();
  usetup.digicard=-1;
  usetup.midicard=-1;
#else
  printf("Checking sound inits.\n");
#endif
  if (usetup.mod_player) reserve_voices(NUM_MOD_DIGI_VOICES+2,-1);
  if (install_sound(usetup.digicard,usetup.midicard,NULL)!=0) {
    reserve_voices(-1,-1);
    opts.mod_player=0;
    opts.mp3_player=0;
    if (install_sound(usetup.digicard,usetup.midicard,NULL)!=0) {
      DisplayAlert("\nUnable to initialize your audio hardware.\n"
        "[Problem: %s]\n",allegro_error);
      proper_exit=1;
      return 7;
    }
  }
  else {
    if (usetup.mp3_player==0) ;
    else install_amp();
  }
  if (debug_flags>0) {
    DisplayAlert("Engine debugging enabled.\n"
      "\nNOTE: You have selected to enable one or more engine debugging options.\n"
      "These options cause many parts of the game to behave abnormally, and you\n"
      "may not see the game as you are used to it. The point is to test whether\n"
      "the engine passes a point where it is crashing on you normally.\n"
      "[Debug flags enabled: 0x%02X]\n"
      "Press a key to continue.\n",debug_flags);
    getch();
  }
  our_eip=-10;
  atexit(atexit_handler);
#ifdef WINDOWS_VERSION
  set_window_title("Adventure Game Studio");
  srand(time(NULL));
#else
  srand(time(NULL) % 2000);
#endif
  init_pathfinder();
#ifndef WINDOWS_VERSION
  set_gfx_mode(GFX_VGA,320,200,320,200);
#endif
  abuf=screen; vesa_xres=320; vesa_yres=200;
  scrnwid=320;
  scrnhit=200;
  if (usetup.screenres==1) {
    scrnwid=640;
    scrnhit=400;
  }
  if (usetup.screenres==2) {
    scrnwid=960;
    scrnhit=600;
  }
  vesa_xres=scrnwid;vesa_yres=scrnhit;
  scrnwto=scrnwid-1;scrnhto=scrnhit-1;
  sxmult=scrnwid/320;
  symult=scrnhit/200;
  color temppal[256];
  int initasx=scrnwid,initasy=scrnhit;
  if (scrnwid==960) { initasx=1024;initasy=768; }
  if (set_gfx_mode(GFX_AUTODETECT,initasx,initasy,0,0)!=0) {
    set_gfx_mode(GFX_TEXT,80,25,0,0);
    proper_exit=1;
    DisplayAlert("There was a problem initializing graphics mode.\n"
      "(Problem: '%s')\n"
      "Try to correct the problem, or seek help from the AGS homepage.\n",allegro_error);
    return 4;
  }
  if (scrnwid==960) {
    _old_screen=screen;
    clear(_old_screen);
    screen=create_sub_bitmap(_old_screen,32,84,960,600);
  }
  our_eip=-9;
  block splashsc=load_pcx("preload.pcx",temppal);
  if (splashsc!=NULL) {
    wsetpalette(0,255,temppal);
    stretch_blit(splashsc,screen,0,0,splashsc->w,splashsc->h,0,0,scrnwid,scrnhit);
    wfreeblock(splashsc);
  }
  install_timer();
  LOCK_VARIABLE(timerloop);
  LOCK_FUNCTION((void*)dj_timer_handler);
  set_game_speed(40);
  if (usetup.mod_player) {
    if (install_mod(NUM_MOD_DIGI_VOICES+1)<0) {
      quit("install_mod: MOD player initalize failed.");
    }
  }
  virtual_screen=create_bitmap(scrnwid,scrnhit);
  clear(virtual_screen);
  if (wloadsprites(temppal,"acsprset.spr",images,0,MAX_SPRITES)) {
    if (wloadsprites(temppal,"acdefset.spr",images,0,MAX_SPRITES)) {
      set_gfx_mode(GFX_TEXT,80,25,0,0);
      allegro_exit();
      proper_exit=1;
      printf("Could not load sprite set file ACSPRSET.SPR\n");
      printf("(Error ST01).\n");
      return 5;
    }
  }
  our_eip=-25;
  for (ee=0;ee<MAX_INIT_SPR+MAX_CHARACTERS;ee++) {
    actsps[ee]=NULL;
  }
  our_eip=-20;
  thisroom.allocall();
  our_eip=-19;
  setup_sierra_interface();
  our_eip=-18;
  setup_script_exports();
  our_eip=-17;
  if ((ee=load_game_file())!=0) {
    proper_exit=1;
#ifndef WINDOWS_VERSION
    set_gfx_mode(GFX_TEXT,80,25,0,0);
    printf("Could not load game file.\n(Reason: ");
#endif
    if (ee==-1)
      DisplayAlert("File not found. Please run the Room Editor to create a game first).\n");
    else if (ee==-2)
      DisplayAlert("Invalid file format. The file may be corrupt, or from a different\n"
        "version of Creator).\n");
    else if (ee==-3)
      DisplayAlert("Script link failed [error %d]\n-- %s --)\n",scErrorNo,scErrorMsg);
    return 6;
  }
  our_eip=-91;
  if (game.options[OPT_LETTERBOX]!=0) {
    if (scrnhit==200) initasy=240;
    if (scrnhit==400) initasy=480;
    if (set_gfx_mode(GFX_AUTODETECT,initasx,initasy,0,0)!=0) {
      set_gfx_mode(GFX_AUTODETECT,scrnwid,scrnhit,0,0);
    }
    else {
      _old_screen=screen;
      clear(_old_screen);
      screen=create_sub_bitmap(_old_screen,0,(initasy/2)-(scrnhit/2),scrnwid,scrnhit);
    }
  }
  our_eip=-7;
  for (ee=0;ee<MAX_SPRITES;ee++) {
    if (images[ee]==NULL) {
      spritewidth[ee]=0;
      spriteheight[ee]=0;
      continue;
    }
    else {
      int newwid=images[ee]->w*sxmult;
      int newhit=images[ee]->h*symult;
      if ((game.spriteflags[ee] & SPF_640x400)!=0) {
        if (sxmult==2) {
          newwid=images[ee]->w;
          newhit=images[ee]->h;
        } else {
          newwid=(images[ee]->w/2)*sxmult;
          newhit=(images[ee]->h/2)*symult;
        }
      }
      block tmpdbl=create_bitmap(newwid,newhit);
      clear(tmpdbl);
      stretch_sprite(tmpdbl,images[ee],0,0,tmpdbl->w,tmpdbl->h);
      destroy_bitmap(images[ee]);
      images[ee]=tmpdbl;
      spritewidth[ee]=images[ee]->w;
      spriteheight[ee]=images[ee]->h;
    }
  }
  our_eip=-6;
  init_language_text(game.langcodes[0]);
  for (ee=0;ee<256;ee++) {
    if (game.paluses[ee]!=PAL_BACKGROUND) palette[ee]=game.defpal[ee];
  }
  for (ee=0;ee<game.numcharacters;ee++) {
    memset(&game.chars[ee].inv[0],0,MAX_INV*sizeof(short));
  }
  for (ee=0;ee<numguis;ee++) {
    InterfaceElement*iep=&guis[ee];
    iep->x*=sxmult;
    iep->y*=symult;
    iep->x2=iep->x2*sxmult+(sxmult-1);
    iep->y2=iep->y2*symult+(symult-1);
    iep->vtextxp*=sxmult;
    iep->vtextyp*=symult;
    iep->popupyp*=symult;
    for (bb=0;bb<iep->numcontrols;bb++) {
      iep->controls[bb]->x*=sxmult;
      iep->controls[bb]->y*=symult;
      if ((iep->controls[bb]->flags & IBFLG_INVBOX)!=0) {
        iep->controls[bb]->leftclick*=sxmult;
        iep->controls[bb]->rightclick*=symult;
      }
    }
  }
  for (ee=0;ee<MAX_CURSOR;ee++) {
    game.mcurs[ee].hotx*=sxmult;
    game.mcurs[ee].hoty*=symult;
  }
  our_eip=-5;
  for (ee=0;ee<game.numinvitems;ee++) {
    if (game.invinfo[ee].flags & IFLG_STARTWITH) playerchar->inv[ee]=1;
    else playerchar->inv[ee]=0;
  }
  play.score=0;
  play.messagetime=-1;
  play.disabled_user_interface=0;
  play.gscript_timer=-1;
  play.debug_mode=game.options[OPT_DEBUGMODE];
  play.inv_top=0;
  play.inv_numdisp=0;
  play.inv_numorder=-1;
  play.text_speed=15;
  play.sierra_inv_color=7;       /* 2.20 reset (inferred name; see GameState) */
  play.talkanim_speed=5;
  play.bg_frame=0;
  play.bg_frame_locked=0;
  play.bg_anim_delay=0;
  play.wait_counter=0;
  play.next_screen_transition=0; /* 2.20: BSS 0, never written -1 */
  play.cur_music_number=-1;
  play.music_repeat=1;
  play.music_master_volume=160;  /* 3.2.1: play.music_master_volume=160 */
  memset(play.walkable_areas_on,1,MAX_WALK_AREAS+1);
  play.screen_flipped=0;
  play.offsets_locked=0;
  play.entered_at_x=0; play.entered_at_y=0;
  play.want_speech=-1;           /* 2.20 reset writes -1 (0x21c48) */
  play.skip_display=game.options[OPT_NOSKIPTEXT];
  play.stop_dialog_at_end=0;
  scsystem.width=scrnwid;
  scsystem.height=scrnhit;
  scsystem.coldepth=8;
  scsystem.os=1;
  mousecurs[0]=images[2054];
  currentcursor=0;
  our_eip=-4;
  set_cursor_mode(MODE_WALK);
  mgraphconfine(0,0,319,199);
  wsetscreen(virtual_screen);
  newmusic(0);
  run_text_script(gameinst,"game_start");
  our_eip=-3;
  FadeOut(5);
  load_new_room(playerchar->room,playerchar);
#ifndef WINDOWS_VERSION
  gettime(&t1);
#endif
  lastcounter=0;
  loopcounter=0;
  main_game_loop();
  save_game(RESTART_POINT_SAVE_GAME_NUMBER,"restart game position");
  while (true) {
    main_game_loop();
  }
  quit("|bye!");
  return 0;
}

#ifdef WINDOWS_VERSION
END_OF_MAIN()
#endif
