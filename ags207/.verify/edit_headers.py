
import io, sys, os
base = "/workspace/ags2_decomp/ags207/src"

def patch(fn, pairs):
    p = os.path.join(base, fn)
    s = open(p, "r").read()
    for i, (old, new) in enumerate(pairs):
        n = s.count(old)
        if n != 1:
            print("FAIL", fn, "pair", i, "count", n)
            print("OLD>>>", old[:200])
            sys.exit(1)
        s = s.replace(old, new)
    open(p, "w").write(s)
    print("patched", fn, len(pairs), "pairs")

# ---------------- acruntim.h ----------------
patch("acruntim.h", [
("""  int  globalscriptvars[MAXGSVALUES];  // SetGlobalInt/GetGlobalInt storage
  short inv_order[100];
};
""",
"""  int  globalscriptvars[MAXGSVALUES];  // SetGlobalInt/GetGlobalInt storage
  int  cur_music_number;         // 2.07: track being played, -1 when stopped
  int  music_repeat;             // 2.07: 1 = loop the music
  short inv_order[100];
  short char_scaled_width[MAX_CHARACTERS];   // 2.07: scaled sprite width per
  short char_scaled_height[MAX_CHARACTERS];  // 2.07: character; names provisional
  int  music_master_volume;      // 2.07: 160 + head-room (0..100 script range)
  char walkable_areas_on[MAX_WALK_AREAS+1];  // 2.07: [1..15] enabled flags
};
"""),
])

# ---------------- acroom.h ----------------
patch("acroom.h", [
("""#define OPT_LETTERBOX       13
// 2.06 added an option for instant-change between rooms instead of fading.
""",
"""#define OPT_LETTERBOX       13
// 2.07 added an option to stop the inventory cursor taking the item's graphic.
// Its index is MEASURED (game.options[14] at 0xbde84 gates the cursor-graphic
// change); the identifier below is provisional.
#define OPT_DONTCHANGEINVCURSOR 14
// 2.06 added an option for instant-change between rooms instead of fading.
"""),
("""  InterfaceElement() {
    vtextxp = 0; vtextyp = 1; strcpy(vtext,"@SCORETEXT@$r@GAMENAME@");
    numbuttons = 0; bgcol = 8; fgcol = 15; bordercol = 0; on = 1; flags = 0;
  }
  };
""",
"""  InterfaceElement() {
    vtextxp = 0; vtextyp = 1; strcpy(vtext,"@SCORETEXT@$r@GAMENAME@");
    numbuttons = 0; bgcol = 8; fgcol = 15; bordercol = 0; on = 1; flags = 0;
  }
  };

// 2.07 replaced the interface system with the GUI system (CHANGES.TXT).
// Only what the 2.07 SetLabelText code touches is MEASURED so far: guis[] is a
// module-level array of 0x184-byte records (0xc99d8 in the 2.07 image); +0x3c
// is numcontrols, +0x94 is an array of control object pointers, +0x10c an
// array of (type << 16) | number where type 2 is a label, and the label's text
// buffer sits at control_object + 0x20. The identifiers are provisional and
// the rest of the record is not reconstructed yet (see README.md).
#define MAX_GUI_CONTROLS 30
struct GUIMain {
  char          unknown_000[0x3c];
  int           numcontrols;                      // +0x3c
  char          unknown_040[0x54];
  void         *controls[MAX_GUI_CONTROLS];       // +0x94
  int           controltype[MAX_GUI_CONTROLS];    // +0x10c
};
"""),
("""struct GameStruct : public OriGameStruct {
  unsigned char     fontflags[MAX_FONTS];
  char              fontoutline[MAX_FONTS];
  int               reserved2[10];
};
""",
"""struct GameStruct : public OriGameStruct {
  unsigned char     fontflags[MAX_FONTS];
  char              fontoutline[MAX_FONTS];
  int               reserved2[10];
  // 2.07: number of GUIs. MEASURED at game+0xa7ec (0xc8644 in the 2.07
  // image); its position at the end of the reconstructed struct is provisional.
  int               numguis;
};
"""),
])
