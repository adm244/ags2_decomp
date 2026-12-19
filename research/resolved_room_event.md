# RESOLVED — the script-function letter of the 2.06 "enters screen after fade-in" event

Previously UNRESOLVED in the 2.06 work: `ac.coff` contains no room-event name
table, so the editor-side letter could not be confirmed from the engine.

## Evidence
1. The 2.06 binary posts `setevent(EV_RUNEVBLOCK,EVB_ROOM,0,7)` in `mainloop` at
   0x188e1, guarded by `in_new_room != 3`, and posts edge 4 for "first time enters
   screen" at 0x188c8.
2. The editor source (agseditor-source-3.2.0.103, `Room.cs` lines 69-70) lists the
   room events in order:
   `LeaveLeft, LeaveRight, LeaveBottom, LeaveTop, FirstLoad,
    EVENT_SUFFIX_ROOM_LOAD, RepExec, AfterFadeIn, Leave`
   Index 4 = `FirstLoad` and index 7 = `AfterFadeIn` — exactly the two edges the
   2.06 binary posts. The engine edge numbering and the editor array agree.
3. The engine builds the script name with `make_ts_func_name` at 0x108d0:
   `sprintf(bname,base,iii); sprintf(bne,"%s_%c",bname,subd+0x61);`
   For edge 7, `subd + 0x61` = `'a' + 7` = `'h'`.

## Answer
The event is `AfterFadeIn`, and its script function is **`room<N>_h`**
(i.e. the `room_h` family). The 2.06 room-event edge 7 therefore corresponds to
the editor's `AfterFadeIn`.

## Provenance
`/workspace/dl/extra/agseditor-source-3.2.0.103/Room.cs`, downloaded from the
owner's public Drive folder `ags-engines`. This is the 3.2.0.103 editor, so the
array is the modern one; the corroboration is that indices 4 and 7 match the two
edges the 2.06 binary actually posts.
