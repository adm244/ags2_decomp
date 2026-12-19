### 4.4 Library records without a source_file (included here so nothing is lost)

Ten confirmed records carry no <<source_file>> and no <<is_library>> flag in matches.json but are library code by evidence (they are excluded from the engine inventory in §1 and from the group tables above). They are listed here:

| name | asm | conf | library / role (from the record's evidence) |
|---|---|---|---|
| <<acquire_screen>> | <<sub_425570>> | high | Allegro macro/function pair (<<#define acquire_screen() acquire_bitmap(screen)>>) |
| <<release_screen>> | <<sub_425590>> | high | same pair — pushes <<screen>>, calls <<release_bitmap>> |
| <<detect_jgm>> | <<sub_47D9E0>> | high | JGMOD — format-1 check (reads 18 bytes, compares "JGMOD 01 module : ") |
| <<detect_it>> | <<sub_47D4D0>> | high | JGMOD — format-2 check ("IMPM") |
| <<detect_s3m>> | <<sub_47B4E0>> | high | JGMOD — format-3 check (offset 0x2C, "SCRM") |
| <<detect_m31>> | <<sub_47AD30>> | high | JGMOD — format-4 check (offset 0x438, ProTracker "M.K." family tags) |
| <<detect_xm>> | <<sub_47C4C0>> | high | JGMOD — format-5 check ("Extended Module: ") |
| <<load_xm>> | <<sub_47C520>> | high | JGMOD — format-5 loader (mallocs a 0x558-byte JGMOD structure) |
| <<detect_unreal_xm>> | <<sub_47C360>> | medium | JGMOD — XM-adjacent sliding-window probe; checks a 4-byte 0xC1832A9E magic first (purpose unresolved) |
| <<detect_unreal_it>> | <<sub_47D400>> | medium | JGMOD — IT-adjacent sliding-window probe; same 0xC1832A9E magic; returns an index, not a bool |

Additionally the FLIRT/ASCII-named CRT and Allegro symbols in §4.3's first group (e.g. <<fclose>>, <<malloc>>, <<install_allegro>>, <<load_wav>>) are library code too — listed there because they carry <<is_library>>/<<source_file>> in the JSON.

