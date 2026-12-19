// Version and build numbers
// 2.50 build string: read out of the 2.50 image (.data strings
// "2.50 " and "ACI version 2.50.390", compiled Sep 13 2002).
#define AC_VERSION_TEXT "2.50 "
#define ACI_VERSION_TEXT "2.50.390"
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
// 2.20: SeeR replaced by AGSScript/SCOM (cscomp.h)
#include "cscomp.h"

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
// flags returned with cd_getstatus
#define CDS_DRIVEOPEN    0x0001  // tray is open
#define CDS_DRIVELOCKED  0x0002  // tray locked shut by software
#define CDS_AUDIOSUPPORT 0x0010  // supports audio CDs
#define CDS_DRIVEEMPTY   0x0800  // no CD in drive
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
int game_paused=0;
int ifacepopped=-1;  // currently displayed pop-up GUI (-1 if none)
color palette[256];
block images[MAX_SPRITES];
struct time t1,t2;
int cur_mode,cur_cursor;
int moffsx,moffsy;
int spritewidth[MAX_SPRITES],spriteheight[MAX_SPRITES];
RoomObject*objs;
RoomStatus*croom=NULL;
CharacterInfo*playerchar;
ccScript *compiled_script=NULL;   // 2.20: was scScript (SeeR) in 2.06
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
int cur_music_number=0;

#define REP_EXEC_NAME "repeatedly_execute"

char*tsnames[4]={NULL, REP_EXEC_NAME, "on_key_press","on_mouse_click"};
char*evblockbasename;
int evblocknum;
MIDI*midiptr=NULL;
JGMOD*modptr=NULL;
int current_music=0;
int frames_per_second=40;
// 2.20: script-driven GUIs (replaces the 2.06 icon-bar iface[10]) and the
// viewport / coordinate-scaling globals the 2.20-2.50 exports use
// (DELTA 220 4.4; the 2.50 DELTA does not locate them -> see acruntim.h).
InterfaceGUI *guis=NULL;        // 2.20: 0xbff78, malloc(0x1e50) = 20 * 0x184
int numguis=0;                  // 2.20: 0xbd414
int scalex=1, scaley=1;         // 2.20: 0xaf204 / 0xaf208
int viewport_x=0, viewport_y=0; // 2.20: 0xbff60 / 0xbff64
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
  if (play.fade_effect==0)
    FadeOut(5);
  else if (play.fade_effect==1) {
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
    if (play.fade_effect==0)
      my_fade_in(palette,5);
    else if (play.fade_effect==1)
      set_pallete_range(palette,0,255,0);
    play.fade_effect=game.options[OPT_FADETYPE];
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
void set_mouse_cursor(int newcurs) {
  mousecurs[0]=images[game.mcurs[newcurs].pic];
  msethotspot(game.mcurs[newcurs].hotx,game.mcurs[newcurs].hoty);
  cur_cursor=newcurs;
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
  for (uu=0;uu<game.numiface;uu++) {
    for (ww=0;ww<game.iface[uu].numbuttons;ww++) {
      if ((game.iface[uu].button[ww].leftclick)!=mod) continue;
      game.iface[uu].button[ww].flags|=IBFLG_ENABLED;
      }
    }
  }

void disable_cursor_mode(int modd) {
  game.mcurs[modd].flags|=MCF_DISABLED;
  // now search the interfaces for related buttons to kill
  int uu,ww;
  int mod=modd | (IBACT_SETMODE << 16);
  for (uu=0;uu<game.numiface;uu++) {
    for (ww=0;ww<game.iface[uu].numbuttons;ww++) {
      if ((game.iface[uu].button[ww].leftclick)!=mod) continue;
      game.iface[uu].button[ww].flags&=~IBFLG_ENABLED;
      }
    }
  if (cur_mode==modd) find_next_enabled_cursor(modd);
  }

void remove_popup_interface(int ifacenum) {
  ifacepopped=-1;
  set_default_cursor();
  game_paused--;
  if (mousey<=game.iface[ifacenum].popupyp)
    msetgraphpos(mousex,game.iface[ifacenum].popupyp+2);
  if (play.disabled_user_interface!=0)
    set_mouse_cursor(CURS_WAIT);
  if (ifacenum==mouse_on_iface) mouse_on_iface=-1;
  }

void process_interface_click(int ifce,int btn) {
  int mod=game.iface[ifce].button[btn].leftclick;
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
  return play.play_invorder[mover];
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
  for (ll=0;ll<game.numiface;ll++) {
    if (game.iface[ll].popup!=POPUP_MOUSEY) continue;
    if (is_complete_overlay>0) break;  // interfaces disabled
    if (game.iface[ll].on==0) continue;
    if (ifacepopped==ll) continue;
    if (mousey < game.iface[ll].popupyp) {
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
      if ((game.iface[wasonie].popup==POPUP_MOUSEY) && (ifacepopped==wasonie))
        remove_popup_interface(wasonie);
      if ((game.iface[wasonie].button[wasbutdown].flags & IBFLG_INVBOX)!=0) {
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
      InterfaceElement*iep=&game.iface[mouse_on_iface];
      int pushedie=-1;
      for (ll=0;ll<iep->numbuttons;ll++) {
        if ((iep->button[ll].flags & IBFLG_ENABLED)==0) continue;
        int xoffs=iep->x+iep->button[ll].x;
        int yoffs=iep->y+iep->button[ll].y;
        if ((iep->button[ll].flags & IBFLG_INVBOX)!=0) {
          if (ismouseinbox(xoffs,yoffs,xoffs+iep->button[ll].leftclick,
                yoffs+iep->button[ll].rightclick)==-1) {
            pushedie=ll;
            break;
          }
        } else {
          if (ismouseinbox(xoffs,yoffs,xoffs+spritewidth[iep->button[ll].pic],
                yoffs+spriteheight[iep->button[ll].pic])==-1) {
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

void update_invorder() {
  play.inv_numorder=0;
  int ff;
  // Iterate through all inv items, adding them once to the list.
  for (ff=0;ff<game.numinvitems;ff++) {
    if (playerchar->inv[ff]>0) {
      play.play_invorder[play.inv_numorder]=ff;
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
  for (ee=0;ee<iep->numbuttons;ee++) {
    pic=iep->button[ee].pic;
    tdxp=iep->button[ee].x+iep->x;
    tdyp=iep->button[ee].y+iep->y;
    if ((iep->button[ee].flags & IBFLG_INVBOX)!=0) {
      offsx=iep->button[ee].leftclick;
      offsy=iep->button[ee].rightclick;
    } else {
      if ((pic<0) || (pic>=MAX_SPRITES) || (images[pic]==NULL)) {
        sprintf(err,"interface draw error: unknown pic (if %d, but %d, pic=%d, numbut=%d)",ienum,ee,pic,iep->numbuttons);
        quit(err);
      } else {
        offsx=spritewidth[iep->button[ee].pic];
        offsy=spriteheight[iep->button[ee].pic];
      }
    }
    if (mouse_on_iface!=ienum) ;
    else if ((iep->button[ee].flags & IBFLG_ENABLED)==0) ;
    else if (play.disabled_user_interface!=0) ;
    else {
      if (ismouseinbox(tdxp,tdyp,tdxp+offsx-1,tdyp+offsy-1)==-1) {
        mouse_on_iface_button=ee;
        mouse_ifacebut_xoffs=mousex-tdxp;
        mouse_ifacebut_yoffs=mousey-tdyp;
        if ((mouse_pushed_iface==ee) && (iep->button[ee].pushpic>0))
          pic=iep->button[ee].pushpic;
        else if (iep->button[ee].overpic>0)
          pic=iep->button[ee].overpic;
      }
    }
    if ((iep->button[ee].flags & IBFLG_INVBOX)!=0) {
      if (play.inv_numdisp==0) {
        play.inv_numinline=iep->button[ee].leftclick/(sxmult*40);
        play.inv_numdisp=play.inv_numinline*(iep->button[ee].rightclick/(symult*22));
      }
      if (play.inv_numorder<0) update_invorder();
      // draw the items
      int uu,cxp=tdxp,cyp=tdyp;
      for (uu=play.inv_top;uu<play.inv_numorder;uu++) {
        if (uu>=play.inv_top+play.inv_numdisp) break;
        // draw inv graphic
        wputblock(cxp,cyp,images[game.invinfo[play.play_invorder[uu]].pic],0);
        cxp+=sxmult*40;
        // go to next row when appropriate
        if ((uu-play.inv_top) % play.inv_numinline==(play.inv_numinline-1)) {
          cxp=tdxp;
          cyp+=symult*22;
        }
      }
    } else {
      int is_disabled=0;
      if (((iep->button[ee].flags & IBFLG_ENABLED)==0) | (play.disabled_user_interface>0))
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
    for (aa=0;aa<game.numiface;aa++) {
      if (game.iface[aa].popup==POPUP_MOUSEY) continue;
      draw_interface(&game.iface[aa],aa);
    }
  }
}

void draw_topbar() {
  int gg;
  for (gg=0;gg<numscreenover;gg++) {
    wputblock(screenover[gg].x,screenover[gg].y,screenover[gg].pic,1);
  }
  if ((ifacepopped>=0) & (is_complete_overlay==0)) {
    draw_interface(&game.iface[ifacepopped],ifacepopped);
    int wasoniface=ifacepopped;
    if (mousey>game.iface[ifacepopped].y2) ifacepopped=-1;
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
  game.numiface=2;
  iep=&game.iface[0];
  // top status bar
  iep->numbuttons=0;
  strcpy(iep->vtext,"@SCORETEXT@$r$@GAMENAME@");
  iep->vtextxp=2; iep->vtextyp=1;
  iep->vtextalign=VTA_LEFT;
  iep->x=0; iep->y=0;
  iep->x2=319; iep->y2=13;
  iep->popup=POPUP_NONE;
  iep->bordercol=0;
  iep->fgcol=0; iep->bgcol=8;
  // top popup panel
  iep=&game.iface[1];
  iep->popup=POPUP_MOUSEY; iep->popupyp=13;
  iep->x=0; iep->y=14;
  iep->x2=319; iep->y2=iep->y+32;
  iep->vtext[0]=0;
  iep->bordercol=8;
  iep->bgcol=8; iep->fgcol=15;
  iep->numbuttons=10;
  for (rr=0;rr<iep->numbuttons;rr++)
    iep->button[rr].set(rr*32,0,rr+2043,0,0);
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
  compiled_script=(ccScript*)malloc(cscriptsize+5);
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

  for (ee=0;ee<game.numiface;ee++) {
    if (game.iface[ee].popup==POPUP_SCRIPT) game.iface[ee].on=0;
    else game.iface[ee].on=1;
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
    for (uu=yy1;uu<=yy2;uu+=spriteheight[iep->button[4].pic]) {
      do_corner(iep->button[4].pic,xx1,uu,-1,0);   // left side
      do_corner(iep->button[5].pic,xx2+1,uu,0,0);  // right side
      }
    for (uu=xx1;uu<=xx2;uu+=spritewidth[iep->button[6].pic]) {
      do_corner(iep->button[6].pic,uu,yy1,0,-1);  // top side
      do_corner(iep->button[7].pic,uu,yy2+1,0,0); // bottom side
      }
    do_corner(iep->button[0].pic,xx1,yy1,-1,-1);  // top left
    do_corner(iep->button[1].pic,xx1,yy2+1,-1,0);  // bottom left
    do_corner(iep->button[2].pic,xx2+1,yy1,0,-1);  //  top right
    do_corner(iep->button[3].pic,xx2+1,yy2+1,0,0);  // bottom right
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

void _display_at(int xx,int yy,int wii,char*todis,int blocking,int fontid,int clr) {
  int usingfont=fontid;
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
  if (clr) {
    for (ee=0;ee<numlines;ee++) {
      int ttxp=wii/2 - wgettextwidth(lines[ee],fonts[usingfont])/2;
      int ttyp=ee*texthit+3;
      if (game.fontoutline[usingfont]>=0) {
        wtextcolor(16);
        wgtprintf(ttxp,ttyp,fonts[game.fontoutline[usingfont]],lines[ee]);
      }
      wtextcolor(clr < 0 ? -clr : clr);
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
      int tbnum=game.iface[ifnum].button[0].pic;
      wii+=spritewidth[tbnum]*2;
      xx-=spritewidth[tbnum];
      yy-=spriteheight[tbnum];
      wfreeblock(screenop);
      screenop=create_bitmap(wii,numlines*texthit+6+spriteheight[tbnum]*2);
      clear(screenop); wsetscreen(screenop);
      int xoffs=spritewidth[tbnum];
      int yoffs=spriteheight[tbnum];
      draw_button_background(xoffs,yoffs,(abuf->w-xoffs)-1,(abuf->h-yoffs)-1,&game.iface[ifnum]);
      wtextcolor(game.iface[ifnum].fgcol);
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
  _display_at(xxp,yyp,widd,displbuf,1,0,0);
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
  _display_at(tdxp,tdyp,widd,texx,0,FONT_SPEECH,textcol);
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
    _display_at(-1,-1,scrnwid/2+scrnwid/4,displbuf,1,0,0);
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
    if ((evpt->data[ee]>=0) & (evpt->data[ee]<MAX_INV-1) & (invnum>=0)) {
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
int is_pos_in_sprite(int xx,int yy,int arx,int ary,int pic,int spcheck,int x2,int y2) {
  if (x2==0) x2 = spritewidth[pic]/sxmult-1;    /* 0x2656d: [ebp+0x20]==0 -> width-1 */
  if (y2==0) y2 = spriteheight[pic]/symult-1;   /* 0x26596: [ebp+0x24]==0 -> height-1 */
  if (isposinbox(xx,yy,arx,ary,arx+x2,ary+y2)==FALSE)
    return FALSE;
  if (spcheck!=0) return -1;                    /* 0x265f0: [ebp+0x1c]!=0 -> -1 */
  if (game.options[OPT_PIXPERFECT]==0) return -1;
  if (getpixel(images[pic],(xx-arx)*sxmult,(yy-ary)*symult)==FALSE)
    return FALSE;
  return -1;                                    /* 0x2667c: inside the sprite */
}

// X and Y co-ordinates must be in 320x200 format
int check_click_on_object(int xx,int yy,int mood) {
  int aa;
  // Iterate through all objects in the room
  for (aa=0;aa<croom->numobj;aa++) {
    if (objs[aa].on==0) continue;
    int xxx=objs[aa].x,yyy=objs[aa].y;
    if (is_pos_in_sprite(xx,yy,xxx,yyy-spriteheight[objs[aa].num]/symult,
      objs[aa].num,0,0,0)==FALSE) ;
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
    if (is_pos_in_sprite(xx,yy,xxx,yyy,sppic,0,0,0)==FALSE) continue;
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
  int newvol=160+((int)thisroom.options[ST_VOLUME])*30;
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
    cur_music_number=mnum;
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
      if (opts.mod_player==0) cur_music_number=0;
      else {
        cur_music_number=0;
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
  game.iface[ifn].on=1;
  // modal interface
  if (game.iface[ifn].popup==POPUP_SCRIPT) game_paused++;
}

void InterfaceOff(int ifn) {
  if (ifn<1)
    quit("!InterfaceOff: invalid interface specified");
  ifn--;
  game.iface[ifn].on=0;
  // modal interface
  if (game.iface[ifn].popup==POPUP_SCRIPT) game_paused--;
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
void scSetPal(color*pptr) {
  wsetpalette(0,255,pptr);
  }
void scGetPal(color*pptr) {
  get_palette(pptr);
  }
void FadeIn(int sppd) {
  my_fade_in(palette,sppd);
}

int __Rand(int upto) {
  return rand()%upto;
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
    if ((mouse_on_iface_button>=0) && (game.iface[mouse_on_iface].button[mouse_on_iface_button].flags & IBFLG_INVBOX)!=0) {
      int mover=offset_over_inv();
      if (mover<0) return;
      strcpy(tempo,game.invinfo[mover].name);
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
  strcpy(buff,game.invinfo[indx].name);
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
  if (((long)&s1[0]>(long)&game.iface[0]) && ((long)&s1[0]<(long)&game.iface[10+1]))
    MAXSTRLEN=40;
  int mosttocopy=(MAXSTRLEN-strlen(s1))-1;
  strncpy(&s1[strlen(s1)],s2,mosttocopy);
  s1[MAXSTRLEN-1]=0;
}

int get_graph_variable(int indx) {
  if (indx>=100) return play.globalvars[indx-100];
  return croom->flagstates[indx];
}

void set_graph_variable(int indx,int val) {
  if (indx>=100) play.globalvars[indx-100]=val;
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
        InterfaceElement*iep=&game.iface[game.options[OPT_DIALOGIFACE]-1];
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
  ccScript *compsc=game.compiled_script;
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
    if ((playerchar->inv[ww]>0) && (game.invinfo[ww].name[0]!=0)) {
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
// >>> AGS 2.50 EXPORT DELTA BLOCK (see docs/source_delta_250.md)
// Everything between the two >>> / <<< markers is the 2.50 export delta:
// 99 C transcriptions + 70 disassembly-only stubs, followed by the 2.50
// setup_script_exports() (249 registrations in the 2.50 order).
// ===========================================================================
// ===========================================================================
// 2.50 SCRIPT EXPORTS - the functions that 2.06 does not have.
//
// Scope: every 2.50 registration whose name is not in the 2.06 table
// (ags206 is the committed baseline; the 2.50 table has 249 entries,
// research/export_chain.md).  170 functions + 2 data objects (palette,
// savegameindex).  They arrived in three waves and each body below says which
// one it is:
//
//   * 2.07  (16 functions)  - transcribed in work/ags220/DELTA.md (the 2.07
//                             report has no bodies); body as transcribed.
//   * 2.20  (53 functions)  - transcribed in work/ags220/DELTA.md 3.4.N
//   * 2.50  (101 functions) - 36 transcribed in work/ags250/DELTA.md 3.4,
//                             the other 65 are DISASSEMBLY-ONLY (stubs).
//
// THREE KINDS OF DEFINITION appear below:
//
//  1. TRANSCRIBED - the body is the hand transcription from the DELTA.  The
//     inline /* 0x... */ comments are the original evidence addresses (2.20
//     addresses in the 2.20 transcriptions!).  Minimal adaptations to make the
//     body compile against the 2.50 structs are marked ADAPT:
//       play.char_sprwidth/char_sprheight -> play.char_width/char_height
//       play.fade_effect      -> play.fade_effect
//     A 2.20 transcription is NOT a claim about the 2.50 body: the 2.50
//     annotated listing for the same function is in new_exports_disasm.txt and
//     must be diffed before any instruction-level matching.
//
//  2. DISASSEMBLY-ONLY - no C transcription exists (DELTA 250 U1 / the "C
//     transcribed: no" column of 3.3).  The definition is a stub that reports the
//     name and the original 2.50 address through quit(); the measured facts
//     (argc, quit strings, play/game offsets) are in the comment and the full
//     annotated CFG listing is work/ags250/new_exports_disasm.txt entry
//     "<idx> <Name>".  No behaviour is invented here.
//
//  3. `AnimateCharacter` (2.50 @0x23bd0, 15 insns) is NOT here: the 2.06 body
//     already exists in ac.cpp and is now exported.  The 2.50 body is a 5-arg
//     wrapper to 0x23c98 (new_exports_disasm.txt entry "1 AnimateCharacter"),
//     i.e. the 2.06 body is stale - see docs/source_delta_250.md.
//
//  4. The two data objects are registered at the end of setup_script_exports().
// ===========================================================================

// ---------------------------------------------------------------------------
// 2.20/2.50 engine symbols the transcriptions reference but this tree does NOT
// define.  They belong to subsystems that arrived with 2.20 (script-driven
// GUIs, SOUNDCLIP audio, the parser, i18n, screen overlays, viewports) and are
// NOT part of the 2.06 baseline source: the 2.50 delta reconstructed the export
// BODIES only.  Declaring them here lets those bodies compile.
//   * "2.20: 0x..." / "2.50: 0x..." = the address in that image (DELTA 220 3.4
//     preamble / 4.4 for 2.20; DELTA 250 3.4 for the 2.50 callees).
//   * an open argument list (...) means the prototype was NOT established.
// ---------------------------------------------------------------------------
typedef struct SOUNDCLIP SOUNDCLIP;     // 2.20 sound-clip type (2.06 uses Allegro SAMPLE/MIDI)

extern ObjectInfo  *objects;            // 2.20: 0xcf76c  (0x20 each)
extern block        spritebitmaps[];    // 2.20: 0xe5be0  (sprite slot -> bitmap; 2.06 calls this array images[])
extern char        *room;               // 2.20: 0xbff74  (current room struct; the 2.06 tree's croom, a pointer)
extern int          pause_count;        // 2.20: 0xbff58  (PauseGame/UnPauseGame/IsGamePaused)
extern int          crover_id;          // 2.20: 0xc0390  (overlay id being created)
extern char        *transtree;          // 2.50: 0x181878 (translation map root)
extern SOUNDCLIP   *ambient_channel;    // 2.50: 0x1b5360 (the ambient sound clip)
extern int          music_type;         // 2.50: 0x1817c4 (5 = MOD, 2 = MP3)
extern int          scrnheight;         // 2.20: 0xc529c
extern int          numdialogs;         // 2.20: 0xbcbf4
extern int          move_speed_global;  // 2.20: 0xf8c14 (write feeds walking_speed)
extern int          walking_speed;      // 2.20: 0xaf210
extern scInstance  *curscript;          // 2.20: 0xc0240 (currently running script)
extern short        room_width, room_height; // 2.20 globals (the 2.50 form is thisroom.width/height @0x174ff8/0x174ffa)

extern void  soundclip_set_volume(...);       // 2.50: virtual call, vtable slot +0x18 (SOUNDCLIP layout UNMEASURED)
extern int   get_control_type(...);          // 2.20: 0x248c0
extern int   get_hotspot_at(...);            // 2.20: 0xf370
extern int   get_region_at(...);             // 2.20: 0x163c0
extern int   get_walkable_area_pixel(...);   // 2.50: 0x3dbd4
extern int   get_message_text(...);          // 2.50: 0x229ac
extern int   read_savegame_description(...); // 2.20: 0x31700
extern int   parse_sentence(...);            // 2.50: the parser entry
extern int   audio_clip_is_playing(...);     // 2.20: 0x54c8c
extern void  delay(int ms);                  // 0x129610 = delay
int          can_see_from(int,int,int,int);  // routefnd.cpp:52
extern int   get_listbox(...);               // 2.50: 0x2a104 (guin, objn)
extern int   listbox_add_item(...);          // 2.50: 0x9310
extern void  enter_gui_mode(...);            // 2.50: 0xd90c
extern void  leave_gui_mode(...);            // 2.50: 0xd950
extern void  run_input_box(...);             // 2.50: 0x3fba8
extern int   play_music_or_mod(...);         // 2.50: 0xba08
extern int   play_mp3(...);                  // 2.50: 0xb7e8
extern void  printf_something(...);          // 2.50: log helper
extern void  restore_game(...);              // 2.20: 0x1cb60
extern void  mod_seek_pattern(...);          // 2.50: 0x89008
extern void  update_ambient_sound_vol(...);  // 2.50: 0xc48c
extern void  update_inv_cursor(...);         // 2.20: 0xa464
extern void  update_palette_range(...);      // 2.50: 0x4e980
extern SOUNDCLIP *load_sound(...);           // 2.50: 0xc2a4
extern void  blit_sprite(...);               // 2.50: 0xd92c
extern void  move_character_to_xy(...);      // 2.50: 0xf914
extern int   find_overlay_of_type(...);      // 2.50: 0x7828
extern void  helper_0x94c04(...);            // 2.50: 0x94c04 varargs formatter
const char *GetTranslation(const char *s);   // 2.50: 0x0d1ec
extern void  helper_0xdc48(...);             // 2.20: 0xdc48 (per-object pre-step)
extern void  helper_0x8060(...);             // 2.20: 0x8060 (recalculation hook)
extern char *treemap_find(...);              // 2.50: 0x3c1b0
extern void  get_time(...);                  // 2.50: 0x129560
extern void  get_date(...);                  // 2.50: 0x1295a0
extern int   get_int(...);                   // 2.20: 0x94f38 (read 4 bytes)

// ---- the stub helper the DISASSEMBLY-ONLY exports call --------------------
static int export_not_implemented(const char *name, int addr) {
  char tmp[160];
  sprintf(tmp, "!unimplemented in this tree: %s (original 2.50 0x%05x)", name, addr);
  quit(tmp);
  return 0;
}

// ---- forward declarations: export bodies that call an export defined later --
void FollowCharacterEx(int cchar, int follow, int dist, int info);
int  GetObjectAt(int x, int y);
int  IsTranslationAvailable(void);
void MoveCharacterDirect(int cchar, int x, int y);
int  StopAmbientSound(int p0);
int  StopMusic(void);
void UpdatePalette(void);

// ---------------------------------------------------------------------------
// 1. TRANSCRIBED EXPORTS (99)
// ---------------------------------------------------------------------------

/* ---- AreCharactersColliding
 * 2.50 @ 0x24eb8 (229 insns, extent 0x251ac)
 * C transcription: work/ags220/DELTA.md 3.4.AreCharactersColliding (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x149f0 */
int AreCharactersColliding(int cchar1, int cchar2) {
  if (!is_valid_character(cchar1)) quit("!AreCharactersColliding: invalid char1");
  if (!is_valid_character(cchar2)) quit("!AreCharactersColliding: invalid char2");

  CharacterInfo *chi1 = &game.chars[cchar1];      /* 0xb5264, stride 0x140 */
  CharacterInfo *chi2 = &game.chars[cchar2];

  if (chi1->room != chi2->room) return 0;                 /* +0x0c */
  if (chi1->y <= chi2->y - 5) return 0;                   /* +0x18 */
  if (chi1->y >= chi2->y + 5) return 0;

  int w1;
  if (play.char_width[cchar1] == 0) {                  /* play+0x374 (short) */
    int pic = views[chi1->view].frames[chi1->loop][chi1->frame].pic /* ADAPT: 2.06 ViewStruct is frames[loop][frame] */;
    /* views base 0xbff88; strides: view 2260, loop 280, frame 28; pic at +0x14 */
    w1 = spritewidth[pic];                                /* 0xc5b2c */
  } else
    w1 = play.char_width[cchar1];

  int w2;
  if (play.char_width[cchar2] == 0) {
    int pic = views[chi2->view].frames[chi2->loop][chi2->frame].pic /* ADAPT: as above */;
    w2 = spritewidth[pic];
  } else
    w2 = play.char_width[cchar2];

  w1 /= scalex;                                           /* 0xaf204 */
  w2 /= scalex;

  int cx1 = chi1->x - w1 / 2;                             /* +0x14 */
  int cx2 = chi2->x - w2 / 2;
  return (cx1 >= cx2 - w1) && (cx1 <= cx2 + w2);
}

/* ---- ChangeCharacterView
 * 2.50 @ 0x2cc90 (74 insns, extent 0x2cdb0)
 * C transcription: work/ags220/DELTA.md 3.4.ChangeCharacterView (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a014 */
void ChangeCharacterView(int charid, int viewnum) {
  if (!is_valid_character(charid))
    quit("!ChangeCharacterView: invalid character specified");
  viewnum--;                                    /* script views are 1-based */
  CharacterInfo *chi = &game.chars[charid];
  chi->defview   = viewnum;      /* +0x00 */
  chi->view      = viewnum;      /* +0x08 */
  chi->animating = 0;            /* +0x3e (short) */
  chi->frame     = 0;            /* +0x3a (short) */
  chi->wait      = 0;            /* +0x1c */
  if (views[viewnum].numloops /* WORD at +0 */ <= chi->loop)   /* chi->loop = +0x38 */
    chi->loop = 0;
}

/* ---- CreateGraphicOverlay
 * 2.50 @ 0x20314 (80 insns, extent 0x20408)
 * C transcription: work/ags220/DELTA.md 3.4.CreateGraphicOverlay (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x11660 */
int CreateGraphicOverlay(int xx, int yy, int slot, int trans) {
  int bmp = create_bitmap(spritewidth[slot] /*0xc5b2c*/, spriteheight[slot] /*0xca94c*/); /* 0x482b4 */
  wsetscreen(bmp);                                              /* 0x1668 */
  clear_to_color(bmp, bitmap_mask_color(bmp));                  /* 0x250fc(bmp, 0x25498(bmp)) */
  wputblock(0, 0, spritebitmaps[slot] /* 0xc0448 + slot*4 */, trans);   /* 0x23c8 */
  int id = add_screen_overlay(xx, yy, 100 /*OVER_CUSTOM*/, bmp);        /* 0x78a0 -> index */
  wsetscreen(abuf /*0xc5294*/);
  return screenover[id].type;                                   /* 0xe5690 + id*0x14, +0x04 */
}

/* ---- CreateTextOverlay
 * 2.50 @ 0x20408 (93 insns, extent 0x2055c)
 * C transcription: work/ags220/DELTA.md 3.4.CreateTextOverlay (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x11734 */
int CreateTextOverlay(int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[0x1f4];              /* the local frame is 0x1fc: buf[0x1f4]+ap+saved */
  va_list ap; va_start(ap, texx);
  vsprintf(buf, GetTranslation(texx), ap);   /* 0x20427 GetTranslation(0xd1ec), 0x20439 vsprintf(0x127c20) */
  va_end(ap);
  if (xx != 0x7530 /*OVR_AUTOPLACE*/) {
    xx  *= scalex;                 /* 0xaf204 */
    yy  *= scaley;                 /* 0xaf208 */
    wii *= scalex;
  }
  if (wii <= 7) wii = scrnwid / 2;                 /* 0xc5298 */
  if (xx < 0)   xx = scrnwid / 2 - wii / 2;
  if (clr == 0) clr = 0x10;
  int saved = crover_id /*0xc0390*/;
  crover_id = 2;
  return _display_at(xx, yy, wii, buf, saved, fontid, -clr);   /* 0x1fba4: 7 args (add $0x1c), arg4=&buf, returns its eax */
}

/* ---- DisableHotspot
 * 2.50 @ 0x27d60 (19 insns, extent 0x27dc8)
 * C transcription: work/ags220/DELTA.md 3.4.DisableHotspot (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x174b4 */
void DisableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 0x13 /*19*/))
    quit("!DisableHotspot: invalid hotspot specified");
  /* *(char**)(0xbff74) = the loaded room struct */
  *(char *)(room + 0x135c + hotspot) = 0;     /* per-hotspot "enabled" byte */
}

/* ---- DisplaySpeechBackground
 * 2.50 @ 0x2068c (64 insns, extent 0x20738)
 * C transcription: work/ags220/DELTA.md 3.4.DisplaySpeechBackground (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x119a0 */
int DisplaySpeechBackground(int charid, char *text) {
  int talkcolour = (game.chars[charid].flags /* +0x20 */ & 0xff000000) >> 24;
  int ovrl = CreateTextOverlay(0x7530 /*OVR_AUTOPLACE*/, charid, scrnwid / 2, 1 /*FONT_SPEECH*/,
                               -talkcolour, text);
  int idx = find_overlay_of_type(ovrl);            /* 0x7828 */
  screenover[idx].timeout /* +0x10 */ =
      (strlen(text) / play.text_speed + 1) * frames_per_second;   /* play+0xf4, 0xc031c */
  return ovrl;
}

/* ---- EnableHotspot
 * 2.50 @ 0x27dc8 (19 insns, extent 0x27e3c)
 * C transcription: work/ags220/DELTA.md 3.4.EnableHotspot (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1751c */
void EnableHotspot(int hotspot) {
  if ((hotspot <= 0) || (hotspot > 0x13 /*19*/))
    quit("!EnableHotspot: invalid hotspot specified");
  *(char *)(room + 0x135c + hotspot) = 1;
}

/* ---- EndCutscene
 * 2.50 @ 0x34198 (18 insns, extent 0x35198)
 * C transcription: work/ags250/DELTA.md 3.4 "EndCutscene" (2.50 body)
 */
int EndCutscene(void) {
    if (play.in_cutscene == 0)                  /* play+0x148 */
        quit("!EndCutscene: not in a cutscene");
    int retval = play.fast_forward;             /* play+0x14C */
    play.in_cutscene = 0;                       /* play+0x148 */
    play.fast_forward = 0;                      /* play+0x14C */
    UpdatePalette();                            /* call 0xcb50 = the UpdatePalette export */
    return retval;                              /* 1 = the player fast-forwarded it */
}

/* ---- FileReadInt
 * 2.50 @ 0x29730 (35 insns, extent 0x297a8)
 * C transcription: work/ags220/DELTA.md 3.4.FileReadInt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x180d4 */
int FileReadInt(FILE *f) {
  int ch = fgetc(f);                              /* 0x94e54 */
  if (ch != 'I') quit("!FileReadInt: File read back in wrong order");
  return get_int(f);                              /* 0x94f38 */
}

/* ---- FileReadRawChar
 * 2.50 @ 0x297a8 (25 insns, extent 0x29800)
 * C transcription: work/ags220/DELTA.md 3.4.FileReadRawChar (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18110 */
int FileReadRawChar(FILE *f) { return fgetc(f); }   /* 0x94e54 */

/* ---- FileReadRawInt
 * 2.50 @ 0x29800 (25 insns, extent 0x2986c)
 * C transcription: work/ags220/DELTA.md 3.4.FileReadRawInt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1812c */
int FileReadRawInt(FILE *f) { return get_int(f); }  /* 0x94f38 */

/* ---- FileWriteInt
 * 2.50 @ 0x296c4 (20 insns, extent 0x29730)
 * C transcription: work/ags220/DELTA.md 3.4.FileWriteInt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18084 */
void FileWriteInt(FILE *f, int valuetoWrite) {
  fputc('I', f);                                  /* 0x94c3c(0x49, f) */
  putw(valuetoWrite, f);                          /* 0x94edc */
}

/* ---- FlipScreen
 * 2.50 @ 0x27ea8 (17 insns, extent 0x27edc)
 * C transcription: work/ags220/DELTA.md 3.4.FlipScreen (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x175fc */
void FlipScreen(int way) {
  if ((way < 0) || (way > 3)) quit("!FlipScreen: invalid argument (0-3)");
  play.screen_flipped = (short)way;               /* play+0x450 */
}

/* ---- FollowCharacter
 * 2.50 @ 0x28a10 (12 insns, extent 0x28a60)
 * C transcription: work/ags220/DELTA.md 3.4.FollowCharacter (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17e50 */
void FollowCharacter(int cchar, int follow) {
  FollowCharacterEx(cchar, follow, 0x0a, 0x61);   /* distance 10, flags 0x61 */
}

/* ---- FollowCharacterEx
 * 2.50 @ 0x2896c (55 insns, extent 0x28a10)
 * C transcription: work/ags220/DELTA.md 3.4.FollowCharacterEx (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17dbc */
void FollowCharacterEx(int cchar, int follow, int dist, int info) {
  if ((cchar < 0) || (cchar >= game.numcharacters /*0xb5260*/) ||
      (follow < -1) || (follow >= game.numcharacters))
    quit("!FollowCharacter: Invalid character specified");
  game.chars[cchar].following /* +0x24 (short) */ = (short)follow;
  game.chars[cchar].followinfo /* +0x26 (short) */ = (short)((dist << 8) | info);
}

/* ---- GetBackgroundFrame
 * 2.50 @ 0x2d8d4 (7 insns, extent 0x2da24)
 * C transcription: work/ags220/DELTA.md 3.4.GetBackgroundFrame (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a73c */
int GetBackgroundFrame(void) { return play.bg_frame; }     /* play+0x100 */

/* ---- GetCurrentMusic
 * 2.50 @ 0x283c4 (7 insns, extent 0x283d8)
 * C transcription: work/ags250/DELTA.md 3.4 "GetCurrentMusic" (2.50 body)
 */
int GetCurrentMusic(void) {
    return play.cur_music_number;      /* play+0x61C */
}

/* ---- GetGameSpeed
 * 2.50 @ 0x2b5f0 (7 insns, extent 0x2b628)
 * C transcription: work/ags220/DELTA.md 3.4.GetGameSpeed (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18ee8 */
int GetGameSpeed(void) { return frames_per_second; }   /* 0xc031c */

/* ---- GetHotspotAt
 * 2.50 @ 0x2bb2c (42 insns, extent 0x2bbac)
 * C transcription: work/ags220/DELTA.md 3.4.GetHotspotAt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x193bc */
int GetHotspotAt(int x, int y) {
  x += viewport_x /*0xbff60*/ / scalex;     /* 0xaf204 */
  y += viewport_y /*0xbff64*/ / scaley;     /* 0xaf208 */
  if ((x >= *(short *)0xb2a8c /*room width*/) || (x < 0) || (y < 0) ||
      (y >= *(short *)0xb2a8e /*room height*/))
    return 0;
  return get_hotspot_at(x, y);              /* 0xf370 */
}

/* ---- GetLocationType
 * 2.50 @ 0x2bc44 (82 insns, extent 0x2bd44)
 * C transcription: work/ags220/DELTA.md 3.4.GetLocationType (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1943c */
int GetLocationType(int x, int y) {
  if (*(int *)0xc0298 >= 0) return 0;        /* guard: "room is (still) changing" - see UNRESOLVED */
  x += viewport_x / scalex;
  y += viewport_y / scaley;
  if ((x >= room_width) || (x < 0) || (y < 0) || (y >= room_height)) return 0;

  if (get_region_at(x, y) /* 0x163c0 */ >= 0) return 2;      /* on a region */
  /* the call re-subtracts the viewport offset (the callee adds it again) */
  if (GetObjectAt(x - viewport_x / scalex, y - viewport_y / scaley) >= 0) return 3;
  if (get_hotspot_at(x, y) /* 0xf370 */ > 0) return 1;
  return 0;
}

/* ---- GetMessageText
 * 2.50 @ 0x22acc (16 insns, extent 0x22b84)
 * C transcription: work/ags250/DELTA.md 3.4 "GetMessageText" (2.50 body)
 */
void GetMessageText(int msg, char *buffer) {
    if ((unsigned long)buffer <= 0x1000)        /* NULL / non-pointer guard, [ebp+0xc] */
        quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
    get_message_text(msg, buffer, 0);           /* call 0x229ac(msg, buffer, 0) */
}

/* ---- GetObjectAt
 * 2.50 @ 0x2668c (121 insns, extent 0x2685c)
 * C transcription: work/ags220/DELTA.md 3.4.GetObjectAt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x16108 */
int GetObjectAt(int x, int y) {
  int best = -1, bestbase = -1;
  x += viewport_x / scalex;
  y += viewport_y / scaley;
  for (int i = 0; i < *(int *)(room /*0xbff74*/ + 4) /*numobj*/; i++) {
    if (objects[i].on /* 0xcf76c + i*0x20, byte +0x1c */ != 1) continue;
    int ox = objects[i].x;                        /* +0x00 */
    int oy = objects[i].y;                        /* +0x04 */
    int pic = *(short *)((char *)&objects[i] + 0x0c);
    if (!is_pos_in_sprite(x, y, ox, oy - spriteheight[pic] /*0xca94c*/ / scaley,
                          pic, 0, 0, 0) /* 0x267a4: push 0,0,0,pic,oy-h/s,ox,y,x; add $0x20 */)
      continue;
    int base = *(short *)((char *)&objects[i] + 0x0e);
    if (base <= 0) base = objects[i].y;
    if (bestbase > base) continue;
    best = i; bestbase = base;
  }
  return best;
}

/* ---- GetObjectX
 * 2.50 @ 0x270a0 (22 insns, extent 0x27104)
 * C transcription: work/ags220/DELTA.md 3.4.GetObjectX (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x168e8 */
int GetObjectX(int object) {
  if (!is_valid_object(object)) quit("!GetObjectX: invalid object number");
  return objects[object].x;                 /* 0xcf76c + object*0x20 */
}

/* ---- GetObjectY
 * 2.50 @ 0x27104 (22 insns, extent 0x2716c)
 * C transcription: work/ags220/DELTA.md 3.4.GetObjectY (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1694c */
int GetObjectY(int object) {
  if (!is_valid_object(object)) quit("!GetObjectY: invalid object number");
  return objects[object].y;                 /* +0x04 */
}

/* ---- GetSaveSlotDescription
 * 2.50 @ 0x0d9b0 (29 insns, extent 0xda28)
 * C transcription: work/ags250/DELTA.md 3.4 "GetSaveSlotDescription" (2.50 body)
 */
void GetSaveSlotDescription(int slnum, char *buffer) {
    if ((unsigned long)buffer <= 0x1000)
        quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
    if (read_savegame_description(slnum, buffer) != 0)   /* call 0x31700(slnum, buffer) */
        return;
    sprintf(buffer, "INVALID SLOT %d", slnum);           /* call 0x129150; string verbatim */
}

/* ---- GetSliderValue
 * 2.50 @ 0x2ade8 (59 insns, extent 0x2aec8)
 * C transcription: work/ags220/DELTA.md 3.4.GetSliderValue (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18844 */
int GetSliderValue(int guin, int objn) {
  if ((guin < 0) || (guin >= numguis /*0xbd414*/)) quit("!GetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) /* 0x248c0 */ != 4 /*kButtonSlider*/)
    quit("!GetSliderValue: specified control is not a slider");
  /* guis base 0xbff78, stride 0x1c1? -> guis[guin] address = 0xbff78 + guin*0x1c4-ish,
     control pointer table at +0x94 */
  Control *ctl = guis[guin].controls[objn];
  return ctl->value;                        /* +0x28 */
}

/* ---- GetTime
 * 2.50 @ 0x252c0 (43 insns, extent 0x25694)
 * C transcription: work/ags250/DELTA.md 3.4 "GetTime" (2.50 body)
 *
 * UNRESOLVED: which component (hour/minute/second/day/month) each byte is. 3.2.1 maps
 * 1..5 to hour/min/sec/mday/mon+1; the byte order of these DOS time/date blocks cannot be
 * settled without tracing 0x12a810's INT 21h/31h wrapper.
 */
int GetTime(int param) {
    unsigned char t[4], d[4];
    get_time(t);          /* call 0x129560 -> 4 bytes at [ebp-4]   */
    get_date(d);          /* call 0x1295a0 -> 4 bytes at [ebp-8]   */
    switch (param) {
        case 1: return t[1];          /* movzx byte [ebp-3] */
        case 2: return t[0];          /* movzx byte [ebp-4] */
        case 3: return t[3];          /* movzx byte [ebp-1] */
        case 4: return (signed char)d[2];   /* movsx [ebp-6] */
        case 5: return (signed char)d[3];   /* movsx [ebp-5] */
    }
    quit("!GetTime: invalid parameter passed");
    return 0;
}

/* ---- GetTranslation
 * 2.50 @ 0x0d1ec (51 insns, extent 0xd28c)
 * C transcription: work/ags250/DELTA.md 3.4 "GetTranslation" (2.50 body)
 *
 * The '&'-prefix branch is the 2.50 form of the unfactor_speech_from_textlength feature.
 */
const char *GetTranslation(const char *s) {
    static int translation_len;                 /* ds:0x13a2e8 */
    translation_len = strlen(s);                /* call 0x127bf0 */
    if (s[0] == '&' && play.unfactor_speech_from_textlength != 0) {  /* play+0x140 */
        int i = 0;
        while (s[i] != ' ' && s[i] != 0) i++;
        i++;
        translation_len -= i;
    }
    if (transtree != NULL) {                    /* ds:0x181878 */
        const char *t = (const char*)treemap_find(transtree, s);   /* call 0x3c1b0 */
        if (t != NULL) return t;
    }
    return s;
}

/* ---- GetTranslationName
 * 2.50 @ 0x0d2fc (36 insns, extent 0xd36c)
 * C transcription: work/ags250/DELTA.md 3.4 "GetTranslationName" (2.50 body)
 *
 * 2.50 does NOT strip a directory prefix (the 3.2.1 "copyFrom = strchr(copyFrom,'\\')+1"
 * loops are absent), and the ".tra" strip only matches the FIRST occurrence.
 */
int GetTranslationName(char *buffer) {
    if ((unsigned long)buffer <= 0x1000)
        quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
    strcpy(buffer, (const char*)0x181880);      /* transFileName - copied WHOLESALE */
    if (strstr(buffer, ".tra") != NULL)         /* call 0x1278c0 */
        strstr(buffer, ".tra")[0] = 0;
    return IsTranslationAvailable();            /* call 0xd28c */
}

/* ---- GetViewportX
 * 2.50 @ 0x2d7b8 (13 insns, extent 0x2d7dc)
 * C transcription: work/ags220/DELTA.md 3.4.GetViewportX (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a668 */
int GetViewportX(void) { return viewport_x /*0xbff60*/ / scalex; }   /* 0xaf204 */

/* ---- GetViewportY
 * 2.50 @ 0x2d7dc (13 insns, extent 0x2d874)
 * C transcription: work/ags220/DELTA.md 3.4.GetViewportY (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a68c */
int GetViewportY(void) { return viewport_y /*0xbff64*/ / scaley; }   /* 0xaf208 */

/* ---- GetWalkableAreaAt
 * 2.50 @ 0x2bbac (51 insns, extent 0x2bc44)
 * C transcription: work/ags250/DELTA.md 3.4 "GetWalkableAreaAt" (2.50 body)
 */
int GetWalkableAreaAt(int xxx, int yyy) {
    xxx += offsetx / *(int *)0x1728e4;      /* divide_down_coordinate(offsetx) */
    yyy += offsety / *(int *)0x1728e8;
    if ((xxx >= thisroom.width) || (xxx < 0) || (yyy < 0) || (yyy >= thisroom.height))
        /* thisroom.width = word 0x174ff8, thisroom.height = word 0x174ffa */
        return 0;
    int result = get_walkable_area_pixel(*(block*)0x1728ec, xxx, yyy);  /* call 0x3dbd4 */
    if (result <= 0) return 0;
    return result;
}

/* ---- InputBox
 * 2.50 @ 0x28ca8 (21 insns, extent 0x28d80)
 * C transcription: work/ags250/DELTA.md 3.4 "InputBox" (2.50 body)
 *
 * The call at 0x28cce passes only one argument to 0xd1ec (msg) and then pushes the return
 * value plus [ebp+0xc] (buffer) into 0x3fba8.
 */
void InputBox(const char *msg, char *buffer) {
    if ((unsigned long)buffer <= 0x1000)
        quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
    enter_gui_mode();                    /* call 0xd90c */
    /* NOTE the odd register use: the translated message goes through call 0xd1ec
       (GetTranslation) and the RESULT is what is passed on */
    run_input_box(GetTranslation(msg), buffer);   /* call 0x3fba8(translated, buffer) */
    leave_gui_mode();                    /* call 0xd950 */
}

/* ---- IsButtonDown
 * 2.50 @ 0x14b98 (24 insns, extent 0x14ca4)
 * C transcription: work/ags250/DELTA.md 3.4 "IsButtonDown" (2.50 body)
 *
 * 2.50 only accepts 1..2 (LEFT/RIGHT); the middle button arrives elsewhere (2.50's
 * "mouse wheel and middle button support", game.options[21]).
 */
int IsButtonDown(int which) {
    if ((which < 1) || (which > 2))
        quit("!IsButtonDown: requires LEFT or RIGHT as input");
    return misbuttondown(which - 1) ? 1 : 0;          /* call 0x4e588 */
}

/* ---- IsMusicPlaying
 * 2.50 @ 0x27fa0 (45 insns, extent 0x28040)
 * C transcription: work/ags220/DELTA.md 3.4.IsMusicPlaying (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x176e4 */
int IsMusicPlaying(void) {
  if (*(int *)0xc0348) return 1;                    /* CD-audio channel active */
  if (*(int *)0xc0310 && *(int *)0xfadc0 >= 0) return 1;      /* MOD/stream channel */
  if (*(int *)0xbff48 && (poll_mp3(), 1) /*0x890c0; UNRESOLVED: poll_mp3 is void here*/) return 1;
  if (*(int *)0xc03a8 && *(int *)0xc03ac >= 0 &&
      audio_clip_is_playing(*(int *)0xc03a4) /*0x54c8c*/ >= 0) return 1;
  return 0;
}

/* ---- IsObjectAnimating
 * 2.50 @ 0x2716c (24 insns, extent 0x271dc)
 * C transcription: work/ags220/DELTA.md 3.4.IsObjectAnimating (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x169b4 */
int IsObjectAnimating(int object) {
  if (!is_valid_object(object)) quit("!IsObjectAnimating: invalid object number");
  return objects[object].animating /* byte +0x1a */ != 0;
}

/* ---- IsSoundPlaying
 * 2.50 @ 0x16a40 (13 insns, extent 0x16ad4)
 * C transcription: work/ags220/DELTA.md 3.4.IsSoundPlaying (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x15230 */
int IsSoundPlaying(void) {
  if (*(int *)0xc03a4 /*current sound clip*/ < 0) return 0;
  return audio_clip_is_playing(*(int *)0xc03a4) /*0x54c8c*/ >= 0;
}

/* ---- IsTimerExpired
 * 2.50 @ 0x2e580 (27 insns, extent 0x2e640)
 * C transcription: work/ags250/DELTA.md 3.4 "IsTimerExpired" (2.50 body)
 */
int IsTimerExpired(int timnum) {
    if ((timnum < 1) || (timnum > 20))
        quit("!IsTimerExpired: invalid timer number");
    if (play.script_timers[timnum] == 1) {            /* play+0xC34 + timnum*4 */
        play.script_timers[timnum] = 0;
        return 1;
    }
    return 0;
}

/* ---- IsTranslationAvailable
 * 2.50 @ 0x0d28c (10 insns, extent 0xd2fc)
 * C transcription: work/ags250/DELTA.md 3.4 "IsTranslationAvailable" (2.50 body)
 */
int IsTranslationAvailable(void) {
    return (transtree != NULL) ? 1 : 0;         /* ds:0x181878 */
}

/* ---- ListBoxAdd
 * 2.50 @ 0x2a258 (25 insns, extent 0x2a298)
 * C transcription: work/ags250/DELTA.md 3.4 "ListBoxAdd" (2.50 body)
 */
void ListBoxAdd(int guin, int objn, const char *newitem) {
    int listid = get_listbox(guin, objn);        /* call 0x2a104(guin, objn) */
    if (listbox_add_item(listid, newitem) < 0)   /* call 0x9310(listid, newitem) */
        quit("!ListBoxAdd: too many items added, list is full.");
}

/* ---- LoseInventory
 * 2.50 @ 0x25f78 (99 insns, extent 0x26170)
 * C transcription: work/ags220/DELTA.md 3.4.LoseInventory (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x153f4 */
void LoseInventory(int item) {
  if ((item < 0) || (item > 0x63 /*99*/)) quit("!LoseInventory: invalid inventory number");
  if (playerchar /*0xcf770*/->inv[item] /* +0x44, short */ > 0)
    playerchar->inv[item]--;
  if (item == playerchar->activeinv /* +0x34 */ && playerchar->inv[item] <= 0) {
    playerchar->activeinv = -1;
    if (GetCursorMode() /*0x19378*/ == 4 /*MODE_USE*/)
      set_cursor_mode(0);              /* 0xa674 */
  }
  update_invorder();                   /* 0xd468 */
}

/* ---- MergeObject
 * 2.50 @ 0x2418c (91 insns, extent 0x242ec)
 * C transcription: work/ags220/DELTA.md 3.4.MergeObject (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x13fc0 */
void MergeObject(int object) {
  if (!is_valid_object(object)) quit("!MergeObject: invalid object specified");
  helper_0xdc48(object);                       /* per-object pre-step (unidentified, see UNRESOLVED) */
  int oldabuf = abuf;                          /* 0xc03f4 */
  abuf = thisroom.ebscene[play.bg_frame];      /* ebscene[] array base 0xb2c14, play.bg_frame = play+0x100 */
  if (bitmap_color_depth(abuf) /*0x254ac*/ !=
      bitmap_color_depth(spritebitmaps[object] /* 0xe5be0 + object*4 */))
    quit("!MergeObject: unable to merge object due to color depth differences");
  blit_sprite(objects[object].x /*+0*/ * scalex,
              objects[object].y /*+4*/ * scaley - spriteheight[objects[object].pic /* +0x0c */] /*0xca94c*/ / 1,
              spritebitmaps[object]);      /* 0xd92c(x, y, bmp) */
  abuf = oldabuf;
  objects[object].on /* +0x1c */ = 2;          /* merged into the background */
}

/* ---- MoveCharacterBlocking
 * 2.50 @ 0x2d6a4 (48 insns, extent 0x2d728)
 * C transcription: work/ags220/DELTA.md 3.4.MoveCharacterBlocking (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a528 */
void MoveCharacterBlocking(int cchar, int x, int y, int direct) {
  if (direct) MoveCharacterDirect(cchar, x, y);     /* 0x19990 */
  else        MoveCharacter(cchar, x, y);           /* 0x19970 */
  do_main_cycle(2, &game.chars[cchar].walking /* +0x3c */);     /* 0x20480 */
}

/* ---- MoveCharacterDirect
 * 2.50 @ 0x2c2a4 (14 insns, extent 0x2c338)
 * C transcription: work/ags220/DELTA.md 3.4.MoveCharacterDirect (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x19990 */
void MoveCharacterDirect(int cchar, int x, int y) {
  walk_character(cchar, x, y, 1, 0);                /* 0x16b98 */
}

/* ---- MoveCharacterStraight
 * 2.50 @ 0x2c338 (85 insns, extent 0x2c4e8)
 * C transcription: work/ags220/DELTA.md 3.4.MoveCharacterStraight (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x19a24 */
void MoveCharacterStraight(int cchar, int x, int y) {
  if (!is_valid_character(cchar)) quit("!MoveCharacterStraight: invalid character specified");
  if (game.chars[cchar].room /* +0x0c */ != displayed_room /*0xc0290*/)
    quit("!MoveCharacterStraight: specified character not in current room");
  int x1 = x, y1 = y;
  move_speed_global /*0xf8c14*/ = walking_speed;          /* 0xaf210 */
  if (!can_see_from(game.chars[cchar].x, game.chars[cchar].y, x, y) /* 0x3f854 */) {
    x1 = *(int *)0xf8c18;       /* "straight line" endpoint set by the pathfinder */
    y1 = *(int *)0xf8c1c;
  }
  walk_character(cchar, x1, y1, 1, 0);
}

/* ---- MoveObjectDirect
 * 2.50 @ 0x2c680 (15 insns, extent 0x2c6a0)
 * C transcription: work/ags220/DELTA.md 3.4.MoveObjectDirect (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x19b20 */
void MoveObjectDirect(int object, int x, int y, int blocking) {
  move_object(object, x, y, blocking, 1);        /* 0x16a4c(object, x, y, arg4, 1) */
}

/* ---- MoveOverlay
 * 2.50 @ 0x2060c (38 insns, extent 0x2068c)
 * C transcription: work/ags220/DELTA.md 3.4.MoveOverlay (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x11920 */
void MoveOverlay(int id, int x, int y) {
  x *= scalex;
  y *= scaley;
  int idx = find_overlay_of_type(id);            /* 0x7828 */
  if (idx < 0) quit("!MoveOverlay: invalid overlay ID specified");
  screenover[idx].x /* +0x08 */ = x;
  screenover[idx].y /* +0x0c */ = y;
}

/* ---- MoveToWalkableArea
 * 2.50 @ 0x0fac8 (40 insns, extent 0xfbe4)
 * C transcription: work/ags250/DELTA.md 3.4 "MoveToWalkableArea" (2.50 body)
 */
void MoveToWalkableArea(int charid) {
    if (!is_valid_character(charid))            /* call 0x3bec8 */
        quit("!MoveToWalkableArea: invalid character specified");
    CharacterInfo *ch = &game.chars[charid];    /* game.chars = pointer at game+0xF28
                                                   (0x1774c0), stride 0x30C */
    move_character_to_xy(ch, ch->x, ch->y);     /* call 0xf914(&ch->x(+0x14), &ch->y(+0x18)) */
}

/* ---- ParseText
 * 2.50 @ 0x29168 (12 insns, extent 0x29188)
 * C transcription: work/ags250/DELTA.md 3.4 "ParseText" (2.50 body)
 */
void ParseText(char *text) {
    parse_sentence(text, &play.num_parsed_words, play.parsed_words, NULL, 0);
    /* call 0x28e54(text, &play+0xCAC, play+0xCB0, NULL, 0) */
}

/* ---- PauseGame
 * 2.50 @ 0x29d18 (5 insns, extent 0x29d24)
 * C transcription: work/ags220/DELTA.md 3.4.PauseGame (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x184ec */
void PauseGame(void) { pause_count /*0xbff58*/++; }      /* IsGamePaused (0x184d0) tests it */

/* ---- PlayAmbientSound
 * 2.50 @ 0x0c710 (112 insns, extent 0xcae4)
 * C transcription: work/ags250/DELTA.md 3.4 "PlayAmbientSound" (2.50 body)
 *
 * PARTIAL transcription: the prologue above is complete and verbatim; the tail
 * (0xc79d..0xcae4) was not transcribed.
 */
void PlayAmbientSound(int channel, int sndnum, int vol, int x, int y) {
    char buf[64];                                           /* ADAPT: the engine's shared buffer, undeclared in the transcription */
    if (channel != 1)
        quit("!PlayAmbientSound: channel must be 1");       /* 2.50: only channel 1 */
    if ((vol < 1) || (vol > 255))
        quit("!PlayAmbientSound: volume must be 1 to 255");
    StopAmbientSound(channel);                              /* call 0xc61c */
    sprintf(buf, "sound%d.ogg", sndnum);                    /* call 0x129150 */
    ambient_channel = load_sound(buf, vol, 1);              /* call 0xc2a4 -> ds:0x1b5360 */
    if (ambient_channel == NULL) {
        sprintf(buf, "sound%d.mp3", sndnum);
        /* UNRESOLVED: the tail of PlayAmbientSound (0xc79d..0xcae4) was NOT
         * transcribed (DELTA 250 U15, "PARTIAL").  Listing:
         * new_exports_disasm.txt entry "220 PlayAmbientSound". */
    }
}

/* ---- PlayMP3File
 * 2.50 @ 0x28438 (58 insns, extent 0x285b0)
 * C transcription: work/ags250/DELTA.md 3.4 "PlayMP3File" (2.50 body)
 *
 * The 0x24 / 0x18 bound check is the strcpy target size-1 (playmp3file_name[25]).
 * 2.50 accepts BOTH MOD (type 5) and MP3 (type 2) through this one export; 3.2.1 is MP3-only.
 */
void PlayMP3File(char *filename) {
    if (strlen(filename) > 0x18)                /* call 0x127bf0, jbe -> >24 is fatal */
        quit("!PlayMP3File: filename too long");
    StopMusic();                                /* call 0x27edc = the StopMusic export */
    if (play_music_or_mod(filename, play.music_repeat)) {   /* call 0xba08(name, repeat) */
        music_type = 5;                         /* dword 0x1817c4 */
        play.cur_music_number = 1000;           /* play+0x61C */
        if (filename != play.playmp3file_name)  /* play+0xD68 */
            strcpy(play.playmp3file_name, filename);
    }
    else if (play_mp3(filename, play.music_repeat)) {       /* call 0xb7e8(name, repeat) */
        music_type = 2;
        play.cur_music_number = 1000;
        if (filename != play.playmp3file_name)
            strcpy(play.playmp3file_name, filename);
    }
    else
        printf_something("PlayMP3File: file '%s' not found or cannot play", filename);
        /* call 0xb640(fmt, filename) - a non-fatal message helper, NOT quit() */
}

/* ---- ReleaseViewport
 * 2.50 @ 0x2d7a8 (5 insns, extent 0x2d7b8)
 * C transcription: work/ags220/DELTA.md 3.4.ReleaseViewport (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a658 */
void ReleaseViewport(void) { play.offsets_locked = 0; }   /* play+0x452 (short) */

/* ---- RemoveOverlay
 * 2.50 @ 0x202e4 (18 insns, extent 0x20314)
 * C transcription: work/ags220/DELTA.md 3.4.RemoveOverlay (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x11630 */
void RemoveOverlay(int id) {
  if (find_overlay_of_type(id) /*0x7828*/ < 0) quit("!RemoveOverlay: invalid overlay id passed");
  remove_screen_overlay(id);                     /* 0x76b8 */
}

/* ---- RemoveWalkableArea
 * 2.50 @ 0x27c74 (20 insns, extent 0x27cf4)
 * C transcription: work/ags220/DELTA.md 3.4.RemoveWalkableArea (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x173c8 */
void RemoveWalkableArea(int area) {
  if ((area <= 0) || (area > 0xf)) quit("!RemoveWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 0;              /* play+0x440 */
  helper_0x8060();                               /* recalculation hook (see UNRESOLVED) */
}

/* ---- ResetRoom
 * 2.50 @ 0x2b37c (104 insns, extent 0x2b53c)
 * C transcription: work/ags220/DELTA.md 3.4.ResetRoom (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18d00 */
void ResetRoom(int roomnum) {
  if (roomnum == displayed_room) quit("!ResetRoom: cannot reset current room");
  if ((roomnum < 0) || (roomnum > 0x12b /*299*/)) quit("!ResetRoom: invalid room number");
  RoomStatus *rs = &roomstats[roomnum];          /* roomstats 0xc52a8, stride 0x1390 */
  if (rs->beenhere /* +0x000 */ != 0) {
    if (rs->tsdata /* +0x16c */ != NULL) free(rs->tsdata);       /* 0x94af0 */
    rs->tsdata = NULL;
    rs->tsdatasize /* +0x168 */ = 0;
  }
  rs->beenhere = 0;
}

/* ---- RestoreGameSlot
 * 2.50 @ 0x0d974 (15 insns, extent 0xd9b0)
 * C transcription: work/ags220/DELTA.md 3.4.RestoreGameSlot (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x6e7c */
void RestoreGameSlot(int slot) {
  if (inside_script)                       /* *(int*)0xc0328 */
    *(int *)((char *)curscript /*0xc0240*/ + 0x0c) = slot;    /* defer until the script ends */
  else
    restore_game(0, slot);                 /* 0x1cb60(0, slot) */
}

/* ---- RestoreWalkableArea
 * 2.50 @ 0x27cf4 (20 insns, extent 0x27d60)
 * C transcription: work/ags220/DELTA.md 3.4.RestoreWalkableArea (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17448 */
void RestoreWalkableArea(int area) {
  if ((area <= 0) || (area > 0xf)) quit("!RestoreWalkableArea: invalid area number specified (1-15).");
  play.walkable_areas_on[area] = 1;              /* play+0x440 */
  helper_0x8060();
}

/* ---- Said
 * 2.50 @ 0x29188 (20 insns, extent 0x292ec)
 * C transcription: work/ags250/DELTA.md 3.4 "Said" (2.50 body)
 */
int Said(char *checkwords) {
    short words[15];
    int numword = 0;
    return parse_sentence(checkwords, &numword, words,
                          play.parsed_words, play.num_parsed_words);
    /* call 0x28e54(checkwords, &numword, words, play+0xCB0, play+0xCAC) */
}

/* ---- SaidUnknownWord
 * 2.50 @ 0x28d80 (20 insns, extent 0x29168)
 * C transcription: work/ags250/DELTA.md 3.4 "SaidUnknownWord" (2.50 body)
 */
int SaidUnknownWord(char *buffer) {
    if ((unsigned long)buffer <= 0x1000)
        quit("!String argument was null: make sure you pass a string, not an int, as a buffer");
    strcpy(buffer, play.bad_parsed_word);        /* play+0xCCE */
    if (play.bad_parsed_word[0] == 0) return 0;
    return 1;
}

/* ---- SaveGameSlot
 * 2.50 @ 0x30ea4 (484 insns, extent 0x31ea4)
 * C transcription: work/ags220/DELTA.md 3.4.SaveGameSlot (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1c454 -- full save writer (the script export wrapper; 459 instructions) */
void SaveGameSlot(int slot, char *descript) {
  char nametouse[20];
  sprintf(nametouse, "agssave.%03d", slot);      /* template at 0xc03b0 */
  FILE *f = fopen(nametouse, "wb");              /* 0x94cbc */
  fwrite(sgsig /*0xc03b4*/, sgsiglen /*0xc03b8 = 32*/, 1, f);      /* 0x94754 */
  fputstring(descript, f);                       /* 0x2fec */
  putw(7, f);                                    /* SGVERSION, 0x94edc */
  fwrite("2.20.154", 8, 1, f);                   /* string at 0x1c44a */
  putw(scrnheight /*0xc529c*/, f);
  putw(frames_per_second /*0xc031c*/, f);
  putw(0xc5b1c /*cursor state 1*/, f);
  putw(0xc5b20 /*cur_mode*/, f);
  putw(viewport_x /*0xbff60*/, f);
  putw(viewport_y /*0xbff64*/, f);
  putw(0xbff6c /*loopcounter?*/, f);
  int gdatasize = *(int *)((char *)gameinst + 0x08);  /* global script data segment */
  putw(gdatasize, f);
  fwrite(*(void **)((char *)gameinst + 0x04), gdatasize, 1, f);
  if (croom /*0xbff84*/ != NULL) {               /* sync the room script's data copy */
    /* UNRESOLVED: these two lines were NOT transcribed (SaveGameSlot is a
     * PARTIAL transcription, DELTA 220 3.4.47).  The 2.20 code wrote
     * croom->tsdatasize (+0x168) from the room script instance at +0x08. */
  }
  int roomnum = find_highest_room_entered() /*0x1c3d8*/ + 1;
  putw(roomnum, f);
  fwrite(roomstats /*0xc52a8*/, 0x1390, roomnum, f);
  for (int i = 0; i < roomnum; i++)
    if (roomstats[i].tsdatasize /*+0x168*/ > 0)
      fwrite(roomstats[i].tsdata /*+0x16c*/, roomstats[i].tsdatasize, 1, f);

  fwrite(&play /*0xc52ac*/, 0x468, 1, f);        /* GameState */
  fwrite(mls /*0xdf78c*/, 0x110, 0x3c /*60 MoveLists*/, f);
  fwrite(&game /*0xb2c28*/, 0xbf84, 1, f);       /* GameStruct */
  fwrite(game.chars /*0xb5264*/, 0x140, game.numcharacters /*0xb5260*/, f);
  putw(displayed_room /*0xc0290*/, f);
  fwrite(palette /*0xc5714*/, 4, 0x100, f);
  for (int i = 0; i < numdialogs /*0xbcbf4*/; i++)
    fwrite(&dialog[i].optionflags /*0xe374c + i*0x484 + 0x41c*/, 4, 0xf, f);
  putw(0xc0298, f); putw(0xc029c, f); putw(0xc02a0, f);
  putw(pause_count /*0xbff58*/, f);
  putw(0x131158, f);
  save_room_data_segment();   /* UNRESOLVED: draft passed (f, guis, game); the 2.50
     save_room_data_segment in this tree takes no args */
  putw(numscreenover /*0xc0288*/, f);
  fwrite(screenover /*0xe5690*/, 0x14, numscreenover, f);
  for (int i = 0; i < numscreenover; i++) {
    if (screenover[i].pic /*+0x00*/) {
      putw(screenover[i].pic->w, f);
      putw(screenover[i].pic->h, f);
      putw(bitmap_color_depth(screenover[i].pic) /*0x254ac*/, f);
      int bytes_per_pixel = (bitmap_color_depth(screenover[i].pic) + 7) / 8;
      for (int y = 0; y < screenover[i].pic->h; y++)
        fwrite(screenover[i].pic->line[y], 1, screenover[i].pic->w * bytes_per_pixel, f);
    }
  }
  fclose(f);                                     /* 0x945a8 */
}

/* ---- SeekMODPattern
 * 2.50 @ 0x28040 (14 insns, extent 0x28068)
 * C transcription: work/ags220/DELTA.md 3.4.SeekMODPattern (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17768 */
void SeekMODPattern(int patnum) {
  if (*(int *)0xbff48 /*MOD music in use*/ && (poll_mp3(), 1) /*0x890c0; poll_mp3 is void here*/)
    mod_seek_pattern(patnum);                    /* 0x89008 */
}

/* ---- SetActiveInventory
 * 2.50 @ 0x14aa0 (48 insns, extent 0x14b4c)
 * C transcription: work/ags220/DELTA.md 3.4.SetActiveInventory (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0xae30 */
void SetActiveInventory(int ninv) {
  if (ninv == -1) {
    playerchar->activeinv /* +0x34 */ = -1;
    if (GetCursorMode() /*0x19378*/ == 4) set_cursor_mode(0);
  } else {
    if ((ninv <= 0) || (ninv > 100)) quit("!SetActiveInventory: invalid inventory number");
    if (playerchar->inv[ninv] /* +0x44 short */ <= 0)
      quit("!SetActiveInventory: player doesn't have any of that inventory");
    update_inv_cursor(ninv);                     /* 0xa464 = set_inv_item_cursor */
    playerchar->activeinv = ninv;
    set_cursor_mode(4 /*MODE_USE*/);
  }
}

/* ---- SetButtonPic
 * 2.50 @ 0x2afbc (132 insns, extent 0x2b15c)
 * C transcription: work/ags220/DELTA.md 3.4.SetButtonPic (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18994 */
void SetButtonPic(int guin, int objn, int pictype, int newpic) {
  if ((guin < 0) || (guin >= numguis /*0xbd414*/)) quit("!SetButtonPic: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numControls /* +0x3c */))
    quit("!SetButtonPic: invalid object number");
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 1 /*kButton*/)
    quit("!SetButtonPic: specified control is not a button");
  if ((pictype <= 0) || (pictype > 3)) quit("!SetButtonPic: invalid pic type");
  Control *but = guis[guin].controls[objn];      /* guis[guin] + 0x94 + objn*4 */
  if (pictype == 1) {
    if (*(int *)((char *)but + 0x68) == 0 && *(int *)((char *)but + 0x64) == 0)
      *(int *)((char *)but + 0x60) = newpic;      /* default pic, if none set */
    *(int *)((char *)but + 0x54) = newpic;
  } else if (pictype == 2) {
    if (*(int *)((char *)but + 0x68) != 0 && *(int *)((char *)but + 0x64) == 0)
      *(int *)((char *)but + 0x60) = newpic;
    *(int *)((char *)but + 0x58) = newpic;
  } else {
    if (*(int *)((char *)but + 0x64) != 0)
      *(int *)((char *)but + 0x60) = newpic;
    *(int *)((char *)but + 0x5c) = newpic;
  }
}

/* ---- SetCharacterClickable
 * 2.50 @ 0x2cdb0 (63 insns, extent 0x2cea8)
 * C transcription: work/ags220/DELTA.md 3.4.SetCharacterClickable (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a104 */
void SetCharacterClickable(int charid, int clickable) {
  if (!is_valid_character(charid)) quit("!SetCharacterClickable: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->flags /* +0x20 */ &= ~0x4;                /* bit 2 = "no clickable" */
  if (!clickable) chi->flags |= 0x4;
}

/* ---- SetCharacterIdle
 * 2.50 @ 0x14ca4 (99 insns, extent 0x14de0)
 * C transcription: work/ags220/DELTA.md 3.4.SetCharacterIdle (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17e98 */
void SetCharacterIdle(int charid, int idleview, int timeout) {
  if (!is_valid_character(charid)) quit("!SetCharacterIdle: Invalid character specified");
  CharacterInfo *chi = &game.chars[charid];
  chi->idleview /* +0x28 */ = idleview - 1;      /* script views are 1-based */
  *(short *)((char *)chi + 0x2c) /* idletime */ = (short)timeout;
  *(short *)((char *)chi + 0x2e) /* idleleft */ = (short)timeout;
}

/* ---- SetCharacterProperty
 * 2.50 @ 0x28b80 (75 insns, extent 0x28c70)
 * C transcription: work/ags250/DELTA.md 3.4 "SetCharacterProperty" (2.50 body)
 *
 * The tail of the function (0x28c0a..0x28c70) repeats the same compute-and-test to apply
 * the change to the runtime render state; it touches only game.chars[who]+0x20.
 */
void SetCharacterProperty(int who, int flag, int yesorno) {
    if (!is_valid_character(who))                       /* call 0x3bec8 */
        quit("!SetCharacterProperty: Invalid character specified");
    if ((yesorno < 0) || (yesorno > 1))
        quit("!SetCharacterProperty: parameter 3 must be 0 or 1");
    CharacterInfo *ch = &game.chars[who];               /* game+0xF28, stride 0x30C */
    if (yesorno) ch->flags |= flag;                     /* ch+0x20 */
    else         ch->flags &= ~flag;                    /* ch+0x20 */
}

/* ---- SetCharacterSpeed
 * 2.50 @ 0x2c738 (51 insns, extent 0x2c7fc)
 * C transcription: work/ags220/DELTA.md 3.4.SetCharacterSpeed (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x19bd8 */
void SetCharacterSpeed(int charid, int speed) {
  if (!is_valid_character(charid)) quit("!SetCharacterSpeed: invalid character");
  if ((speed <= 0) || (speed > 0x32 /*50*/)) quit("!SetCharacterSpeed: invalid speed value");
  CharacterInfo *chi = &game.chars[charid];
  if (chi->walking /* +0x3c short */ != 0)
    quit("!SetCharacterSpeed: cannot change speed while walking");
  chi->walkspeed /* +0x40 short */ = (short)speed;
}

/* ---- SetCharacterTransparency
 * 2.50 @ 0x23a58 (120 insns, extent 0x23bd0)
 * C transcription: work/ags220/DELTA.md 3.4.SetCharacterTransparency (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x13a10 */
void SetCharacterTransparency(int charid, int trans) {
  if (!is_valid_character(charid)) quit("!SetCharTransparent: invalid object number specified");
  if ((trans < 0) || (trans > 100))
    quit("!SetCharTransparent: transparency value must be between 0 and 100");
  CharacterInfo *chi = &game.chars[charid];
  if (trans == 0)
    *(short *)((char *)chi + 0x30) = 0;                 /* transparency (short) */
  else
    *(short *)((char *)chi + 0x30) = (short)((100 - trans) * 25 / 10);   /* *2.5 -> 0..250 */
}

/* ---- SetGUIPosition
 * 2.50 @ 0x29c48 (65 insns, extent 0x29d18)
 * C transcription: work/ags220/DELTA.md 3.4.SetGUIPosition (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18410 */
void SetGUIPosition(int guin, int x, int y) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetGUIPosition: invalid GUI number");
  if ((x < 0) || (y < 0) || (x > 0x13f) || (y > 0xc7))
    quit("!SetGUIPosition: co-ordinates must lie in range (0,0) - (319,199)");
  guis[guin].x /* +0x28 */ = x * scalex;
  guis[guin].y /* +0x2c */ = y * scaley;
}

/* ---- SetInvItemPic
 * 2.50 @ 0x14334 (36 insns, extent 0x143b0)
 * C transcription: work/ags220/DELTA.md 3.4.SetInvItemPic (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0xa71c */
void SetInvItemPic(int item, int newpic) {
  /* ADAPT (2.50): the 2.20 body read *(short *)0xbb160 (= game.numinvitems) and
     wrote *(int *)(game_base + 0x8558 + item*0x14) (the 2.20 stride-0x14 table).
     The 2.50 GameStruct has invinfo[300] of 0x44 with pic at +0x1C, PROVEN by
     DELTA 250 4.3. */
  if ((item <= 1) || (item > game.numinvitems))
    quit("!SetInvItemPic: invalid inventory item specified");
  game.invinfo[item].pic = newpic;
  if (cur_mode /*0xc5b20*/ == 4 && playerchar->activeinv /*+0x34*/ == item) {
    update_inv_cursor(item);                     /* 0xa464 */
    set_mouse_cursor(cur_mode);                  /* 0xa534 */
  }
}

/* ---- SetInvDimensions
 * 2.50 @ 0x340c0 (9 insns, extent 0x34138)
 * C transcription: work/ags250/DELTA.md 3.4 "SetInvDimensions" (2.50 body)
 *
 * 2.50 has no GUI itemWidth/itemHeight propagation (no guiinv[], no guis_need_update).
 */
void SetInvDimensions(int ww, int hh) {
    play.inv_item_wid = ww;        /* play+0x100 */
    play.inv_item_hit = hh;        /* play+0x104 */
    play.inv_numdisp  = 0;         /* play+0xE8  */
}

/* ---- SetLabelText
 * 2.50 @ 0x2a940 (110 insns, extent 0x2ab30)
 * C transcription: work/ags220/DELTA.md 3.4.SetLabelText (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18598 */
void SetLabelText(int guin, int objn, char *text) {
  if (strlen(text) /*0x94be0; StrLen is registered as strlen*/ > 0xbe /*190*/) quit("!SetLabelText: text too long");
  if ((guin < 0) || (guin >= numguis)) quit("!SetLabelText: invalid GUI number");
  if ((objn < 0) || (objn >= guis[guin].numControls /*+0x3c*/))
    quit("!SetLabelTexT: invalid object number");        /* capital T verbatim */
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 2 /*kLabel*/)
    quit("!SetLabelText: specified control is not a label");
  Control *lab = guis[guin].controls[objn];
  strcpy((char *)lab + 0x20, text);                      /* 0x94ff0; label text at +0x20 */
}

/* ---- SetMusicMasterVolume
 * 2.50 @ 0x282e0 (21 insns, extent 0x28354)
 * C transcription: work/ags250/DELTA.md 3.4 "SetMusicMasterVolume" (2.50 body)
 *
 * Identical in shape to 3.2.1 ac.cpp:18378, including the +60.
 */
void SetMusicMasterVolume(int newvol) {
    if ((newvol < 0) | (newvol > 100))     /* compiled as (newvol>>31) | (newvol>100) */
        quit("!SetMusicMasterVolume: invalid volume - must be from 0-100");
    play.music_master_volume = newvol + 60;   /* play+0xC04 */
    update_music_volume();                    /* call 0x28150 */
}

/* ---- SetMusicRepeat
 * 2.50 @ 0x283d8 (6 insns, extent 0x28438)
 * C transcription: work/ags250/DELTA.md 3.4 "SetMusicRepeat" (2.50 body)
 */
void SetMusicRepeat(int loopflag) {
    play.music_repeat = loopflag;      /* play+0x620 */
}

/* ---- SetMusicVolume
 * 2.50 @ 0x28274 (15 insns, extent 0x282e0)
 * C transcription: work/ags250/DELTA.md 3.4 "SetMusicVolume" (2.50 body)
 *
 * 2.50 is the older, stricter form (1..5). 3.2.1 allows -3..5 and words the quit text
 * differently, so the 2.50 string is the one above, verbatim.
 */
void SetMusicVolume(int newvol) {
    if ((newvol < 1) || (newvol > 5))
        quit("!SetMusicVolume: invalid volume number. Must be from 1 to 5.");
    thisroom.options[ST_VOLUME] = (char)newvol;   /* ONE byte at 0x17322d - thisroom, not play */
    update_music_volume();                        /* call 0x28150 */
}

/* ---- SetNormalFont
 * 2.50 @ 0x20bf8 (15 insns, extent 0x20c64)
 * C transcription: work/ags250/DELTA.md 3.4 "SetNormalFont" (2.50 body)
 */
void SetNormalFont(int fontnum) {
    if ((fontnum < 0) || (fontnum >= game.numfonts))   /* game+0x6E0 = 0x176c78 */
        quit("!SetNormalFont: invalid font number.");
    play.normal_font = fontnum;                        /* play+0xC90 */
}

/* ---- SetObjectTransparency
 * 2.50 @ 0x237bc (97 insns, extent 0x23924)
 * C transcription: work/ags220/DELTA.md 3.4.SetObjectTransparency (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x138a0 */
void SetObjectTransparency(int object, int trans) {
  if (!is_valid_object(object)) quit("!SetObjectTransparent: invalid object number specified");
  if ((trans < 0) || (trans > 0x64 /*100*/))
    quit("!SetObjectTransparent: transparency value must be between 0 and 100");
  if (trans == 0)
    objects[object].transparency /* +0x08 */ = 0;
  else
    objects[object].transparency = (100 - trans) * 25 / 10;    /* same *2.5 scaling as characters */
}

/* ---- SetScreenTransition
 * 2.50 @ 0x223e8 (14 insns, extent 0x2244c)
 * C transcription: work/ags250/DELTA.md 3.4 "SetScreenTransition" (2.50 body)
 */
void SetScreenTransition(int newtrans) {
    if ((newtrans < 0) || (newtrans > 2))       /* FADE_LAST == 2 in 2.50 */
        quit("!SetScreenTransition: invalid transition type");
    play.fade_effect = newtrans;                /* play+0x164 */
}

/* ---- SetSkipSpeech
 * 2.50 @ 0x2244c (14 insns, extent 0x224d4)
 * C transcription: work/ags250/DELTA.md 3.4 "SetSkipSpeech" (2.50 body)
 *
 * 2.50 stores the user value 0..3 directly; there is no user_to_internal_skip_speech()
 * translation (that indirection is what 3.2.1 adds, together with mode 4). The read side
 * (speech skip) compares play+0xC2C against 1 / 2 / 3 at 0x15ac1, 0x15c0d and 0x19173.
 */
void SetSkipSpeech(int newval) {
    if ((newval < 0) || (newval > 3))
        quit("!SetSkipSpeech: invalid skip mode specified (0,1,2,3)");
    play.cant_skip_speech = newval;      /* play+0xC2C, stored RAW */
}

/* ---- SetSliderValue
 * 2.50 @ 0x2acac (73 insns, extent 0x2ade8)
 * C transcription: work/ags220/DELTA.md 3.4.SetSliderValue (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18710 */
void SetSliderValue(int guin, int objn, int value) {
  if ((guin < 0) || (guin >= numguis)) quit("!SetSliderValue: invalid GUI number");
  if (get_control_type(&guis[guin], objn) /*0x248c0*/ != 4 /*kButtonSlider*/)
    quit("!SetSliderValue: specified control is not a slider");
  Control *sl = guis[guin].controls[objn];
  if (value > *(int *)((char *)sl + 0x24) /*max*/) value = *(int *)((char *)sl + 0x24);
  if (value < *(int *)((char *)sl + 0x20) /*min*/) value = *(int *)((char *)sl + 0x20);
  *(int *)((char *)sl + 0x28) /*value*/ = value;
}

/* ---- SetSoundVolume
 * 2.50 @ 0x28354 (39 insns, extent 0x283c4)
 * C transcription: work/ags250/DELTA.md 3.4 "SetSoundVolume" (2.50 body)
 */
void SetSoundVolume(int newvol) {
    if ((newvol < 0) | (newvol > 255))
        quit("!SetSoundVolume: invalid volume - must be from 0-255");
    play.sound_volume = newvol;              /* play+0xC88 */
    if (IsSoundPlaying()) {                  /* call 0x16a40 = the IsSoundPlaying export */
        SOUNDCLIP *ch = *(SOUNDCLIP**)0x181860;   /* the single legacy sound channel */
        /* UNRESOLVED: the 2.50 body makes a virtual call through vtable slot
         * +0x18 (MSVC this-adjust); the SOUNDCLIP layout was not measured. */
        soundclip_set_volume(ch, newvol);
    }
    update_ambient_sound_vol();              /* call 0xc48c */
}

/* ---- SetSpeechFont
 * 2.50 @ 0x20ba4 (15 insns, extent 0x20bf8)
 * C transcription: work/ags250/DELTA.md 3.4 "SetSpeechFont" (2.50 body)
 */
void SetSpeechFont(int fontnum) {
    if ((fontnum < 0) || (fontnum >= game.numfonts))   /* game+0x6E0 */
        quit("!SetSpeechFont: invalid font number.");
    play.speech_font = fontnum;                        /* play+0xC94 */
}

/* ---- SetSpeechStyle
 * 2.50 @ 0x20c64 (14 insns, extent 0x20cb0)
 * C transcription: work/ags250/DELTA.md 3.4 "SetSpeechStyle" (2.50 body)
 */
void SetSpeechStyle(int newstyle) {
    if ((newstyle < 0) || (newstyle > 3))
        quit("!SetSpeechStyle: must use a SPEECH_* constant as parameter");
    game.options[OPT_SPEECHTYPE] = newstyle;    /* game.options[10] at 0x1765f4 */
}

/* ---- SetSpeechVolume
 * 2.50 @ 0x20b18 (36 insns, extent 0x20ba4)
 * C transcription: work/ags250/DELTA.md 3.4 "SetSpeechVolume" (2.50 body)
 *
 * Note the ordering difference vs 3.2.1 (there the volume is stored first).
 */
void SetSpeechVolume(int newvol) {
    if ((newvol < 0) | (newvol > 255))
        quit("!SetSpeechVolume: invalid volume - must be from 0-255");
    SOUNDCLIP *ch = *(SOUNDCLIP**)0x18185c;       /* the speech channel */
    if (ch != NULL) {
        /* UNRESOLVED: virtual call, vtable slot +0x18 (as in SetSoundVolume) */
        soundclip_set_volume(ch, newvol);
    }
    play.speech_volume = newvol;                  /* play+0xC8C - stored AFTER the call */
}

/* ---- SetTalkingColor
 * 2.50 @ 0x2c7fc (25 insns, extent 0x2c89c)
 * C transcription: work/ags220/DELTA.md 3.4.SetTalkingColor (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x19cb8 */
void SetTalkingColor(int charid, int color) {
  if (!is_valid_character(charid)) quit("!SetTalkingColor: invalid character");
  if ((color < 0) || (color > 0xff)) quit("!SetTAlkingColor: invalid colour specified"); /* capital A verbatim */
  char *chi = (char *)&game.chars[charid];
  *(int *)(chi + 0x20) /*flags*/ =
      (*(int *)(chi + 0x20) & 0x00ffffff) | (color << 24);   /* talk colour in the flags' top byte */
}

/* ---- SetTextOverlay
 * 2.50 @ 0x2055c (45 insns, extent 0x2060c)
 * C transcription: work/ags220/DELTA.md 3.4.SetTextOverlay (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1187c */
void SetTextOverlay(int ovrid, int xx, int yy, int wii, int fontid, int clr, char *texx, ...) {
  char buf[0x1f4];              /* the local frame was 0x1f4 bytes ([ebp-0x1f4]) */
  va_list ap; va_start(ap, texx);
  helper_0x94c04(buf, texx, ap);          /* varargs formatter (see CreateTextOverlay) */
  va_end(ap);
  RemoveOverlay(ovrid);
  crover_id /*0xc0390*/ = ovrid;          /* so CreateTextOverlay reuses this type id */
  if (CreateTextOverlay(xx, yy, wii, fontid, clr, buf) != ovrid)
    quit("SetTextOverlay internal error: inconsistent type ids");
}

/* ---- SetTimer
 * 2.50 @ 0x2e51c (18 insns, extent 0x2e580)
 * C transcription: work/ags250/DELTA.md 3.4 "SetTimer" (2.50 body)
 */
void SetTimer(int timnum, int timeout) {          /* exported as "SetTimer", the 2.50 name */
    if ((timnum < 1) || (timnum > 20))
        quit("!StartTimer: invalid timer number");    /* NOTE: the string still says StartTimer */
    play.script_timers[timnum] = timeout;             /* play+0xC34 + timnum*4 */
}

/* ---- SetViewport
 * 2.50 @ 0x2d774 (12 insns, extent 0x2d7a8)
 * C transcription: work/ags220/DELTA.md 3.4.SetViewport (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1a62c */
void SetViewport(int x, int y) {
  viewport_x /*0xbff60*/ = x * scalex;    /* 0xaf204 */
  viewport_y /*0xbff64*/ = y * scaley;    /* 0xaf208 */
  play.offsets_locked /* play+0x452 (short) */ = 1;
}

/* ---- SetVoiceMode
 * 2.50 @ 0x20cf8 (26 insns, extent 0x20d48)
 * C transcription: work/ags250/DELTA.md 3.4 "SetVoiceMode" (2.50 body)
 */
void SetVoiceMode(int newmode) {
    if ((newmode < 0) | (newmode > 2))                /* unsigned-style test, as in 3.2.1 */
        quit("!SetVoiceMode: invalid mode number (must be 0,1,2)");
    if (play.want_speech < 0)                         /* play+0xC28 */
        play.want_speech = (-newmode) - 1;
    else
        play.want_speech = newmode;
}

/* ---- SetWalkBehindBase
 * 2.50 @ 0x27e3c (22 insns, extent 0x27ea8)
 * C transcription: work/ags220/DELTA.md 3.4.SetWalkBehindBase (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x17590 */
void SetWalkBehindBase(int area, int baseline) {
  if ((area <= 0) || (area > 0xe)) quit("!SetWalkBehindBase: invalid walk-behind area specified");
  *(short *)(room /*0xbff74*/ + 0x1370 + area * 2) = (short)baseline;   /* per-area baseline */
}

/* ---- ShakeScreen
 * 2.50 @ 0x2b918 (71 insns, extent 0x2b9f0)
 * C transcription: work/ags250/DELTA.md 3.4 "ShakeScreen" (2.50 body)
 *
 * The 2.50 form is fully inlined: no shakesc_length/shakesc_delay fields in play, no
 * separate render_graphics() call - just 40 x (delay 50ms + blit + update).
 */
void ShakeScreen(int severe) {
    if (play.fast_forward) return;                /* play+0x14C */
    block old = *(block *)0x181c04;                      /* saved screen descriptor */
    severe *= *(int *)0x1728e8;                        /* multiply_up_coordinate */
    *(block *)0x181c04 = *(block*)0x1d20a0;              /* switch to the offscreen buffer */
    block buf = wnewblock(0, 0, scrnwid - 1, scrnhit - 1); /* 0x180c = wnewblock in the
                                      anchored symtab; args 3,4 not identified in the draft
                                      -> same as the 2.20 ShakeScreen */
    for (int hh = 0; hh < 40; hh++) {             /* cmp 0x27 = 39 -> 40 passes */
        delay(50);                                /* 0x129610 = delay (anchored symtab) */
        if ((hh & 1) == 0) wputblock(0, 0, buf, 0);    /* 0x1ef0 = wputblock(0,0,block,xray) */
        else               wputblock(0, severe, buf, 0);
        update_screen();                          /* call 0x1eca0 */
    }
    wputblock(0, 0, buf, 0);
    destroy_bitmap(buf);                          /* call 0x552ec */
    *(block *)0x181c04 = old;
}

/* ---- StartCutscene
 * 2.50 @ 0x34138 (19 insns, extent 0x34198)
 * C transcription: work/ags250/DELTA.md 3.4 "StartCutscene" (2.50 body)
 *
 * 2.50 has no skippable-cutscene half (no end_cutscene_music, no EndSkippingUntilCharStops).
 */
void StartCutscene(int skipwith) {
    if (play.in_cutscene)                       /* play+0x148 */
        quit("!StartCutscene: already in a cutscene");
    if ((skipwith < 1) || (skipwith > 5))
        quit("!StartCutscene: invalid argument, must be 1 to 5.");
    play.in_cutscene = skipwith;                /* play+0x148 */
}

/* ---- StopDialog
 * 2.50 @ 0x2b628 (10 insns, extent 0x2b6b0)
 * C transcription: work/ags220/DELTA.md 3.4.StopDialog (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x18f20 */
void StopDialog(void) {
  /* ADAPT (2.50): the 2.20 body read/wrote a char at play+0x464; 2.50 has
     play.stop_dialog_at_end as an int at play+0xC30 (DELTA 250 2). */
  if (play.stop_dialog_at_end == 0)
    quit("!StopDialog: not in a dialog script");
  play.stop_dialog_at_end = 2;            /* DIALOG_STOP */
}

/* ---- StrFormat
 * 2.50 @ 0x2e744 (41 insns, extent 0x2f744)
 * C transcription: work/ags220/DELTA.md 3.4.StrFormat (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x1ac58 */
void StrFormat(char *dest, char *fmt, ...) {
  char buf[0x190];
  va_list ap; va_start(ap, fmt);
  helper_0x94c04(buf, fmt, ap);           /* varargs formatter */
  va_end(ap);
  strncpy(dest, buf, 0xc8 /*200*/);       /* 0x963a4 */
  dest[0xc7 /*199*/] = 0;
}

/* ---- StringToInt
 * 2.50 @ 0x25248 (11 insns, extent 0x25264)
 * C transcription: work/ags220/DELTA.md 3.4.StringToInt (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x14cf4 */
int StringToInt(char *s) { return atoi(s); }    /* 0x950d8 */

/* ---- TintScreen
 * 2.50 @ 0x0d714 (94 insns, extent 0xd8f4)
 * C transcription: work/ags250/DELTA.md 3.4 "TintScreen" (2.50 body)
 *
 * The packing instructions after 0xd840 were not single-stepped; the 0-100 -> 0-255
 * scaling (25/10) is exact from the multiply/shift sequence.
 */
void TintScreen(int red, int green, int blue) {
    if ((red < 0) || (green < 0) || (blue < 0) ||
        (red > 100) || (green > 100) || (blue > 100))
        quit("!TintScreen: RGB values must be 0-100");
    if ((red == 0) && (green == 0) && (blue == 0)) {
        play.screen_tint = -1;                 /* play+0xCA8 = "no tint" */
    }
    else {
        /* each channel: (v * 25) / 10  ==  (v * 255) / 100, via the 0x66666667 magic */
        red = (red * 25) / 10;
        green = (green * 25) / 10;
        blue = (blue * 25) / 10;
        play.screen_tint = 0;                  /* UNRESOLVED: packed RGB written at 0xd840; the packing was not single-stepped (DELTA 250 U15) */
    }
}

/* ---- UnPauseGame
 * 2.50 @ 0x29d24 (7 insns, extent 0x29db8)
 * C transcription: work/ags220/DELTA.md 3.4.UnPauseGame (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x184f8 */
void UnPauseGame(void) { pause_count /*0xbff58*/--; }

/* ---- UpdatePalette
 * 2.50 @ 0x0cb50 (10 insns, extent 0xd1ec)
 * C transcription: work/ags220/DELTA.md 3.4.UpdatePalette (2.20 body)
 * NOTE: the transcription is of the 2.20 body; 2.50 changed the structs
 *       (GameState 0x468->0xD84, CharacterInfo 0x140->0x30C), so every
 *       field access must be re-derived from the 2.50 listing.
 */
/* 0x6bcc -- the transferred symbol list names this address setpal */
void UpdatePalette(void) {
  update_palette_range(palette /*0xc5714, = play+0x468*/, 0, 0xff, 0);   /* 0x4e980(pal,0,0xff,0) */
}

// ---------------------------------------------------------------------------
// 2. DISASSEMBLY-ONLY EXPORTS (70) - no C transcription exists
// ---------------------------------------------------------------------------

/* ---- CallRoomScript
 * 2.50 @ 0x2b584 (18 insns, extent 0x2b5c4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "6 CallRoomScript"
 * play offsets touched: 0x0124
 * quit string: '!CallRoomScript: not inside a script???'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int CallRoomScript(int p0) { return export_not_implemented("CallRoomScript", 0x2b584); }

/* ---- ChangeCursorGraphic
 * 2.50 @ 0x14084 (32 insns, extent 0x1411c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "9 ChangeCursorGraphic"
 * game offsets touched: 0x0000
 * quit string: '!ChangeCursorGraphic: invalid mouse cursor'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int ChangeCursorGraphic(int p0, int p1) { return export_not_implemented("ChangeCursorGraphic", 0x14084); }

/* ---- ChangeCursorHotspot
 * 2.50 @ 0x1411c (37 insns, extent 0x141a8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "10 ChangeCursorHotspot"
 * game offsets touched: 0x0000
 * quit string: '!ChangeCursorHotspot: invalid mouse cursor'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int ChangeCursorHotspot(int p0, int p1, int p2) { return export_not_implemented("ChangeCursorHotspot", 0x1411c); }

/* ---- DisplayAtY
 * 2.50 @ 0x224d4 (60 insns, extent 0x22584)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "20 DisplayAtY"
 * game offsets touched: 0x0058, 0x06CC
 * quit string: '!DisplayAtY: invalid Y co-ordinate supplied'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int DisplayAtY(int p0, int p1) { return export_not_implemented("DisplayAtY", 0x224d4); }

/* ---- DisplayMessageAtY
 * 2.50 @ 0x22b84 (94 insns, extent 0x22cfc)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "22 DisplayMessageAtY"
 * quit string: '!DisplayMessage: data column specified a character for local\nmessage; use the message editor to select the character for room\nmessages.\n'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int DisplayMessageAtY(int p0, int p1) { return export_not_implemented("DisplayMessageAtY", 0x22b84); }

/* ---- DisplaySpeechAt
 * 2.50 @ 0x22270 (42 insns, extent 0x2230c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "24 DisplaySpeechAt"
 * game offsets touched: 0x0F28
 * quit string: '!DisplaySpeechAt: invalid cahracetr name'
 * argc measured from the prologue: 5 (script args are 32-bit)
 */
int DisplaySpeechAt(int p0, int p1, int p2, int p3, int p4) { return export_not_implemented("DisplaySpeechAt", 0x22270); }

/* ---- FileIsEOF
 * 2.50 @ 0x29628 (51 insns, extent 0x296c4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "35 FileIsEOF"
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int FileIsEOF(int p0) { return export_not_implemented("FileIsEOF", 0x29628); }

/* ---- FileWriteRawLine
 * 2.50 @ 0x294f4 (32 insns, extent 0x29580)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "43 FileWriteRawLine"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int FileWriteRawLine(int p0, int p1) { return export_not_implemented("FileWriteRawLine", 0x294f4); }

/* ---- GetCharacterAt
 * 2.50 @ 0x26ea4 (23 insns, extent 0x26f20)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "48 GetCharacterAt"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int GetCharacterAt(int p0, int p1) { return export_not_implemented("GetCharacterAt", 0x26ea4); }

/* ---- GetGUIAt
 * 2.50 @ 0x261d8 (140 insns, extent 0x26394)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "53 GetGUIAt"
 * game offsets touched: 0x06F8
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int GetGUIAt(int p0, int p1) { return export_not_implemented("GetGUIAt", 0x261d8); }

/* ---- GetGUIObjectAt
 * 2.50 @ 0x26394 (79 insns, extent 0x264b8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "54 GetGUIObjectAt"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int GetGUIObjectAt(int p0, int p1) { return export_not_implemented("GetGUIObjectAt", 0x26394); }

/* ---- GetMIDIPosition
 * 2.50 @ 0x2811c (15 insns, extent 0x28150)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "60 GetMIDIPosition"
 * play offsets touched: 0x014C
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int GetMIDIPosition(void) { return export_not_implemented("GetMIDIPosition", 0x2811c); }

/* ---- GetMP3PosMillis
 * 2.50 @ 0x280a8 (28 insns, extent 0x28100)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "61 GetMP3PosMillis"
 * play offsets touched: 0x014C
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int GetMP3PosMillis(void) { return export_not_implemented("GetMP3PosMillis", 0x280a8); }

/* ---- GetObjectGraphic
 * 2.50 @ 0x2445c (22 insns, extent 0x244cc)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "63 GetObjectGraphic"
 * quit string: '!GetObjectGraphic: invalid object specified'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int GetObjectGraphic(int p0) { return export_not_implemented("GetObjectGraphic", 0x2445c); }

/* ---- GetTextBoxText
 * 2.50 @ 0x29db8 (88 insns, extent 0x29f6c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "69 GetTextBoxText"
 * game offsets touched: 0x06F8
 * quit string: '!String argument was null: make sure you pass a string, not an int, as a buffer'
 * quit string: '!GetTextBoxText: invalid GUI number'
 * quit string: '!GetTextBoxText: invalid object number'
 * quit string: '!GetTextBoxText: specified control is not a text box'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int GetTextBoxText(int p0, int p1, int p2) { return export_not_implemented("GetTextBoxText", 0x29db8); }

/* ---- IsGUIOn
 * 2.50 @ 0x264b8 (27 insns, extent 0x26510)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "83 IsGUIOn"
 * game offsets touched: 0x06F8
 * quit string: '!IsGUIOn: invalid GUI number specified'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int IsGUIOn(int p0) { return export_not_implemented("IsGUIOn", 0x264b8); }

/* ---- IsInterfaceEnabled
 * 2.50 @ 0x2b1ac (9 insns, extent 0x2b230)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "84 IsInterfaceEnabled"
 * play offsets touched: 0x0008
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int IsInterfaceEnabled(void) { return export_not_implemented("IsInterfaceEnabled", 0x2b1ac); }

/* ---- IsKeyPressed
 * 2.50 @ 0x14de0 (161 insns, extent 0x15108)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "85 IsKeyPressed"
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int IsKeyPressed(int p0) { return export_not_implemented("IsKeyPressed", 0x14de0); }

/* ---- IsMusicVoxAvailable
 * 2.50 @ 0x20d64 (7 insns, extent 0x21d64)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "87 IsMusicVoxAvailable"
 * play offsets touched: 0x0CA0
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int IsMusicVoxAvailable(void) { return export_not_implemented("IsMusicVoxAvailable", 0x20d64); }

/* ---- IsObjectMoving
 * 2.50 @ 0x271dc (24 insns, extent 0x273cc)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "89 IsObjectMoving"
 * quit string: '!IsObjectMoving: invalid object number'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int IsObjectMoving(int p0) { return export_not_implemented("IsObjectMoving", 0x271dc); }

/* ---- IsVoxAvailable
 * 2.50 @ 0x20d48 (10 insns, extent 0x20d64)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "93 IsVoxAvailable"
 * play offsets touched: 0x0C28
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int IsVoxAvailable(void) { return export_not_implemented("IsVoxAvailable", 0x20d48); }

/* ---- ListBoxClear
 * 2.50 @ 0x2a1fc (17 insns, extent 0x2a258)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "95 ListBoxClear"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int ListBoxClear(int p0, int p1) { return export_not_implemented("ListBoxClear", 0x2a1fc); }

/* ---- ListBoxDirList
 * 2.50 @ 0x2a824 (43 insns, extent 0x2a940)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "96 ListBoxDirList"
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int ListBoxDirList(int p0, int p1, int p2) { return export_not_implemented("ListBoxDirList", 0x2a824); }

/* ---- ListBoxGetItemText
 * 2.50 @ 0x2a34c (38 insns, extent 0x2a3c4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "97 ListBoxGetItemText"
 * quit string: '!String argument was null: make sure you pass a string, not an int, as a buffer'
 * quit string: '!ListBoxGetItemText: invalid item specified'
 * argc measured from the prologue: 4 (script args are 32-bit)
 */
int ListBoxGetItemText(int p0, int p1, int p2, int p3) { return export_not_implemented("ListBoxGetItemText", 0x2a34c); }

/* ---- ListBoxGetNumItems
 * 2.50 @ 0x2a2f4 (17 insns, extent 0x2a34c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "98 ListBoxGetNumItems"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int ListBoxGetNumItems(int p0, int p1) { return export_not_implemented("ListBoxGetNumItems", 0x2a2f4); }

/* ---- ListBoxGetSelected
 * 2.50 @ 0x2a298 (28 insns, extent 0x2a2f4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "99 ListBoxGetSelected"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int ListBoxGetSelected(int p0, int p1) { return export_not_implemented("ListBoxGetSelected", 0x2a298); }

/* ---- ListBoxSaveGameList
 * 2.50 @ 0x2a4b0 (208 insns, extent 0x2a824)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "100 ListBoxSaveGameList"
 * play offsets touched: 0x0000
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int ListBoxSaveGameList(int p0, int p1) { return export_not_implemented("ListBoxSaveGameList", 0x2a4b0); }

/* ---- ListBoxSetSelected
 * 2.50 @ 0x2a3c4 (16 insns, extent 0x2a434)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "101 ListBoxSetSelected"
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int ListBoxSetSelected(int p0, int p1, int p2) { return export_not_implemented("ListBoxSetSelected", 0x2a3c4); }

/* ---- ListBoxSetTopItem
 * 2.50 @ 0x2a434 (33 insns, extent 0x2a4b0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "102 ListBoxSetTopItem"
 * quit string: '!ListBoxSetTopItem: tried to set top to beyond top or bottom of list'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int ListBoxSetTopItem(int p0, int p1, int p2) { return export_not_implemented("ListBoxSetTopItem", 0x2a434); }

/* ---- MoveCharacterPath
 * 2.50 @ 0x2c4e8 (118 insns, extent 0x2c660)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "108 MoveCharacterPath"
 * game offsets touched: 0x0F28
 * quit string: '!MoveCharacterPath: invalid character specified'
 * quit string: '!MoveCharacterPath: specified character not in current room'
 * quit string: '!MoveCharacterPath: move is too complex, cannot add any further paths'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int MoveCharacterPath(int p0, int p1, int p2) { return export_not_implemented("MoveCharacterPath", 0x2c4e8); }

/* ---- PlaySpeech
 * 2.50 @ 0x20cb0 (7 insns, extent 0x20cf8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "127 PlaySpeech"
 * quit string: 'PlaySpeech not yet implemented'
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int PlaySpeech(void) { return export_not_implemented("PlaySpeech", 0x20cb0); }

/* ---- PlayVideo
 * 2.50 @ 0x25b18 (7 insns, extent 0x25c90)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "128 PlayVideo"
 * play offsets touched: 0x014C
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int PlayVideo(void) { return export_not_implemented("PlayVideo", 0x25b18); }

/* ---- RawClearScreen
 * 2.50 @ 0x22e4c (21 insns, extent 0x22e94)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "132 RawClearScreen"
 * play offsets touched: 0x0150, 0x0D38
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int RawClearScreen(int p0) { return export_not_implemented("RawClearScreen", 0x22e4c); }

/* ---- RawDrawImage
 * 2.50 @ 0x23124 (47 insns, extent 0x231d0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "133 RawDrawImage"
 * play offsets touched: 0x0150, 0x0D38
 * quit string: '!RawDrawImage: invalid sprite slot number specified'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int RawDrawImage(int p0, int p1, int p2) { return export_not_implemented("RawDrawImage", 0x23124); }

/* ---- RawDrawLine
 * 2.50 @ 0x231d0 (58 insns, extent 0x2329c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "134 RawDrawLine"
 * play offsets touched: 0x0150, 0x0D34, 0x0D38
 * argc measured from the prologue: 4 (script args are 32-bit)
 */
int RawDrawLine(int p0, int p1, int p2, int p3) { return export_not_implemented("RawDrawLine", 0x231d0); }

/* ---- RawDrawTriangle
 * 2.50 @ 0x2329c (45 insns, extent 0x23340)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "135 RawDrawTriangle"
 * play offsets touched: 0x0150, 0x0D34, 0x0D38
 * argc measured from the prologue: 6 (script args are 32-bit)
 */
int RawDrawTriangle(int p0, int p1, int p2, int p3, int p4, int p5) { return export_not_implemented("RawDrawTriangle", 0x2329c); }

/* ---- RawPrint
 * 2.50 @ 0x22eac (49 insns, extent 0x22f94)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "136 RawPrint"
 * play offsets touched: 0x0150, 0x0C90, 0x0D34, 0x0D38
 * argc measured from the prologue: 4 (script args are 32-bit)
 */
int RawPrint(int p0, int p1, int p2, int p3) { return export_not_implemented("RawPrint", 0x22eac); }

/* ---- RawPrintMessageWrapped
 * 2.50 @ 0x22f94 (89 insns, extent 0x23124)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "137 RawPrintMessageWrapped"
 * play offsets touched: 0x0150, 0x0D34, 0x0D38
 * quit string: '!RawPrintMessageWrapped: message too long'
 * argc measured from the prologue: 5 (script args are 32-bit)
 */
int RawPrintMessageWrapped(int p0, int p1, int p2, int p3, int p4) { return export_not_implemented("RawPrintMessageWrapped", 0x22f94); }

/* ---- RawRestoreScreen
 * 2.50 @ 0x22de4 (33 insns, extent 0x22e4c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "138 RawRestoreScreen"
 * play offsets touched: 0x0150
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int RawRestoreScreen(void) { return export_not_implemented("RawRestoreScreen", 0x22de4); }

/* ---- RawSaveScreen
 * 2.50 @ 0x22d10 (43 insns, extent 0x22de4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "139 RawSaveScreen"
 * play offsets touched: 0x0150
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int RawSaveScreen(void) { return export_not_implemented("RawSaveScreen", 0x22d10); }

/* ---- RawSetColor
 * 2.50 @ 0x22e94 (10 insns, extent 0x22eac)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "140 RawSetColor"
 * play offsets touched: 0x0D34
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int RawSetColor(int p0) { return export_not_implemented("RawSetColor", 0x22e94); }

/* ---- RunCharacterInteraction
 * 2.50 @ 0x26f20 (75 insns, extent 0x270a0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "151 RunCharacterInteraction"
 * play offsets touched: 0x00E0
 * game offsets touched: 0x0000
 * quit string: '!RunCharacterInteraction: invalid character'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int RunCharacterInteraction(int p0, int p1) { return export_not_implemented("RunCharacterInteraction", 0x26f20); }

/* ---- RunHotspotInteraction
 * 2.50 @ 0x27548 (105 insns, extent 0x276c0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "153 RunHotspotInteraction"
 * play offsets touched: 0x00E0
 * game offsets touched: 0x003C, 0x06CC
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int RunHotspotInteraction(int p0, int p1) { return export_not_implemented("RunHotspotInteraction", 0x27548); }

/* ---- RunInventoryInteraction
 * 2.50 @ 0x15108 (86 insns, extent 0x16108)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "154 RunInventoryInteraction"
 * play offsets touched: 0x00E0
 * game offsets touched: 0x0000, 0x06D4
 * quit string: '!RunInventoryInteraction: invalid inventory number'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int RunInventoryInteraction(int p0, int p1) { return export_not_implemented("RunInventoryInteraction", 0x15108); }

/* ---- RunObjectInteraction
 * 2.50 @ 0x2685c (93 insns, extent 0x26ea4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "155 RunObjectInteraction"
 * play offsets touched: 0x00E0
 * quit string: '!RunObjectInteraction: invalid object number for current room'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int RunObjectInteraction(int p0, int p1) { return export_not_implemented("RunObjectInteraction", 0x2685c); }

/* ---- SeekMIDIPosition
 * 2.50 @ 0x28100 (10 insns, extent 0x2811c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "161 SeekMIDIPosition"
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int SeekMIDIPosition(int p0) { return export_not_implemented("SeekMIDIPosition", 0x28100); }

/* ---- SeekMP3PosMillis
 * 2.50 @ 0x28068 (21 insns, extent 0x280a8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "163 SeekMP3PosMillis"
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int SeekMP3PosMillis(int p0) { return export_not_implemented("SeekMP3PosMillis", 0x28068); }

/* ---- SetAreaLightLevel
 * 2.50 @ 0x0f8b4 (25 insns, extent 0xfac8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "165 SetAreaLightLevel"
 * quit string: '!SetAreaLightLevel: invalid welkable area'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetAreaLightLevel(int p0, int p1) { return export_not_implemented("SetAreaLightLevel", 0x0f8b4); }

/* ---- SetCharacterBaseline
 * 2.50 @ 0x23998 (25 insns, extent 0x23a58)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "168 SetCharacterBaseline"
 * game offsets touched: 0x0F28
 * quit string: '!SetCharacterBaseline: invalid object number specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetCharacterBaseline(int p0, int p1) { return export_not_implemented("SetCharacterBaseline", 0x23998); }

/* ---- SetCharacterIgnoreLight
 * 2.50 @ 0x28a60 (63 insns, extent 0x28b80)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "171 SetCharacterIgnoreLight"
 * game offsets touched: 0x0F28
 * quit string: '!SetCharacterIgnoreLight: Invalid character specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetCharacterIgnoreLight(int p0, int p1) { return export_not_implemented("SetCharacterIgnoreLight", 0x28a60); }

/* ---- SetCharacterIgnoreWalkbehinds
 * 2.50 @ 0x2cea8 (63 insns, extent 0x2cf98)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "172 SetCharacterIgnoreWalkbehinds"
 * game offsets touched: 0x0F28
 * quit string: '!SetCharacterIgnoreWalkbehinds: Invalid character specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetCharacterIgnoreWalkbehinds(int p0, int p1) { return export_not_implemented("SetCharacterIgnoreWalkbehinds", 0x2cea8); }

/* ---- SetFrameSound
 * 2.50 @ 0x16ad4 (90 insns, extent 0x17ad4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "180 SetFrameSound"
 * game offsets touched: 0x06C4
 * quit string: '!SetFrameSound: invalid view number'
 * quit string: '!SetFrameSound: invalid loop number'
 * quit string: '!SetFrameSound: invlaid frame number'
 * argc measured from the prologue: 4 (script args are 32-bit)
 */
int SetFrameSound(int p0, int p1, int p2, int p3) { return export_not_implemented("SetFrameSound", 0x16ad4); }

/* ---- SetGUIBackgroundPic
 * 2.50 @ 0x2aec8 (28 insns, extent 0x2afbc)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "183 SetGUIBackgroundPic"
 * game offsets touched: 0x06F8
 * quit string: '!SetGUIBackgroundPic: invalid GUI number'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetGUIBackgroundPic(int p0, int p1) { return export_not_implemented("SetGUIBackgroundPic", 0x2aec8); }

/* ---- SetLabelFont
 * 2.50 @ 0x2ab30 (89 insns, extent 0x2acac)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "187 SetLabelFont"
 * game offsets touched: 0x06E0, 0x06F8
 * quit string: '!SetLabelFont: invalid font number.'
 * quit string: '!SetLabelFont: invalid GUI number'
 * quit string: '!SetLabelFont: invalid object number'
 * quit string: '!SetLabelFont: specified control is not a label'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int SetLabelFont(int p0, int p1, int p2) { return export_not_implemented("SetLabelFont", 0x2ab30); }

/* ---- SetMouseBounds
 * 2.50 @ 0x0fbe4 (94 insns, extent 0x10be4)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "189 SetMouseBounds"
 * play offsets touched: 0x015A, 0x015C, 0x015E, 0x0160
 * quit string: '!SetMouseBounds: invalid co-ordinates, must be within (0,0) - (320,200)'
 * argc measured from the prologue: 4 (script args are 32-bit)
 */
int SetMouseBounds(int p0, int p1, int p2, int p3) { return export_not_implemented("SetMouseBounds", 0x0fbe4); }

/* ---- SetNextCursorMode
 * 2.50 @ 0x14260 (13 insns, extent 0x14280)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "194 SetNextCursorMode"
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int SetNextCursorMode(void) { return export_not_implemented("SetNextCursorMode", 0x14260); }

/* ---- SetObjectBaseline
 * 2.50 @ 0x23924 (21 insns, extent 0x23998)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "196 SetObjectBaseline"
 * quit string: '!SetObjectBaseline: invalid object number specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetObjectBaseline(int p0, int p1) { return export_not_implemented("SetObjectBaseline", 0x23924); }

/* ---- SetObjectClickable
 * 2.50 @ 0x2cf98 (52 insns, extent 0x2d068)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "197 SetObjectClickable"
 * quit string: '!SetObjectClickable: Invalid object specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetObjectClickable(int p0, int p1) { return export_not_implemented("SetObjectClickable", 0x2cf98); }

/* ---- SetObjectIgnoreWalkbehinds
 * 2.50 @ 0x2d068 (52 insns, extent 0x2d130)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "200 SetObjectIgnoreWalkbehinds"
 * quit string: '!SetObjectIgnoreWalkbehinds: Invalid object specified'
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int SetObjectIgnoreWalkbehinds(int p0, int p1) { return export_not_implemented("SetObjectIgnoreWalkbehinds", 0x2d068); }

/* ---- SetRestartPoint
 * 2.50 @ 0x2b53c (8 insns, extent 0x2b584)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "205 SetRestartPoint"
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int SetRestartPoint(void) { return export_not_implemented("SetRestartPoint", 0x2b53c); }

/* ---- SetTextBoxText
 * 2.50 @ 0x29f6c (94 insns, extent 0x2a1fc)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "214 SetTextBoxText"
 * game offsets touched: 0x06F8
 * quit string: '!SetTextBoxText: text too long'
 * quit string: '!SetTextBoxText: invalid GUI number'
 * quit string: '!SetTextBoxText: invalid object number'
 * quit string: '!SetTextBoxText: specified control is not a text box'
 * argc measured from the prologue: 3 (script args are 32-bit)
 */
int SetTextBoxText(int p0, int p1, int p2) { return export_not_implemented("SetTextBoxText", 0x29f6c); }

/* ---- StopAmbientSound
 * 2.50 @ 0x0c61c (31 insns, extent 0xc710)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "222 StopAmbientSound"
 * quit string: '!StopAmbientSound: invalid channel'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int StopAmbientSound(int p0) { return export_not_implemented("StopAmbientSound", 0x0c61c); }

/* ---- StopMusic
 * 2.50 @ 0x27edc (42 insns, extent 0x27fa0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "225 StopMusic"
 * play offsets touched: 0x061C
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int StopMusic(void) { return export_not_implemented("StopMusic", 0x27edc); }

/* ---- StrCaseComp
 * 2.50 @ 0x129070 (1 insns, extent 0x12a070)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "227 StrCaseComp"
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int StrCaseComp(void) { return export_not_implemented("StrCaseComp", 0x129070); }

/* ---- StrGetCharAt
 * 2.50 @ 0x25264 (22 insns, extent 0x252c0)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "231 StrGetCharAt"
 * argc measured from the prologue: 2 (script args are 32-bit)
 */
int StrGetCharAt(int p0, int p1) { return export_not_implemented("StrGetCharAt", 0x25264); }

/* ---- StrToLowerCase
 * 2.50 @ 0x2e6dc (17 insns, extent 0x2e710)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "234 StrToLowerCase"
 * quit string: '!String argument was null: make sure you pass a string, not an int, as a buffer'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int StrToLowerCase(int p0) { return export_not_implemented("StrToLowerCase", 0x2e6dc); }

/* ---- StrToUpperCase
 * 2.50 @ 0x2e710 (17 insns, extent 0x2e744)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "235 StrToUpperCase"
 * quit string: '!String argument was null: make sure you pass a string, not an int, as a buffer'
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int StrToUpperCase(int p0) { return export_not_implemented("StrToUpperCase", 0x2e710); }

/* ---- UpdateInventory
 * 2.50 @ 0x199e0 (27 insns, extent 0x19dc8)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "238 UpdateInventory"
 * play offsets touched: 0x0000, 0x00EC
 * game offsets touched: 0x06D4
 * argc measured from the prologue: 0 (script args are 32-bit)
 */
int UpdateInventory(void) { return export_not_implemented("UpdateInventory", 0x199e0); }

/* ---- WaitKey
 * 2.50 @ 0x251d0 (17 insns, extent 0x2520c)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "241 WaitKey"
 * play offsets touched: 0x0158, 0x0C98
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int WaitKey(int p0) { return export_not_implemented("WaitKey", 0x251d0); }

/* ---- WaitMouseKey
 * 2.50 @ 0x2520c (17 insns, extent 0x25248)  DISASSEMBLY-ONLY
 * Listing: work/ags250/new_exports_disasm.txt entry "242 WaitMouseKey"
 * play offsets touched: 0x0158, 0x0C98
 * argc measured from the prologue: 1 (script args are 32-bit)
 */
int WaitMouseKey(int p0) { return export_not_implemented("WaitMouseKey", 0x2520c); }


// <<< AGS 2.50 EXPORT DELTA BLOCK end

void setup_script_exports() {
  scAdd_External_Symbol("AddInventory",(void *)add_inventory);
  scAdd_External_Symbol("AnimateCharacter",(void *)AnimateCharacter);
  scAdd_External_Symbol("AnimateObject",(void *)AnimateObject);
  scAdd_External_Symbol("AreCharactersColliding",(void *)AreCharactersColliding);
  scAdd_External_Symbol("AreCharObjColliding",(void *)AreCharObjColliding);
  scAdd_External_Symbol("AreObjectsColliding",(void *)AreObjectsColliding);
  scAdd_External_Symbol("CallRoomScript",(void *)CallRoomScript);
  scAdd_External_Symbol("CDAudio",(void *)cd_player_control);
  scAdd_External_Symbol("ChangeCharacterView",(void *)ChangeCharacterView);
  scAdd_External_Symbol("ChangeCursorGraphic",(void *)ChangeCursorGraphic);
  scAdd_External_Symbol("ChangeCursorHotspot",(void *)ChangeCursorHotspot);
  scAdd_External_Symbol("CreateGraphicOverlay",(void *)CreateGraphicOverlay);
  scAdd_External_Symbol("CreateTextOverlay",(void *)CreateTextOverlay);
  scAdd_External_Symbol("CyclePalette",(void *)CyclePalette);
  scAdd_External_Symbol("Debug",(void *)script_debug);
  scAdd_External_Symbol("DisableCursorMode",(void *)disable_cursor_mode);
  scAdd_External_Symbol("DisableHotspot",(void *)DisableHotspot);
  scAdd_External_Symbol("DisableInterface",(void *)DisableInterface);
  scAdd_External_Symbol("Display",(void *)Display);
  scAdd_External_Symbol("DisplayAt",(void *)DisplayAt);
  scAdd_External_Symbol("DisplayAtY",(void *)DisplayAtY);
  scAdd_External_Symbol("DisplayMessage",(void *)DisplayMessage);
  scAdd_External_Symbol("DisplayMessageAtY",(void *)DisplayMessageAtY);
  scAdd_External_Symbol("DisplaySpeech",(void *)__sc_displayspeech);
  scAdd_External_Symbol("DisplaySpeechAt",(void *)DisplaySpeechAt);
  scAdd_External_Symbol("DisplaySpeechBackground",(void *)DisplaySpeechBackground);
  scAdd_External_Symbol("EnableCursorMode",(void *)enable_cursor_mode);
  scAdd_External_Symbol("EnableHotspot",(void *)EnableHotspot);
  scAdd_External_Symbol("EnableInterface",(void *)EnableInterface);
  scAdd_External_Symbol("EndCutscene",(void *)EndCutscene);
  scAdd_External_Symbol("FaceCharacter",(void *)FaceCharacter);
  scAdd_External_Symbol("FaceLocation",(void *)FaceLocation);
  scAdd_External_Symbol("FadeIn",(void *)FadeIn);
  scAdd_External_Symbol("FadeOut",(void *)FadeOut);
  scAdd_External_Symbol("FileClose",(void *)FileClose);
  scAdd_External_Symbol("FileIsEOF",(void *)FileIsEOF);
  scAdd_External_Symbol("FileOpen",(void *)FileOpen);
  scAdd_External_Symbol("FileRead",(void *)FileRead);
  scAdd_External_Symbol("FileReadInt",(void *)FileReadInt);
  scAdd_External_Symbol("FileReadRawChar",(void *)FileReadRawChar);
  scAdd_External_Symbol("FileReadRawInt",(void *)FileReadRawInt);
  scAdd_External_Symbol("FileWrite",(void *)FileWrite);
  scAdd_External_Symbol("FileWriteInt",(void *)FileWriteInt);
  scAdd_External_Symbol("FileWriteRawLine",(void *)FileWriteRawLine);
  scAdd_External_Symbol("FlipScreen",(void *)FlipScreen);
  scAdd_External_Symbol("FollowCharacter",(void *)FollowCharacter);
  scAdd_External_Symbol("FollowCharacterEx",(void *)FollowCharacterEx);
  scAdd_External_Symbol("GetBackgroundFrame",(void *)GetBackgroundFrame);
  scAdd_External_Symbol("GetCharacterAt",(void *)GetCharacterAt);
  scAdd_External_Symbol("GetCurrentMusic",(void *)GetCurrentMusic);
  scAdd_External_Symbol("GetCursorMode",(void *)GetCursorMode);
  scAdd_External_Symbol("GetGameSpeed",(void *)GetGameSpeed);
  scAdd_External_Symbol("GetGlobalInt",(void *)GetGlobalInt);
  scAdd_External_Symbol("GetGUIAt",(void *)GetGUIAt);
  scAdd_External_Symbol("GetGUIObjectAt",(void *)GetGUIObjectAt);
  scAdd_External_Symbol("GetHotspotAt",(void *)GetHotspotAt);
  scAdd_External_Symbol("GetInvName",(void *)GetInvName);
  scAdd_External_Symbol("GetLocationName",(void *)GetLocationName);
  scAdd_External_Symbol("GetLocationType",(void *)GetLocationType);
  scAdd_External_Symbol("GetMessageText",(void *)GetMessageText);
  scAdd_External_Symbol("GetMIDIPosition",(void *)GetMIDIPosition);
  scAdd_External_Symbol("GetMP3PosMillis",(void *)GetMP3PosMillis);
  scAdd_External_Symbol("GetObjectAt",(void *)GetObjectAt);
  scAdd_External_Symbol("GetObjectGraphic",(void *)GetObjectGraphic);
  scAdd_External_Symbol("GetObjectX",(void *)GetObjectX);
  scAdd_External_Symbol("GetObjectY",(void *)GetObjectY);
  scAdd_External_Symbol("GetPlayerCharacter",(void *)GetPlayerCharacter);
  scAdd_External_Symbol("GetSaveSlotDescription",(void *)GetSaveSlotDescription);
  scAdd_External_Symbol("GetSliderValue",(void *)GetSliderValue);
  scAdd_External_Symbol("GetTextBoxText",(void *)GetTextBoxText);
  scAdd_External_Symbol("GetTime",(void *)GetTime);
  scAdd_External_Symbol("GetTranslation",(void *)GetTranslation);
  scAdd_External_Symbol("GetTranslationName",(void *)GetTranslationName);
  scAdd_External_Symbol("GetViewportX",(void *)GetViewportX);
  scAdd_External_Symbol("GetViewportY",(void *)GetViewportY);
  scAdd_External_Symbol("GetWalkableAreaAt",(void *)GetWalkableAreaAt);
  scAdd_External_Symbol("GiveScore",(void *)GiveScore);
  scAdd_External_Symbol("InputBox",(void *)InputBox);
  scAdd_External_Symbol("InterfaceOff",(void *)InterfaceOff);
  scAdd_External_Symbol("InterfaceOn",(void *)InterfaceOn);
  scAdd_External_Symbol("InventoryScreen",(void *)sc_invscreen);
  scAdd_External_Symbol("IsButtonDown",(void *)IsButtonDown);
  scAdd_External_Symbol("IsGamePaused",(void *)IsGamePaused);
  scAdd_External_Symbol("IsGUIOn",(void *)IsGUIOn);
  scAdd_External_Symbol("IsInterfaceEnabled",(void *)IsInterfaceEnabled);
  scAdd_External_Symbol("IsKeyPressed",(void *)IsKeyPressed);
  scAdd_External_Symbol("IsMusicPlaying",(void *)IsMusicPlaying);
  scAdd_External_Symbol("IsMusicVoxAvailable",(void *)IsMusicVoxAvailable);
  scAdd_External_Symbol("IsObjectAnimating",(void *)IsObjectAnimating);
  scAdd_External_Symbol("IsObjectMoving",(void *)IsObjectMoving);
  scAdd_External_Symbol("IsSoundPlaying",(void *)IsSoundPlaying);
  scAdd_External_Symbol("IsTimerExpired",(void *)IsTimerExpired);
  scAdd_External_Symbol("IsTranslationAvailable",(void *)IsTranslationAvailable);
  scAdd_External_Symbol("IsVoxAvailable",(void *)IsVoxAvailable);
  scAdd_External_Symbol("ListBoxAdd",(void *)ListBoxAdd);
  scAdd_External_Symbol("ListBoxClear",(void *)ListBoxClear);
  scAdd_External_Symbol("ListBoxDirList",(void *)ListBoxDirList);
  scAdd_External_Symbol("ListBoxGetItemText",(void *)ListBoxGetItemText);
  scAdd_External_Symbol("ListBoxGetNumItems",(void *)ListBoxGetNumItems);
  scAdd_External_Symbol("ListBoxGetSelected",(void *)ListBoxGetSelected);
  scAdd_External_Symbol("ListBoxSaveGameList",(void *)ListBoxSaveGameList);
  scAdd_External_Symbol("ListBoxSetSelected",(void *)ListBoxSetSelected);
  scAdd_External_Symbol("ListBoxSetTopItem",(void *)ListBoxSetTopItem);
  scAdd_External_Symbol("LoseInventory",(void *)LoseInventory);
  scAdd_External_Symbol("MergeObject",(void *)MergeObject);
  scAdd_External_Symbol("MoveCharacter",(void *)MoveCharacter);
  scAdd_External_Symbol("MoveCharacterBlocking",(void *)MoveCharacterBlocking);
  scAdd_External_Symbol("MoveCharacterDirect",(void *)MoveCharacterDirect);
  scAdd_External_Symbol("MoveCharacterPath",(void *)MoveCharacterPath);
  scAdd_External_Symbol("MoveCharacterStraight",(void *)MoveCharacterStraight);
  scAdd_External_Symbol("MoveCharacterToHotspot",(void *)MoveCharacterToHotspot);
  scAdd_External_Symbol("MoveCharacterToObject",(void *)MoveCharacterToObject);
  scAdd_External_Symbol("MoveObject",(void *)MoveObject);
  scAdd_External_Symbol("MoveObjectDirect",(void *)MoveObjectDirect);
  scAdd_External_Symbol("MoveOverlay",(void *)MoveOverlay);
  scAdd_External_Symbol("MoveToWalkableArea",(void *)MoveToWalkableArea);
  scAdd_External_Symbol("NewRoom",(void *)NewRoom);
  scAdd_External_Symbol("NewRoomEx",(void *)NewRoomEx);
  scAdd_External_Symbol("ObjectOff",(void *)ObjectOff);
  scAdd_External_Symbol("ObjectOn",(void *)ObjectOn);
  scAdd_External_Symbol("ParseText",(void *)ParseText);
  scAdd_External_Symbol("PauseGame",(void *)PauseGame);
  scAdd_External_Symbol("PlayAmbientSound",(void *)PlayAmbientSound);
  scAdd_External_Symbol("PlayFlic",(void *)play_flc_file);
  scAdd_External_Symbol("PlayMP3File",(void *)PlayMP3File);
  scAdd_External_Symbol("PlayMusic",(void *)newmusic);
  scAdd_External_Symbol("PlaySound",(void *)play_audio_clip_by_index);
  scAdd_External_Symbol("PlaySpeech",(void *)PlaySpeech);
  scAdd_External_Symbol("PlayVideo",(void *)PlayVideo);
  scAdd_External_Symbol("ProcessClick",(void *)ProcessClick);
  scAdd_External_Symbol("QuitGame",(void *)QuitGame);
  scAdd_External_Symbol("Random",(void *)__Rand);
  scAdd_External_Symbol("RawClearScreen",(void *)RawClearScreen);
  scAdd_External_Symbol("RawDrawImage",(void *)RawDrawImage);
  scAdd_External_Symbol("RawDrawLine",(void *)RawDrawLine);
  scAdd_External_Symbol("RawDrawTriangle",(void *)RawDrawTriangle);
  scAdd_External_Symbol("RawPrint",(void *)RawPrint);
  scAdd_External_Symbol("RawPrintMessageWrapped",(void *)RawPrintMessageWrapped);
  scAdd_External_Symbol("RawRestoreScreen",(void *)RawRestoreScreen);
  scAdd_External_Symbol("RawSaveScreen",(void *)RawSaveScreen);
  scAdd_External_Symbol("RawSetColor",(void *)RawSetColor);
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
  scAdd_External_Symbol("RunCharacterInteraction",(void *)RunCharacterInteraction);
  scAdd_External_Symbol("RunDialog",(void *)RunDialog);
  scAdd_External_Symbol("RunHotspotInteraction",(void *)RunHotspotInteraction);
  scAdd_External_Symbol("RunInventoryInteraction",(void *)RunInventoryInteraction);
  scAdd_External_Symbol("RunObjectInteraction",(void *)RunObjectInteraction);
  scAdd_External_Symbol("Said",(void *)Said);
  scAdd_External_Symbol("SaidUnknownWord",(void *)SaidUnknownWord);
  scAdd_External_Symbol("SaveGameDialog",(void *)save_game_dialog);
  scAdd_External_Symbol("SaveGameSlot",(void *)SaveGameSlot);
  scAdd_External_Symbol("SaveScreenShot",(void *)SaveScreenShot);
  scAdd_External_Symbol("SeekMIDIPosition",(void *)SeekMIDIPosition);
  scAdd_External_Symbol("SeekMODPattern",(void *)SeekMODPattern);
  scAdd_External_Symbol("SeekMP3PosMillis",(void *)SeekMP3PosMillis);
  scAdd_External_Symbol("SetActiveInventory",(void *)SetActiveInventory);
  scAdd_External_Symbol("SetAreaLightLevel",(void *)SetAreaLightLevel);
  scAdd_External_Symbol("SetBackgroundFrame",(void *)SetBackgroundFrame);
  scAdd_External_Symbol("SetButtonPic",(void *)SetButtonPic);
  scAdd_External_Symbol("SetCharacterBaseline",(void *)SetCharacterBaseline);
  scAdd_External_Symbol("SetCharacterClickable",(void *)SetCharacterClickable);
  scAdd_External_Symbol("SetCharacterIdle",(void *)SetCharacterIdle);
  scAdd_External_Symbol("SetCharacterIgnoreLight",(void *)SetCharacterIgnoreLight);
  scAdd_External_Symbol("SetCharacterIgnoreWalkbehinds",(void *)SetCharacterIgnoreWalkbehinds);
  scAdd_External_Symbol("SetCharacterProperty",(void *)SetCharacterProperty);
  scAdd_External_Symbol("SetCharacterSpeed",(void *)SetCharacterSpeed);
  scAdd_External_Symbol("SetCharacterTransparency",(void *)SetCharacterTransparency);
  scAdd_External_Symbol("SetCharacterView",(void *)SetCharacterView);
  scAdd_External_Symbol("SetCursorMode",(void *)set_cursor_mode);
  scAdd_External_Symbol("SetDefaultCursor",(void *)set_default_cursor);
  scAdd_External_Symbol("SetDialogOption",(void *)SetDialogOption);
  scAdd_External_Symbol("SetFrameSound",(void *)SetFrameSound);
  scAdd_External_Symbol("SetGameSpeed",(void *)SetGameSpeed);
  scAdd_External_Symbol("SetGlobalInt",(void *)SetGlobalInt);
  scAdd_External_Symbol("SetGUIBackgroundPic",(void *)SetGUIBackgroundPic);
  scAdd_External_Symbol("SetGUIPosition",(void *)SetGUIPosition);
  scAdd_External_Symbol("SetInvItemPic",(void *)SetInvItemPic);
  scAdd_External_Symbol("SetInvDimensions",(void *)SetInvDimensions);
  scAdd_External_Symbol("SetLabelFont",(void *)SetLabelFont);
  scAdd_External_Symbol("SetLabelText",(void *)SetLabelText);
  scAdd_External_Symbol("SetMouseBounds",(void *)SetMouseBounds);
  scAdd_External_Symbol("SetMouseCursor",(void *)set_mouse_cursor);
  scAdd_External_Symbol("SetMusicMasterVolume",(void *)SetMusicMasterVolume);
  scAdd_External_Symbol("SetMusicRepeat",(void *)SetMusicRepeat);
  scAdd_External_Symbol("SetMusicVolume",(void *)SetMusicVolume);
  scAdd_External_Symbol("SetNextCursorMode",(void *)SetNextCursorMode);
  scAdd_External_Symbol("SetNormalFont",(void *)SetNormalFont);
  scAdd_External_Symbol("SetObjectBaseline",(void *)SetObjectBaseline);
  scAdd_External_Symbol("SetObjectClickable",(void *)SetObjectClickable);
  scAdd_External_Symbol("SetObjectFrame",(void *)SetObjectFrame);
  scAdd_External_Symbol("SetObjectGraphic",(void *)SetObjectGraphic);
  scAdd_External_Symbol("SetObjectIgnoreWalkbehinds",(void *)SetObjectIgnoreWalkbehinds);
  scAdd_External_Symbol("SetObjectTransparency",(void *)SetObjectTransparency);
  scAdd_External_Symbol("SetObjectView",(void *)SetObjectView);
  scAdd_External_Symbol("SetPalRGB",(void *)SetPalRGB);
  scAdd_External_Symbol("SetPlayerCharacter",(void *)SetPlayerCharacter);
  scAdd_External_Symbol("SetRestartPoint",(void *)SetRestartPoint);
  scAdd_External_Symbol("SetScreenTransition",(void *)SetScreenTransition);
  scAdd_External_Symbol("SetSkipSpeech",(void *)SetSkipSpeech);
  scAdd_External_Symbol("SetSliderValue",(void *)SetSliderValue);
  scAdd_External_Symbol("SetSoundVolume",(void *)SetSoundVolume);
  scAdd_External_Symbol("SetSpeechFont",(void *)SetSpeechFont);
  scAdd_External_Symbol("SetSpeechStyle",(void *)SetSpeechStyle);
  scAdd_External_Symbol("SetSpeechVolume",(void *)SetSpeechVolume);
  scAdd_External_Symbol("SetTalkingColor",(void *)SetTalkingColor);
  scAdd_External_Symbol("SetTextBoxText",(void *)SetTextBoxText);
  scAdd_External_Symbol("SetTextOverlay",(void *)SetTextOverlay);
  scAdd_External_Symbol("SetTimer",(void *)SetTimer);
  scAdd_External_Symbol("SetViewport",(void *)SetViewport);
  scAdd_External_Symbol("SetVoiceMode",(void *)SetVoiceMode);
  scAdd_External_Symbol("SetWalkBehindBase",(void *)SetWalkBehindBase);
  scAdd_External_Symbol("ShakeScreen",(void *)ShakeScreen);
  scAdd_External_Symbol("StartCutscene",(void *)StartCutscene);
  scAdd_External_Symbol("StopAmbientSound",(void *)StopAmbientSound);
  scAdd_External_Symbol("StopDialog",(void *)StopDialog);
  scAdd_External_Symbol("StopMoving",(void *)StopMoving);
  scAdd_External_Symbol("StopMusic",(void *)StopMusic);
  scAdd_External_Symbol("StrCat",(void *)_sc_strcat);
  scAdd_External_Symbol("StrCaseComp",(void *)StrCaseComp);
  scAdd_External_Symbol("StrComp",(void *)strcmp);
  scAdd_External_Symbol("StrCopy",(void *)strcpy);
  scAdd_External_Symbol("StrFormat",(void *)StrFormat);
  scAdd_External_Symbol("StrGetCharAt",(void *)StrGetCharAt);
  scAdd_External_Symbol("StringToInt",(void *)StringToInt);
  scAdd_External_Symbol("StrLen",(void *)strlen);
  scAdd_External_Symbol("StrToLowerCase",(void *)StrToLowerCase);
  scAdd_External_Symbol("StrToUpperCase",(void *)StrToUpperCase);
  scAdd_External_Symbol("TintScreen",(void *)TintScreen);
  scAdd_External_Symbol("UnPauseGame",(void *)UnPauseGame);
  scAdd_External_Symbol("UpdateInventory",(void *)UpdateInventory);
  scAdd_External_Symbol("UpdatePalette",(void *)UpdatePalette);
  scAdd_External_Symbol("Wait",(void *)Wait);
  scAdd_External_Symbol("WaitKey",(void *)WaitKey);
  scAdd_External_Symbol("WaitMouseKey",(void *)WaitMouseKey);
  scAdd_External_Symbol("game",&play);
  scAdd_External_Symbol("gs_globals",&play.globalvars[0]);
  scAdd_External_Symbol("mouse",&scmouse);
  scAdd_External_Symbol("palette",&palette[0]);
  scAdd_External_Symbol("system",&scsystem);
  scAdd_External_Symbol("savegameindex",&play.filenumbers[0]);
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
  if (cd_getversion()<0x020A) return -2;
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
  // 2.20: the SeeR initialisation (scInit_SeeR / scSeeR_Set) has no
  // transcribed SCOM equivalent - DELTA 220 does not cover the script init.
  // The SCOM VM is initialised by the engine itself (see cscomp.h).
  allegro_init();
  // TODO(2.20 SCOM3): debug script log option (2.06: scSeeR_OpenDebug)
  if (debug_flags & DBG_DBGSCRIPT) ;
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
  for (ee=0;ee<game.numiface;ee++) {
    InterfaceElement*iep=&game.iface[ee];
    iep->x*=sxmult;
    iep->y*=symult;
    iep->x2=iep->x2*sxmult+(sxmult-1);
    iep->y2=iep->y2*symult+(symult-1);
    iep->vtextxp*=sxmult;
    iep->vtextyp*=symult;
    iep->popupyp*=symult;
    for (bb=0;bb<iep->numbuttons;bb++) {
      iep->button[bb].x*=sxmult;
      iep->button[bb].y*=symult;
      if ((iep->button[bb].flags & IBFLG_INVBOX)!=0) {
        iep->button[bb].leftclick*=sxmult;
        iep->button[bb].rightclick*=symult;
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
  play.bg_frame=0;
  play.bg_frame_locked=0;
  play.bg_anim_delay=0;
  play.wait_counter=0;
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
