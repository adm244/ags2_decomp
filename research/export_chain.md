# AGS script-export registration chain: 2.05 -> 2.06 -> 2.07 -> 2.20 -> 2.50

Authoritative, self-consistent chain derived **only from the five unpacked COFF images**. No existing DELTA report was used as an input; the three reports are compared against these measurements in section 7.

## 0. Method, and what backs every number

Each version builds its script export table in one routine (`setup_script_exports`) that emits, for every
export, the same 15-byte instruction triple followed by `add esp, 8` (18-byte stride):

```asm
68 <address32>    push imm32   ; implementation address, or the .data address for an object export
68 <name_vma32>   push imm32   ; pointer to the NUL-terminated name string
e8 <rel32>        call rel32   ; scAdd_External_Symbol   (pc_of_push + 15 + rel32 == scAdd)
83 c4 08          add esp, 8
```

`scAdd_External_Symbol` was located per image as the most frequent `push imm32; push imm32; call rel32`
target in `.text`; every such triple calling it was decoded, and the contiguous run (uniform 0x12 stride) of
the export setup routine was taken as the registration table. Every name is the decoded string at the pushed
VMA, and was additionally byte-validated with a `name + 0x00` presence test in the same image
(`name_in_binary` is `true` for all 669 entries of the five tables in the JSON).

Two exports in every version are **not** inside that contiguous run because their address is a computed
pointer: `character` (the value of `game.chars`) and `player` (`&game.chars[game.playercharacter]`). They are
registered by the same routine through the same `scAdd` call a few instructions earlier, and are listed
separately as object exports. All other `scAdd` call sites in each image are accounted for in section 5.

Deliberately not used: `/workspace/tools/export_table.py` (it orders names by first byte occurrence, which is
polluted where the name strings sit inside `.text`, as they do in 2.05-2.07), and
`/workspace/ags2_decomp/ags207/orig/ac_symbols.txt` (misaligned for 2.07, as the 2.07 report already notes).

Reproduce: `python3 /workspace/research/gen_export_chain.py` (writes _raw2.json), then `build_chain.py`
(writes export_chain.json), then `render_md1.py` + `render_md2.py` and cat the two parts. The JSON is the
machine-readable twin of this document.

| version | image | md5 | size | scAdd_External_Symbol | cluster (first..last push-site) | registrations in cluster | calls to scAdd in whole .text |
|---|---|---|---|---|---|---|---|
| 2.05 | `/workspace/unpacked/ags-205/ac.coff` | 70613ae2b4ffa95b7c6985c50894f365 | 935424 | 0x06e3bc | 0x01739f..0x0178f7 | 77 | 157 |
| 2.06 | `/workspace/unpacked/ags-206/ac.coff` | 9098fc4878209e1d8c460c5473f487bb | 941568 | 0x06f4e4 | 0x018183..0x018759 | 84 | 164 |
| 2.07 | `/workspace/unpacked/ags-207/ac.coff` | cae085899a04694118c5596d0048f301 | 972288 | 0x071b00 | 0x019183..0x019879 | 100 | 180 |
| 2.20 | `/workspace/unpacked/ags-22/acdos.coff` | 2c98f7f8cb7458d654b0ffe6c504ad6f | 1099264 | 0x02d9e0 | 0x01f347..0x01fe63 | 159 | 161 |
| 2.50 | `/workspace/unpacked/ags-25/acdos.coff` | 9b987994d150919990fe022f08ed6f65 | 2044928 | 0x045180 | 0x034fc7..0x036137 | 249 | 255 |

## 1. Registration counts per version

| version | in setup_script_exports cluster | functions (.text) | data exports (.data) | out-of-cluster character, player | total named registrations |
|---|---|---|---|---|---|
| 2.05 | 77 | 72 | 5 | 2 | 79 |
| 2.06 | 84 | 79 | 5 | 2 | 86 |
| 2.07 | 100 | 95 | 5 | 2 | 102 |
| 2.20 | 159 | 153 | 6 | 2 | 161 |
| 2.50 | 249 | 243 | 6 | 2 | 251 |

The cluster column is the number the earlier reports counted inconsistently: 2.05 = 77, 2.06 = 84,
2.07 = 100, 2.20 = 159, 2.50 = 249. The 2.07 report quoted its 100/84 pair with the function/object split
(95+5 / 79+5), which is exactly what is measured here. The 2.20 report quoted 86 for "2.06 = 2.07", which is
84 plus character and player - i.e. a 2.06 count, not a 2.07 count (2.07 = 102 with the same two).

## 2. Chain diffs (added / removed relative to the previous version)

| transition | added | added functions | added objects | removed | removed functions | removed objects | common names keep relative order |
|---|---|---|---|---|---|---|---|
| 2.05 -> 2.06 | 7 | 7 | 0 | 0 | 0 | 0 | yes |
| 2.06 -> 2.07 | 16 | 16 | 0 | 0 | 0 | 0 | yes |
| 2.07 -> 2.20 | 61 | 60 | 1 | 2 | 2 | 0 | yes |
| 2.20 -> 2.50 | 96 | 95 | 1 | 6 | 5 | 1 | yes |

For a **removed** name the JSON records the address it had in the version where it was last registered
(the earlier side of the transition).

## 3. Data (object) exports, per version

An entry is an object export when the registered address is a `.data`/`.bss` address instead of a function in
`.text`. For the two computed exports (`character`, `player`) the table gives the static global holding the
pointer, because the registered address only exists at runtime.

### 2.05

| name | registered address | registration site | notes |
|---|---|---|---|
| interface | 0x000b57cc | 0x0178af | object (.data) |
| game | 0x000c12e0 | 0x0178c1 | object (.data) |
| gs_globals | 0x000c12f4 | 0x0178d3 | object (.data) |
| mouse | 0x000c7b64 | 0x0178e5 | object (.data) |
| system | 0x000c7b6c | 0x0178f7 | object (.data) |
| character | (runtime pointer) | 0x00db69 | computed: mov eax, ds:0x000b7c08 |
| player | (runtime pointer) | 0x00db9c | computed: mov eax, ds:0x000c7b60 |

### 2.06

| name | registered address | registration site | notes |
|---|---|---|---|
| interface | 0x000b69d0 | 0x018711 | object (.data) |
| game | 0x000c24e8 | 0x018723 | object (.data) |
| gs_globals | 0x000c24fc | 0x018735 | object (.data) |
| mouse | 0x000c8f08 | 0x018747 | object (.data) |
| system | 0x000c8f10 | 0x018759 | object (.data) |
| character | (runtime pointer) | 0x00dd29 | computed: mov eax, ds:0x000b8e0c |
| player | (runtime pointer) | 0x00dd5c | computed: mov eax, ds:0x000c8f04 |

### 2.07

| name | registered address | registration site | notes |
|---|---|---|---|
| interface | 0x000be058 | 0x019831 | object (.data) |
| game | 0x000cbc7c | 0x019843 | object (.data) |
| gs_globals | 0x000cbc90 | 0x019855 | object (.data) |
| mouse | 0x000d0684 | 0x019867 | object (.data) |
| system | 0x000d068c | 0x019879 | object (.data) |
| character | (runtime pointer) | 0x00dea9 | computed: mov eax, ds:0x000c0494 |
| player | (runtime pointer) | 0x00dedc | computed: mov eax, ds:0x000d0680 |

### 2.20

| name | registered address | registration site | notes |
|---|---|---|---|
| interface | 0x000b2e28 | 0x01fe09 | object (.data) |
| game | 0x000c52ac | 0x01fe1b | object (.data) |
| gs_globals | 0x000c52c0 | 0x01fe2d | object (.data) |
| mouse | 0x000cf774 | 0x01fe3f | object (.data) |
| palette | 0x000c5714 | 0x01fe51 | object (.data) |
| system | 0x000df77c | 0x01fe63 | object (.data) |
| character | (runtime pointer) | 0x0104dd | computed: mov eax, ds:0x000b5264 |
| player | (runtime pointer) | 0x010510 | computed: mov eax, ds:0x000cf770 |

### 2.50

| name | registered address | registration site | notes |
|---|---|---|---|
| game | 0x0018d820 | 0x0360dd | object (.data) |
| gs_globals | 0x0018d834 | 0x0360ef | object (.data) |
| mouse | 0x0018ea10 | 0x036101 | object (.data) |
| palette | 0x0018e5a4 | 0x036113 | object (.data) |
| system | 0x0019ea18 | 0x036125 | object (.data) |
| savegameindex | 0x0018e55c | 0x036137 | object (.data) |
| character | (runtime pointer) | 0x01ea09 | computed: mov eax, ds:0x001774c0 |
| player | (runtime pointer) | 0x01ea44 | computed: mov eax, ds:0x0018e9bc |

Data-export sets: 2.05/2.06/2.07 = 5 in cluster + 2 computed = 7; 2.20 = 6 + 2 = 8 (`palette` is added);
2.50 = 6 + 2 = 8 (`interface` is removed, `savegameindex` is added, `palette` persists).

| version | character site | character pointer source | player site | player pointer source |
|---|---|---|---|---|
| 2.05 | 0x00db69 | ds:0x000b7c08 | 0x00db9c | ds:0x000c7b60 |
| 2.06 | 0x00dd29 | ds:0x000b8e0c | 0x00dd5c | ds:0x000c8f04 |
| 2.07 | 0x00dea9 | ds:0x000c0494 | 0x00dedc | ds:0x000d0680 |
| 2.20 | 0x0104dd | ds:0x000b5264 | 0x010510 | ds:0x000cf770 |
| 2.50 | 0x01ea09 | ds:0x001774c0 | 0x01ea44 | ds:0x0018e9bc |

## 4. Per-version ordered registration list, count and added/removed sets

### 2.05 - 77 in the cluster (72 functions + 5 data objects) + 2 computed (character, player)

Added/removed relative to the previous version: **n/a** (2.05 is the start of the chain).

Ordered registration list (index = position in the registration stream; site = address of the push-address instruction of the triple):

| idx | name | implementation address | kind | site |
|---|---|---|---|---|
| 0 | AddInventory | 0x0001059c | function | 0x01739f |
| 1 | AnimateObject | 0x0000fa58 | function | 0x0173b1 |
| 2 | AreObjectsColliding | 0x0000fdb8 | function | 0x0173c3 |
| 3 | CapturedPrint | 0x0000f40c | function | 0x0173d5 |
| 4 | CaptureScreen | 0x0000f320 | function | 0x0173e7 |
| 5 | CDAudio | 0x000137cc | function | 0x0173f9 |
| 6 | CyclePalette | 0x000129e0 | function | 0x01740b |
| 7 | Debug | 0x00013580 | function | 0x01741d |
| 8 | DisableCursorMode | 0x00009680 | function | 0x01742f |
| 9 | Display | 0x0000f058 | function | 0x017441 |
| 10 | DisplayAt | 0x0000e9d0 | function | 0x017453 |
| 11 | DisplayMessage | 0x0000f1b4 | function | 0x017465 |
| 12 | DisplaySpeech | 0x0000f11c | function | 0x017477 |
| 13 | EnableCursorMode | 0x000094d8 | function | 0x017489 |
| 14 | EndCapture | 0x0000f3b0 | function | 0x01749b |
| 15 | FaceCharacter | 0x00013238 | function | 0x0174ad |
| 16 | FaceLocation | 0x000130dc | function | 0x0174bf |
| 17 | FadeIn | 0x00012a84 | function | 0x0174d1 |
| 18 | FadeOut | 0x00007644 | function | 0x0174e3 |
| 19 | FileClose | 0x000123b4 | function | 0x0174f5 |
| 20 | FileOpen | 0x00012394 | function | 0x017507 |
| 21 | FileRead | 0x0001243c | function | 0x017519 |
| 22 | FileWrite | 0x000123c8 | function | 0x01752b |
| 23 | GetCursorMode | 0x00012af0 | function | 0x01753d |
| 24 | GetInvName | 0x00012eb8 | function | 0x01754f |
| 25 | GetLanguageString | 0x00013494 | function | 0x017561 |
| 26 | GetLocationName | 0x00012b3c | function | 0x017573 |
| 27 | GetPalette | 0x00012a70 | function | 0x017585 |
| 28 | GetPlayerCharacter | 0x00012f50 | function | 0x017597 |
| 29 | GiveScore | 0x00012b04 | function | 0x0175a9 |
| 30 | InterfaceOff | 0x00012568 | function | 0x0175bb |
| 31 | InterfaceOn | 0x000124c0 | function | 0x0175cd |
| 32 | InventoryScreen | 0x00016fd0 | function | 0x0175df |
| 33 | IsGamePaused | 0x000125e4 | function | 0x0175f1 |
| 34 | MoveCharacter | 0x00012f10 | function | 0x017603 |
| 35 | MoveCharacterToHotspot | 0x00013394 | function | 0x017615 |
| 36 | MoveCharacterToObject | 0x000132ec | function | 0x017627 |
| 37 | MoveObject | 0x00012f30 | function | 0x017639 |
| 38 | NewRoom | 0x00012634 | function | 0x01764b |
| 39 | NewRoomEx | 0x000126b8 | function | 0x01765d |
| 40 | ObjectOff | 0x0000fc48 | function | 0x01766f |
| 41 | ObjectOn | 0x0000fcb0 | function | 0x017681 |
| 42 | PlayFlic | 0x00010274 | function | 0x017693 |
| 43 | PlayMusic | 0x000120c4 | function | 0x0176a5 |
| 44 | PlaySound | 0x000104c0 | function | 0x0176b7 |
| 45 | ProcessClick | 0x00011864 | function | 0x0176c9 |
| 46 | QuitGame | 0x0001235c | function | 0x0176db |
| 47 | Random | 0x00012a9c | function | 0x0176ed |
| 48 | RefreshMouse | 0x00012abc | function | 0x0176ff |
| 49 | ReleaseCharacterView | 0x00013050 | function | 0x017711 |
| 50 | RestartGame | 0x00006cf8 | function | 0x017723 |
| 51 | RestoreGameDialog | 0x00006ee8 | function | 0x017735 |
| 52 | RunDialog | 0x0001060c | function | 0x017747 |
| 53 | SaveGameDialog | 0x00006f44 | function | 0x017759 |
| 54 | SaveScreenShot | 0x0000f518 | function | 0x01776b |
| 55 | SetCharacterView | 0x00012f94 | function | 0x01777d |
| 56 | SetCursorMode | 0x00009494 | function | 0x01778f |
| 57 | SetDefaultCursor | 0x000093ec | function | 0x0177a1 |
| 58 | SetDialogOption | 0x000127b8 | function | 0x0177b3 |
| 59 | SetGameSpeed | 0x00012728 | function | 0x0177c5 |
| 60 | SetMouseCursor | 0x00009354 | function | 0x0177d7 |
| 61 | SetObjectFrame | 0x0000f744 | function | 0x0177e9 |
| 62 | SetObjectGraphic | 0x0000fd20 | function | 0x0177fb |
| 63 | SetObjectView | 0x0000f5a0 | function | 0x01780d |
| 64 | SetPalette | 0x00012a54 | function | 0x01781f |
| 65 | SetPalRGB | 0x00012a18 | function | 0x017831 |
| 66 | SetPlayerCharacter | 0x000122dc | function | 0x017843 |
| 67 | StopMoving | 0x00013440 | function | 0x017855 |
| 68 | StrCat | 0x00013960 | function | 0x017867 |
| 69 | StrComp | 0x0009f8b0 | function | 0x017879 |
| 70 | StrCopy | 0x0009fef8 | function | 0x01788b |
| 71 | StrLen | 0x0009fb28 | function | 0x01789d |
| 72 | interface | 0x000b57cc | object | 0x0178af |
| 73 | game | 0x000c12e0 | object | 0x0178c1 |
| 74 | gs_globals | 0x000c12f4 | object | 0x0178d3 |
| 75 | mouse | 0x000c7b64 | object | 0x0178e5 |
| 76 | system | 0x000c7b6c | object | 0x0178f7 |

### 2.06 - 84 in the cluster (79 functions + 5 data objects) + 2 computed (character, player)

Added relative to 2.05: **7** (7 functions, 0 objects). Removed relative to 2.05: **0** (0 functions, 0 objects).

| added name | kind | address |
|---|---|---|
| AreCharObjColliding | function | 0x000104b4 |
| DisableInterface | function | 0x00012e4c |
| EnableInterface | function | 0x00012e64 |
| GetGlobalInt | function | 0x00013df8 |
| SetBackgroundFrame | function | 0x00013e74 |
| SetGlobalInt | function | 0x00013d98 |
| Wait | function | 0x000108ac |

(no removals)

Ordered registration list (index = position in the registration stream; site = address of the push-address instruction of the triple):

| idx | name | implementation address | kind | site |
|---|---|---|---|---|
| 0 | AddInventory | 0x00010d18 | function | 0x018183 |
| 1 | AnimateObject | 0x0000fd6c | function | 0x018195 |
| 2 | AreCharObjColliding | 0x000104b4 | function | 0x0181a7 |
| 3 | AreObjectsColliding | 0x000100cc | function | 0x0181b9 |
| 4 | CapturedPrint | 0x0000f720 | function | 0x0181cb |
| 5 | CaptureScreen | 0x0000f634 | function | 0x0181dd |
| 6 | CDAudio | 0x000141b0 | function | 0x0181ef |
| 7 | CyclePalette | 0x00013268 | function | 0x018201 |
| 8 | Debug | 0x00013f64 | function | 0x018213 |
| 9 | DisableCursorMode | 0x000097f0 | function | 0x018225 |
| 10 | DisableInterface | 0x00012e4c | function | 0x018237 |
| 11 | Display | 0x0000f36c | function | 0x018249 |
| 12 | DisplayAt | 0x0000eb9c | function | 0x01825b |
| 13 | DisplayMessage | 0x0000f4c8 | function | 0x01826d |
| 14 | DisplaySpeech | 0x0000f430 | function | 0x01827f |
| 15 | EnableCursorMode | 0x00009648 | function | 0x018291 |
| 16 | EnableInterface | 0x00012e64 | function | 0x0182a3 |
| 17 | EndCapture | 0x0000f6c4 | function | 0x0182b5 |
| 18 | FaceCharacter | 0x00013acc | function | 0x0182c7 |
| 19 | FaceLocation | 0x00013964 | function | 0x0182d9 |
| 20 | FadeIn | 0x0001330c | function | 0x0182eb |
| 21 | FadeOut | 0x000076e8 | function | 0x0182fd |
| 22 | FileClose | 0x00012c00 | function | 0x01830f |
| 23 | FileOpen | 0x00012be0 | function | 0x018321 |
| 24 | FileRead | 0x00012c88 | function | 0x018333 |
| 25 | FileWrite | 0x00012c14 | function | 0x018345 |
| 26 | GetCursorMode | 0x00013378 | function | 0x018357 |
| 27 | GetGlobalInt | 0x00013df8 | function | 0x018369 |
| 28 | GetInvName | 0x00013740 | function | 0x01837b |
| 29 | GetLanguageString | 0x00013d28 | function | 0x01838d |
| 30 | GetLocationName | 0x000133c4 | function | 0x01839f |
| 31 | GetPalette | 0x000132f8 | function | 0x0183b1 |
| 32 | GetPlayerCharacter | 0x000137d8 | function | 0x0183c3 |
| 33 | GiveScore | 0x0001338c | function | 0x0183d5 |
| 34 | InterfaceOff | 0x00012db4 | function | 0x0183e7 |
| 35 | InterfaceOn | 0x00012d0c | function | 0x0183f9 |
| 36 | InventoryScreen | 0x00017d4c | function | 0x01840b |
| 37 | IsGamePaused | 0x00012e30 | function | 0x01841d |
| 38 | MoveCharacter | 0x00013798 | function | 0x01842f |
| 39 | MoveCharacterToHotspot | 0x00013c28 | function | 0x018441 |
| 40 | MoveCharacterToObject | 0x00013b80 | function | 0x018453 |
| 41 | MoveObject | 0x000137b8 | function | 0x018465 |
| 42 | NewRoom | 0x00012ebc | function | 0x018477 |
| 43 | NewRoomEx | 0x00012f40 | function | 0x018489 |
| 44 | ObjectOff | 0x0000ff5c | function | 0x01849b |
| 45 | ObjectOn | 0x0000ffc4 | function | 0x0184ad |
| 46 | PlayFlic | 0x000109f0 | function | 0x0184bf |
| 47 | PlayMusic | 0x00012898 | function | 0x0184d1 |
| 48 | PlaySound | 0x00010c3c | function | 0x0184e3 |
| 49 | ProcessClick | 0x00011fe0 | function | 0x0184f5 |
| 50 | QuitGame | 0x00012ba8 | function | 0x018507 |
| 51 | Random | 0x00013324 | function | 0x018519 |
| 52 | RefreshMouse | 0x00013344 | function | 0x01852b |
| 53 | ReleaseCharacterView | 0x000138d8 | function | 0x01853d |
| 54 | RestartGame | 0x00006d9c | function | 0x01854f |
| 55 | RestoreGameDialog | 0x00006f8c | function | 0x018561 |
| 56 | RunDialog | 0x00010d88 | function | 0x018573 |
| 57 | SaveGameDialog | 0x00006fe8 | function | 0x018585 |
| 58 | SaveScreenShot | 0x0000f82c | function | 0x018597 |
| 59 | SetBackgroundFrame | 0x00013e74 | function | 0x0185a9 |
| 60 | SetCharacterView | 0x0001381c | function | 0x0185bb |
| 61 | SetCursorMode | 0x00009604 | function | 0x0185cd |
| 62 | SetDefaultCursor | 0x0000955c | function | 0x0185df |
| 63 | SetDialogOption | 0x00013040 | function | 0x0185f1 |
| 64 | SetGameSpeed | 0x00012fb0 | function | 0x018603 |
| 65 | SetGlobalInt | 0x00013d98 | function | 0x018615 |
| 66 | SetMouseCursor | 0x000094c4 | function | 0x018627 |
| 67 | SetObjectFrame | 0x0000fa58 | function | 0x018639 |
| 68 | SetObjectGraphic | 0x00010034 | function | 0x01864b |
| 69 | SetObjectView | 0x0000f8b4 | function | 0x01865d |
| 70 | SetPalette | 0x000132dc | function | 0x01866f |
| 71 | SetPalRGB | 0x000132a0 | function | 0x018681 |
| 72 | SetPlayerCharacter | 0x00012b28 | function | 0x018693 |
| 73 | StopMoving | 0x00013cd4 | function | 0x0186a5 |
| 74 | StrCat | 0x00014348 | function | 0x0186b7 |
| 75 | StrComp | 0x000a09d8 | function | 0x0186c9 |
| 76 | StrCopy | 0x000a1020 | function | 0x0186db |
| 77 | StrLen | 0x000a0c50 | function | 0x0186ed |
| 78 | Wait | 0x000108ac | function | 0x0186ff |
| 79 | interface | 0x000b69d0 | object | 0x018711 |
| 80 | game | 0x000c24e8 | object | 0x018723 |
| 81 | gs_globals | 0x000c24fc | object | 0x018735 |
| 82 | mouse | 0x000c8f08 | object | 0x018747 |
| 83 | system | 0x000c8f10 | object | 0x018759 |

### 2.07 - 100 in the cluster (95 functions + 5 data objects) + 2 computed (character, player)

Added relative to 2.06: **16** (16 functions, 0 objects). Removed relative to 2.06: **0** (0 functions, 0 objects).

| added name | kind | address |
|---|---|---|
| ChangeCharacterView | function | 0x0001478c |
| FileReadInt | function | 0x000135d8 |
| FileWriteInt | function | 0x00013588 |
| GetCurrentMusic | function | 0x00013060 |
| LoseInventory | function | 0x00010ff8 |
| MoveCharacterDirect | function | 0x000145b8 |
| PauseGame | function | 0x00013870 |
| RemoveWalkableArea | function | 0x00012cdc |
| RestoreWalkableArea | function | 0x00012d5c |
| SetLabelText | function | 0x00013918 |
| SetMusicMasterVolume | function | 0x00012fb0 |
| SetMusicRepeat | function | 0x00013074 |
| SetMusicVolume | function | 0x00012f48 |
| SetSoundVolume | function | 0x00013024 |
| ShakeScreen | function | 0x00013e48 |
| UnPauseGame | function | 0x0001387c |

(no removals)

Ordered registration list (index = position in the registration stream; site = address of the push-address instruction of the triple):

| idx | name | implementation address | kind | site |
|---|---|---|---|---|
| 0 | AddInventory | 0x00010f8c | function | 0x019183 |
| 1 | AnimateObject | 0x0000ffe0 | function | 0x019195 |
| 2 | AreCharObjColliding | 0x00010728 | function | 0x0191a7 |
| 3 | AreObjectsColliding | 0x00010340 | function | 0x0191b9 |
| 4 | CapturedPrint | 0x0000f994 | function | 0x0191cb |
| 5 | CaptureScreen | 0x0000f8a8 | function | 0x0191dd |
| 6 | CDAudio | 0x00015074 | function | 0x0191ef |
| 7 | ChangeCharacterView | 0x0001478c | function | 0x019201 |
| 8 | CyclePalette | 0x00013f0c | function | 0x019213 |
| 9 | Debug | 0x00014e28 | function | 0x019225 |
| 10 | DisableCursorMode | 0x00009f20 | function | 0x019237 |
| 11 | DisableInterface | 0x00013a40 | function | 0x019249 |
| 12 | Display | 0x0000f5e0 | function | 0x01925b |
| 13 | DisplayAt | 0x0000edc8 | function | 0x01926d |
| 14 | DisplayMessage | 0x0000f73c | function | 0x01927f |
| 15 | DisplaySpeech | 0x0000f6a4 | function | 0x019291 |
| 16 | EnableCursorMode | 0x00009dc8 | function | 0x0192a3 |
| 17 | EnableInterface | 0x00013a58 | function | 0x0192b5 |
| 18 | EndCapture | 0x0000f938 | function | 0x0192c7 |
| 19 | FaceCharacter | 0x00014990 | function | 0x0192d9 |
| 20 | FaceLocation | 0x00014828 | function | 0x0192eb |
| 21 | FadeIn | 0x00013fb0 | function | 0x0192fd |
| 22 | FadeOut | 0x00007ce0 | function | 0x01930f |
| 23 | FileClose | 0x000134a4 | function | 0x019321 |
| 24 | FileOpen | 0x00013484 | function | 0x019333 |
| 25 | FileRead | 0x0001352c | function | 0x019345 |
| 26 | FileReadInt | 0x000135d8 | function | 0x019357 |
| 27 | FileWrite | 0x000134b8 | function | 0x019369 |
| 28 | FileWriteInt | 0x00013588 | function | 0x01937b |
| 29 | GetCurrentMusic | 0x00013060 | function | 0x01938d |
| 30 | GetCursorMode | 0x0001401c | function | 0x01939f |
| 31 | GetGlobalInt | 0x00014cbc | function | 0x0193b1 |
| 32 | GetInvName | 0x00014540 | function | 0x0193c3 |
| 33 | GetLanguageString | 0x00014bec | function | 0x0193d5 |
| 34 | GetLocationName | 0x00014068 | function | 0x0193e7 |
| 35 | GetPalette | 0x00013f9c | function | 0x0193f9 |
| 36 | GetPlayerCharacter | 0x000145f8 | function | 0x01940b |
| 37 | GiveScore | 0x00014030 | function | 0x01941d |
| 38 | InterfaceOff | 0x00013758 | function | 0x01942f |
| 39 | InterfaceOn | 0x00013638 | function | 0x019441 |
| 40 | InventoryScreen | 0x00018c58 | function | 0x019453 |
| 41 | IsGamePaused | 0x00013854 | function | 0x019465 |
| 42 | LoseInventory | 0x00010ff8 | function | 0x019477 |
| 43 | MoveCharacter | 0x00014598 | function | 0x019489 |
| 44 | MoveCharacterDirect | 0x000145b8 | function | 0x01949b |
| 45 | MoveCharacterToHotspot | 0x00014aec | function | 0x0194ad |
| 46 | MoveCharacterToObject | 0x00014a44 | function | 0x0194bf |
| 47 | MoveObject | 0x000145d8 | function | 0x0194d1 |
| 48 | NewRoom | 0x00013ab0 | function | 0x0194e3 |
| 49 | NewRoomEx | 0x00013b40 | function | 0x0194f5 |
| 50 | ObjectOff | 0x000101d0 | function | 0x019507 |
| 51 | ObjectOn | 0x00010238 | function | 0x019519 |
| 52 | PauseGame | 0x00013870 | function | 0x01952b |
| 53 | PlayFlic | 0x00010c64 | function | 0x01953d |
| 54 | PlayMusic | 0x000130e4 | function | 0x01954f |
| 55 | PlaySound | 0x00010eb0 | function | 0x019561 |
| 56 | ProcessClick | 0x00012584 | function | 0x019573 |
| 57 | QuitGame | 0x0001344c | function | 0x019585 |
| 58 | Random | 0x00013fc8 | function | 0x019597 |
| 59 | RefreshMouse | 0x00013fe8 | function | 0x0195a9 |
| 60 | ReleaseCharacterView | 0x000146f8 | function | 0x0195bb |
| 61 | RemoveWalkableArea | 0x00012cdc | function | 0x0195cd |
| 62 | RestartGame | 0x0000736c | function | 0x0195df |
| 63 | RestoreGameDialog | 0x0000755c | function | 0x0195f1 |
| 64 | RestoreWalkableArea | 0x00012d5c | function | 0x019603 |
| 65 | RunDialog | 0x000110c4 | function | 0x019615 |
| 66 | SaveGameDialog | 0x000075b8 | function | 0x019627 |
| 67 | SaveScreenShot | 0x0000faa0 | function | 0x019639 |
| 68 | SetBackgroundFrame | 0x00014d38 | function | 0x01964b |
| 69 | SetCharacterView | 0x0001463c | function | 0x01965d |
| 70 | SetCursorMode | 0x00009d84 | function | 0x01966f |
| 71 | SetDefaultCursor | 0x00009cdc | function | 0x019681 |
| 72 | SetDialogOption | 0x00013c20 | function | 0x019693 |
| 73 | SetGameSpeed | 0x00013b90 | function | 0x0196a5 |
| 74 | SetGlobalInt | 0x00014c5c | function | 0x0196b7 |
| 75 | SetLabelText | 0x00013918 | function | 0x0196c9 |
| 76 | SetMouseCursor | 0x00009c44 | function | 0x0196db |
| 77 | SetMusicMasterVolume | 0x00012fb0 | function | 0x0196ed |
| 78 | SetMusicRepeat | 0x00013074 | function | 0x0196ff |
| 79 | SetMusicVolume | 0x00012f48 | function | 0x019711 |
| 80 | SetObjectFrame | 0x0000fccc | function | 0x019723 |
| 81 | SetObjectGraphic | 0x000102a8 | function | 0x019735 |
| 82 | SetObjectView | 0x0000fb28 | function | 0x019747 |
| 83 | SetPalette | 0x00013f80 | function | 0x019759 |
| 84 | SetPalRGB | 0x00013f44 | function | 0x01976b |
| 85 | SetPlayerCharacter | 0x000133cc | function | 0x01977d |
| 86 | SetSoundVolume | 0x00013024 | function | 0x01978f |
| 87 | ShakeScreen | 0x00013e48 | function | 0x0197a1 |
| 88 | StopMoving | 0x00014b98 | function | 0x0197b3 |
| 89 | StrCat | 0x0001520c | function | 0x0197c5 |
| 90 | StrComp | 0x000a2ff4 | function | 0x0197d7 |
| 91 | StrCopy | 0x000a363c | function | 0x0197e9 |
| 92 | StrLen | 0x000a326c | function | 0x0197fb |
| 93 | UnPauseGame | 0x0001387c | function | 0x01980d |
| 94 | Wait | 0x00010b20 | function | 0x01981f |
| 95 | interface | 0x000be058 | object | 0x019831 |
| 96 | game | 0x000cbc7c | object | 0x019843 |
| 97 | gs_globals | 0x000cbc90 | object | 0x019855 |
| 98 | mouse | 0x000d0684 | object | 0x019867 |
| 99 | system | 0x000d068c | object | 0x019879 |

### 2.20 - 159 in the cluster (153 functions + 6 data objects) + 2 computed (character, player)

Added relative to 2.07: **61** (60 functions, 1 objects). Removed relative to 2.07: **2** (2 functions, 0 objects).

| added name | kind | address |
|---|---|---|
| AreCharactersColliding | function | 0x000149f0 |
| CallGlobalScript | function | 0x00018e6c |
| CreateGraphicOverlay | function | 0x00011660 |
| CreateTextOverlay | function | 0x00011734 |
| DisableHotspot | function | 0x000174b4 |
| DisplaySpeechBackground | function | 0x000119a0 |
| EnableHotspot | function | 0x0001751c |
| FileReadRawChar | function | 0x00018110 |
| FileReadRawInt | function | 0x0001812c |
| FlipScreen | function | 0x000175fc |
| FollowCharacter | function | 0x00017e50 |
| FollowCharacterEx | function | 0x00017dbc |
| GetBackgroundFrame | function | 0x0001a73c |
| GetGameSpeed | function | 0x00018ee8 |
| GetHotspotAt | function | 0x000193bc |
| GetLocationType | function | 0x0001943c |
| GetObjectAt | function | 0x00016108 |
| GetObjectX | function | 0x000168e8 |
| GetObjectY | function | 0x0001694c |
| GetSaveSlotDescription | function | 0x00006eb8 |
| GetSliderValue | function | 0x00018844 |
| GetTime | function | 0x00014d34 |
| GetViewportX | function | 0x0001a668 |
| GetViewportY | function | 0x0001a68c |
| InputBox | function | 0x00017f60 |
| IsMusicPlaying | function | 0x000176e4 |
| IsObjectAnimating | function | 0x000169b4 |
| IsSoundPlaying | function | 0x00015230 |
| MergeObject | function | 0x00013fc0 |
| MoveCharacterBlocking | function | 0x0001a528 |
| MoveCharacterStraight | function | 0x00019a24 |
| MoveObjectDirect | function | 0x00019b20 |
| MoveOverlay | function | 0x00011920 |
| ReleaseViewport | function | 0x0001a658 |
| RemoveOverlay | function | 0x00011630 |
| ResetRoom | function | 0x00018d00 |
| RestoreGameSlot | function | 0x00006e7c |
| SaveGameSlot | function | 0x0001c454 |
| SeekMODPattern | function | 0x00017768 |
| SetActiveInventory | function | 0x0000ae30 |
| SetButtonPic | function | 0x00018994 |
| SetCharacterClickable | function | 0x0001a104 |
| SetCharacterIdle | function | 0x00017e98 |
| SetCharacterSpeed | function | 0x00019bd8 |
| SetCharacterTransparency | function | 0x00013a10 |
| SetGUIPosition | function | 0x00018410 |
| SetInvItemPic | function | 0x0000a71c |
| SetObjectTransparency | function | 0x000138a0 |
| SetScreenTransition | function | 0x00012ba0 |
| SetSkipSpeech | function | 0x00012c00 |
| SetSliderValue | function | 0x00018710 |
| SetTalkingColor | function | 0x00019cb8 |
| SetTextOverlay | function | 0x0001187c |
| SetViewport | function | 0x0001a62c |
| SetVoiceMode | function | 0x00011cf8 |
| SetWalkBehindBase | function | 0x00017590 |
| StopDialog | function | 0x00018f20 |
| StrFormat | function | 0x0001ac58 |
| StringToInt | function | 0x00014cf4 |
| UpdatePalette | function | 0x00006bcc |
| palette | object | 0x000c5714 |

| removed name | kind | address in 2.07 |
|---|---|---|
| GetPalette | function | 0x00013f9c |
| SetPalette | function | 0x00013f80 |

Ordered registration list (index = position in the registration stream; site = address of the push-address instruction of the triple):

| idx | name | implementation address | kind | site |
|---|---|---|---|---|
| 0 | AddInventory | 0x00015388 | function | 0x01f347 |
| 1 | AnimateObject | 0x00013dd8 | function | 0x01f359 |
| 2 | AreCharactersColliding | 0x000149f0 | function | 0x01f36b |
| 3 | AreCharObjColliding | 0x000145e4 | function | 0x01f37d |
| 4 | AreObjectsColliding | 0x00014290 | function | 0x01f38f |
| 5 | CallGlobalScript | 0x00018e6c | function | 0x01f3a1 |
| 6 | CapturedPrint | 0x00013360 | function | 0x01f3b3 |
| 7 | CaptureScreen | 0x00013274 | function | 0x01f3c5 |
| 8 | CDAudio | 0x0001aa34 | function | 0x01f3d7 |
| 9 | ChangeCharacterView | 0x0001a014 | function | 0x01f3e9 |
| 10 | CreateGraphicOverlay | 0x00011660 | function | 0x01f3fb |
| 11 | CreateTextOverlay | 0x00011734 | function | 0x01f40d |
| 12 | CyclePalette | 0x00019294 | function | 0x01f41f |
| 13 | Debug | 0x0001a7e8 | function | 0x01f431 |
| 14 | DisableCursorMode | 0x0000a8f0 | function | 0x01f443 |
| 15 | DisableHotspot | 0x000174b4 | function | 0x01f455 |
| 16 | DisableInterface | 0x00018b1c | function | 0x01f467 |
| 17 | Display | 0x00012c2c | function | 0x01f479 |
| 18 | DisplayAt | 0x00011a60 | function | 0x01f48b |
| 19 | DisplayMessage | 0x00013084 | function | 0x01f49d |
| 20 | DisplaySpeech | 0x00012cf0 | function | 0x01f4af |
| 21 | DisplaySpeechBackground | 0x000119a0 | function | 0x01f4c1 |
| 22 | EnableCursorMode | 0x0000a798 | function | 0x01f4d3 |
| 23 | EnableHotspot | 0x0001751c | function | 0x01f4e5 |
| 24 | EnableInterface | 0x00018b34 | function | 0x01f4f7 |
| 25 | EndCapture | 0x00013304 | function | 0x01f509 |
| 26 | FaceCharacter | 0x0001a334 | function | 0x01f51b |
| 27 | FaceLocation | 0x0001a1cc | function | 0x01f52d |
| 28 | FadeIn | 0x00019308 | function | 0x01f53f |
| 29 | FadeOut | 0x00007b20 | function | 0x01f551 |
| 30 | FileClose | 0x00017fa0 | function | 0x01f563 |
| 31 | FileOpen | 0x00017f80 | function | 0x01f575 |
| 32 | FileRead | 0x00018028 | function | 0x01f587 |
| 33 | FileReadInt | 0x000180d4 | function | 0x01f599 |
| 34 | FileReadRawChar | 0x00018110 | function | 0x01f5ab |
| 35 | FileReadRawInt | 0x0001812c | function | 0x01f5bd |
| 36 | FileWrite | 0x00017fb4 | function | 0x01f5cf |
| 37 | FileWriteInt | 0x00018084 | function | 0x01f5e1 |
| 38 | FlipScreen | 0x000175fc | function | 0x01f5f3 |
| 39 | FollowCharacter | 0x00017e50 | function | 0x01f605 |
| 40 | FollowCharacterEx | 0x00017dbc | function | 0x01f617 |
| 41 | GetBackgroundFrame | 0x0001a73c | function | 0x01f629 |
| 42 | GetCurrentMusic | 0x000179a8 | function | 0x01f63b |
| 43 | GetCursorMode | 0x00019378 | function | 0x01f64d |
| 44 | GetGameSpeed | 0x00018ee8 | function | 0x01f65f |
| 45 | GetGlobalInt | 0x00012b2c | function | 0x01f671 |
| 46 | GetHotspotAt | 0x000193bc | function | 0x01f683 |
| 47 | GetInvName | 0x00019918 | function | 0x01f695 |
| 48 | GetLanguageString | 0x0001a5d8 | function | 0x01f6a7 |
| 49 | GetLocationName | 0x0001953c | function | 0x01f6b9 |
| 50 | GetLocationType | 0x0001943c | function | 0x01f6cb |
| 51 | GetObjectAt | 0x00016108 | function | 0x01f6dd |
| 52 | GetObjectX | 0x000168e8 | function | 0x01f6ef |
| 53 | GetObjectY | 0x0001694c | function | 0x01f701 |
| 54 | GetPlayerCharacter | 0x00019b40 | function | 0x01f713 |
| 55 | GetSaveSlotDescription | 0x00006eb8 | function | 0x01f725 |
| 56 | GetSliderValue | 0x00018844 | function | 0x01f737 |
| 57 | GetTime | 0x00014d34 | function | 0x01f749 |
| 58 | GetViewportX | 0x0001a668 | function | 0x01f75b |
| 59 | GetViewportY | 0x0001a68c | function | 0x01f76d |
| 60 | GiveScore | 0x0001938c | function | 0x01f77f |
| 61 | InputBox | 0x00017f60 | function | 0x01f791 |
| 62 | InterfaceOff | 0x0001828c | function | 0x01f7a3 |
| 63 | InterfaceOn | 0x0001816c | function | 0x01f7b5 |
| 64 | InventoryScreen | 0x0001ea80 | function | 0x01f7c7 |
| 65 | IsGamePaused | 0x000184d0 | function | 0x01f7d9 |
| 66 | IsMusicPlaying | 0x000176e4 | function | 0x01f7eb |
| 67 | IsObjectAnimating | 0x000169b4 | function | 0x01f7fd |
| 68 | IsSoundPlaying | 0x00015230 | function | 0x01f80f |
| 69 | LoseInventory | 0x000153f4 | function | 0x01f821 |
| 70 | MergeObject | 0x00013fc0 | function | 0x01f833 |
| 71 | MoveCharacter | 0x00019970 | function | 0x01f845 |
| 72 | MoveCharacterBlocking | 0x0001a528 | function | 0x01f857 |
| 73 | MoveCharacterDirect | 0x00019990 | function | 0x01f869 |
| 74 | MoveCharacterStraight | 0x00019a24 | function | 0x01f87b |
| 75 | MoveCharacterToHotspot | 0x0001a47c | function | 0x01f88d |
| 76 | MoveCharacterToObject | 0x0001a3e8 | function | 0x01f89f |
| 77 | MoveObject | 0x00019b00 | function | 0x01f8b1 |
| 78 | MoveObjectDirect | 0x00019b20 | function | 0x01f8c3 |
| 79 | MoveOverlay | 0x00011920 | function | 0x01f8d5 |
| 80 | NewRoom | 0x00018bd4 | function | 0x01f8e7 |
| 81 | NewRoomEx | 0x00018c88 | function | 0x01f8f9 |
| 82 | ObjectOff | 0x00014120 | function | 0x01f90b |
| 83 | ObjectOn | 0x00014194 | function | 0x01f91d |
| 84 | PauseGame | 0x000184ec | function | 0x01f92f |
| 85 | PlayFlic | 0x00014f6c | function | 0x01f941 |
| 86 | PlayMusic | 0x00017a2c | function | 0x01f953 |
| 87 | PlaySound | 0x0001527c | function | 0x01f965 |
| 88 | ProcessClick | 0x00016cfc | function | 0x01f977 |
| 89 | QuitGame | 0x00017f28 | function | 0x01f989 |
| 90 | Random | 0x00019320 | function | 0x01f99b |
| 91 | RefreshMouse | 0x00019344 | function | 0x01f9ad |
| 92 | ReleaseCharacterView | 0x00019eb8 | function | 0x01f9bf |
| 93 | ReleaseViewport | 0x0001a658 | function | 0x01f9d1 |
| 94 | RemoveOverlay | 0x00011630 | function | 0x01f9e3 |
| 95 | RemoveWalkableArea | 0x000173c8 | function | 0x01f9f5 |
| 96 | ResetRoom | 0x00018d00 | function | 0x01fa07 |
| 97 | RestartGame | 0x00006b60 | function | 0x01fa19 |
| 98 | RestoreGameDialog | 0x00006f14 | function | 0x01fa2b |
| 99 | RestoreGameSlot | 0x00006e7c | function | 0x01fa3d |
| 100 | RestoreWalkableArea | 0x00017448 | function | 0x01fa4f |
| 101 | RunDialog | 0x000154d8 | function | 0x01fa61 |
| 102 | SaveGameDialog | 0x00006f8c | function | 0x01fa73 |
| 103 | SaveGameSlot | 0x0001c454 | function | 0x01fa85 |
| 104 | SaveScreenShot | 0x0001346c | function | 0x01fa97 |
| 105 | SeekMODPattern | 0x00017768 | function | 0x01faa9 |
| 106 | SetActiveInventory | 0x0000ae30 | function | 0x01fabb |
| 107 | SetBackgroundFrame | 0x0001a6e4 | function | 0x01facd |
| 108 | SetButtonPic | 0x00018994 | function | 0x01fadf |
| 109 | SetCharacterClickable | 0x0001a104 | function | 0x01faf1 |
| 110 | SetCharacterIdle | 0x00017e98 | function | 0x01fb03 |
| 111 | SetCharacterSpeed | 0x00019bd8 | function | 0x01fb15 |
| 112 | SetCharacterTransparency | 0x00013a10 | function | 0x01fb27 |
| 113 | SetCharacterView | 0x00019dbc | function | 0x01fb39 |
| 114 | SetCursorMode | 0x0000a674 | function | 0x01fb4b |
| 115 | SetDefaultCursor | 0x0000a5cc | function | 0x01fb5d |
| 116 | SetDialogOption | 0x00018fa8 | function | 0x01fb6f |
| 117 | SetGameSpeed | 0x00018ebc | function | 0x01fb81 |
| 118 | SetGlobalInt | 0x00012acc | function | 0x01fb93 |
| 119 | SetGUIPosition | 0x00018410 | function | 0x01fba5 |
| 120 | SetInvItemPic | 0x0000a71c | function | 0x01fbb7 |
| 121 | SetLabelText | 0x00018598 | function | 0x01fbc9 |
| 122 | SetMouseCursor | 0x0000a534 | function | 0x01fbdb |
| 123 | SetMusicMasterVolume | 0x000178f8 | function | 0x01fbed |
| 124 | SetMusicRepeat | 0x000179bc | function | 0x01fbff |
| 125 | SetMusicVolume | 0x00017890 | function | 0x01fc11 |
| 126 | SetObjectFrame | 0x000136a8 | function | 0x01fc23 |
| 127 | SetObjectGraphic | 0x00014210 | function | 0x01fc35 |
| 128 | SetObjectTransparency | 0x000138a0 | function | 0x01fc47 |
| 129 | SetObjectView | 0x000134f4 | function | 0x01fc59 |
| 130 | SetPalRGB | 0x000192cc | function | 0x01fc6b |
| 131 | SetPlayerCharacter | 0x00017d2c | function | 0x01fc7d |
| 132 | SetScreenTransition | 0x00012ba0 | function | 0x01fc8f |
| 133 | SetSkipSpeech | 0x00012c00 | function | 0x01fca1 |
| 134 | SetSliderValue | 0x00018710 | function | 0x01fcb3 |
| 135 | SetSoundVolume | 0x0001796c | function | 0x01fcc5 |
| 136 | SetTalkingColor | 0x00019cb8 | function | 0x01fcd7 |
| 137 | SetTextOverlay | 0x0001187c | function | 0x01fce9 |
| 138 | SetViewport | 0x0001a62c | function | 0x01fcfb |
| 139 | SetVoiceMode | 0x00011cf8 | function | 0x01fd0d |
| 140 | SetWalkBehindBase | 0x00017590 | function | 0x01fd1f |
| 141 | ShakeScreen | 0x000191d0 | function | 0x01fd31 |
| 142 | StopDialog | 0x00018f20 | function | 0x01fd43 |
| 143 | StopMoving | 0x0001a584 | function | 0x01fd55 |
| 144 | StrCat | 0x0001abdc | function | 0x01fd67 |
| 145 | StrComp | 0x00094968 | function | 0x01fd79 |
| 146 | StrCopy | 0x0001ac30 | function | 0x01fd8b |
| 147 | StrFormat | 0x0001ac58 | function | 0x01fd9d |
| 148 | StringToInt | 0x00014cf4 | function | 0x01fdaf |
| 149 | StrLen | 0x00094be0 | function | 0x01fdc1 |
| 150 | UnPauseGame | 0x000184f8 | function | 0x01fdd3 |
| 151 | UpdatePalette | 0x00006bcc | function | 0x01fde5 |
| 152 | Wait | 0x00014cd8 | function | 0x01fdf7 |
| 153 | interface | 0x000b2e28 | object | 0x01fe09 |
| 154 | game | 0x000c52ac | object | 0x01fe1b |
| 155 | gs_globals | 0x000c52c0 | object | 0x01fe2d |
| 156 | mouse | 0x000cf774 | object | 0x01fe3f |
| 157 | palette | 0x000c5714 | object | 0x01fe51 |
| 158 | system | 0x000df77c | object | 0x01fe63 |

### 2.50 - 249 in the cluster (243 functions + 6 data objects) + 2 computed (character, player)

Added relative to 2.20: **96** (95 functions, 1 objects). Removed relative to 2.20: **6** (5 functions, 1 objects).

| added name | kind | address |
|---|---|---|
| AnimateCharacter | function | 0x00023bd0 |
| CallRoomScript | function | 0x0002b584 |
| ChangeCursorGraphic | function | 0x00014084 |
| ChangeCursorHotspot | function | 0x0001411c |
| DisplayAtY | function | 0x000224d4 |
| DisplayMessageAtY | function | 0x00022b84 |
| DisplaySpeechAt | function | 0x00022270 |
| EndCutscene | function | 0x00034198 |
| FileIsEOF | function | 0x00029628 |
| FileWriteRawLine | function | 0x000294f4 |
| GetCharacterAt | function | 0x00026ea4 |
| GetGUIAt | function | 0x000261d8 |
| GetGUIObjectAt | function | 0x00026394 |
| GetMIDIPosition | function | 0x0002811c |
| GetMP3PosMillis | function | 0x000280a8 |
| GetMessageText | function | 0x00022acc |
| GetObjectGraphic | function | 0x0002445c |
| GetTextBoxText | function | 0x00029db8 |
| GetTranslation | function | 0x0000d1ec |
| GetTranslationName | function | 0x0000d2fc |
| GetWalkableAreaAt | function | 0x0002bbac |
| IsButtonDown | function | 0x00014b98 |
| IsGUIOn | function | 0x000264b8 |
| IsInterfaceEnabled | function | 0x0002b1ac |
| IsKeyPressed | function | 0x00014de0 |
| IsMusicVoxAvailable | function | 0x00020d64 |
| IsObjectMoving | function | 0x000271dc |
| IsTimerExpired | function | 0x0002e580 |
| IsTranslationAvailable | function | 0x0000d28c |
| IsVoxAvailable | function | 0x00020d48 |
| ListBoxAdd | function | 0x0002a258 |
| ListBoxClear | function | 0x0002a1fc |
| ListBoxDirList | function | 0x0002a824 |
| ListBoxGetItemText | function | 0x0002a34c |
| ListBoxGetNumItems | function | 0x0002a2f4 |
| ListBoxGetSelected | function | 0x0002a298 |
| ListBoxSaveGameList | function | 0x0002a4b0 |
| ListBoxSetSelected | function | 0x0002a3c4 |
| ListBoxSetTopItem | function | 0x0002a434 |
| MoveCharacterPath | function | 0x0002c4e8 |
| MoveToWalkableArea | function | 0x0000fac8 |
| ParseText | function | 0x00029168 |
| PlayAmbientSound | function | 0x0000c710 |
| PlayMP3File | function | 0x00028438 |
| PlaySpeech | function | 0x00020cb0 |
| PlayVideo | function | 0x00025b18 |
| RawClearScreen | function | 0x00022e4c |
| RawDrawImage | function | 0x00023124 |
| RawDrawLine | function | 0x000231d0 |
| RawDrawTriangle | function | 0x0002329c |
| RawPrint | function | 0x00022eac |
| RawPrintMessageWrapped | function | 0x00022f94 |
| RawRestoreScreen | function | 0x00022de4 |
| RawSaveScreen | function | 0x00022d10 |
| RawSetColor | function | 0x00022e94 |
| RunCharacterInteraction | function | 0x00026f20 |
| RunHotspotInteraction | function | 0x00027548 |
| RunInventoryInteraction | function | 0x00015108 |
| RunObjectInteraction | function | 0x0002685c |
| Said | function | 0x00029188 |
| SaidUnknownWord | function | 0x00028d80 |
| SeekMIDIPosition | function | 0x00028100 |
| SeekMP3PosMillis | function | 0x00028068 |
| SetAreaLightLevel | function | 0x0000f8b4 |
| SetCharacterBaseline | function | 0x00023998 |
| SetCharacterIgnoreLight | function | 0x00028a60 |
| SetCharacterIgnoreWalkbehinds | function | 0x0002cea8 |
| SetCharacterProperty | function | 0x00028b80 |
| SetFrameSound | function | 0x00016ad4 |
| SetGUIBackgroundPic | function | 0x0002aec8 |
| SetInvDimensions | function | 0x000340c0 |
| SetLabelFont | function | 0x0002ab30 |
| SetMouseBounds | function | 0x0000fbe4 |
| SetNextCursorMode | function | 0x00014260 |
| SetNormalFont | function | 0x00020bf8 |
| SetObjectBaseline | function | 0x00023924 |
| SetObjectClickable | function | 0x0002cf98 |
| SetObjectIgnoreWalkbehinds | function | 0x0002d068 |
| SetRestartPoint | function | 0x0002b53c |
| SetSpeechFont | function | 0x00020ba4 |
| SetSpeechStyle | function | 0x00020c64 |
| SetSpeechVolume | function | 0x00020b18 |
| SetTextBoxText | function | 0x00029f6c |
| SetTimer | function | 0x0002e51c |
| StartCutscene | function | 0x00034138 |
| StopAmbientSound | function | 0x0000c61c |
| StopMusic | function | 0x00027edc |
| StrCaseComp | function | 0x00129070 |
| StrGetCharAt | function | 0x00025264 |
| StrToLowerCase | function | 0x0002e6dc |
| StrToUpperCase | function | 0x0002e710 |
| TintScreen | function | 0x0000d714 |
| UpdateInventory | function | 0x000199e0 |
| WaitKey | function | 0x000251d0 |
| WaitMouseKey | function | 0x0002520c |
| savegameindex | object | 0x0018e55c |

| removed name | kind | address in 2.20 |
|---|---|---|
| CallGlobalScript | function | 0x00018e6c |
| CaptureScreen | function | 0x00013274 |
| CapturedPrint | function | 0x00013360 |
| EndCapture | function | 0x00013304 |
| GetLanguageString | function | 0x0001a5d8 |
| interface | object | 0x000b2e28 |

Ordered registration list (index = position in the registration stream; site = address of the push-address instruction of the triple):

| idx | name | implementation address | kind | site |
|---|---|---|---|---|
| 0 | AddInventory | 0x00025e90 | function | 0x034fc7 |
| 1 | AnimateCharacter | 0x00023bd0 | function | 0x034fd9 |
| 2 | AnimateObject | 0x00023ee0 | function | 0x034feb |
| 3 | AreCharactersColliding | 0x00024eb8 | function | 0x034ffd |
| 4 | AreCharObjColliding | 0x00024820 | function | 0x03500f |
| 5 | AreObjectsColliding | 0x000244cc | function | 0x035021 |
| 6 | CallRoomScript | 0x0002b584 | function | 0x035033 |
| 7 | CDAudio | 0x0002e354 | function | 0x035045 |
| 8 | ChangeCharacterView | 0x0002cc90 | function | 0x035057 |
| 9 | ChangeCursorGraphic | 0x00014084 | function | 0x035069 |
| 10 | ChangeCursorHotspot | 0x0001411c | function | 0x03507b |
| 11 | CreateGraphicOverlay | 0x00020314 | function | 0x03508d |
| 12 | CreateTextOverlay | 0x00020408 | function | 0x03509f |
| 13 | CyclePalette | 0x0002b9f0 | function | 0x0350b1 |
| 14 | Debug | 0x0002da24 | function | 0x0350c3 |
| 15 | DisableCursorMode | 0x00014514 | function | 0x0350d5 |
| 16 | DisableHotspot | 0x00027d60 | function | 0x0350e7 |
| 17 | DisableInterface | 0x0002b15c | function | 0x0350f9 |
| 18 | Display | 0x00022584 | function | 0x03510b |
| 19 | DisplayAt | 0x00020738 | function | 0x03511d |
| 20 | DisplayAtY | 0x000224d4 | function | 0x03512f |
| 21 | DisplayMessage | 0x00022cfc | function | 0x035141 |
| 22 | DisplayMessageAtY | 0x00022b84 | function | 0x035153 |
| 23 | DisplaySpeech | 0x000225fc | function | 0x035165 |
| 24 | DisplaySpeechAt | 0x00022270 | function | 0x035177 |
| 25 | DisplaySpeechBackground | 0x0002068c | function | 0x035189 |
| 26 | EnableCursorMode | 0x000143b0 | function | 0x03519b |
| 27 | EnableHotspot | 0x00027dc8 | function | 0x0351ad |
| 28 | EnableInterface | 0x0002b17c | function | 0x0351bf |
| 29 | EndCutscene | 0x00034198 | function | 0x0351d1 |
| 30 | FaceCharacter | 0x0002d464 | function | 0x0351e3 |
| 31 | FaceLocation | 0x0002d130 | function | 0x0351f5 |
| 32 | FadeIn | 0x0002ba64 | function | 0x035207 |
| 33 | FadeOut | 0x0000ea9c | function | 0x035219 |
| 34 | FileClose | 0x00029440 | function | 0x03522b |
| 35 | FileIsEOF | 0x00029628 | function | 0x03523d |
| 36 | FileOpen | 0x000292ec | function | 0x03524f |
| 37 | FileRead | 0x00029580 | function | 0x035261 |
| 38 | FileReadInt | 0x00029730 | function | 0x035273 |
| 39 | FileReadRawChar | 0x000297a8 | function | 0x035285 |
| 40 | FileReadRawInt | 0x00029800 | function | 0x035297 |
| 41 | FileWrite | 0x00029488 | function | 0x0352a9 |
| 42 | FileWriteInt | 0x000296c4 | function | 0x0352bb |
| 43 | FileWriteRawLine | 0x000294f4 | function | 0x0352cd |
| 44 | FlipScreen | 0x00027ea8 | function | 0x0352df |
| 45 | FollowCharacter | 0x00028a10 | function | 0x0352f1 |
| 46 | FollowCharacterEx | 0x0002896c | function | 0x035303 |
| 47 | GetBackgroundFrame | 0x0002d8d4 | function | 0x035315 |
| 48 | GetCharacterAt | 0x00026ea4 | function | 0x035327 |
| 49 | GetCurrentMusic | 0x000283c4 | function | 0x035339 |
| 50 | GetCursorMode | 0x0002bad4 | function | 0x03534b |
| 51 | GetGameSpeed | 0x0002b5f0 | function | 0x03535d |
| 52 | GetGlobalInt | 0x00022370 | function | 0x03536f |
| 53 | GetGUIAt | 0x000261d8 | function | 0x035381 |
| 54 | GetGUIObjectAt | 0x00026394 | function | 0x035393 |
| 55 | GetHotspotAt | 0x0002bb2c | function | 0x0353a5 |
| 56 | GetInvName | 0x0002c20c | function | 0x0353b7 |
| 57 | GetLocationName | 0x0002bd44 | function | 0x0353c9 |
| 58 | GetLocationType | 0x0002bc44 | function | 0x0353db |
| 59 | GetMessageText | 0x00022acc | function | 0x0353ed |
| 60 | GetMIDIPosition | 0x0002811c | function | 0x0353ff |
| 61 | GetMP3PosMillis | 0x000280a8 | function | 0x035411 |
| 62 | GetObjectAt | 0x0002668c | function | 0x035423 |
| 63 | GetObjectGraphic | 0x0002445c | function | 0x035435 |
| 64 | GetObjectX | 0x000270a0 | function | 0x035447 |
| 65 | GetObjectY | 0x00027104 | function | 0x035459 |
| 66 | GetPlayerCharacter | 0x0002c6a0 | function | 0x03546b |
| 67 | GetSaveSlotDescription | 0x0000d9b0 | function | 0x03547d |
| 68 | GetSliderValue | 0x0002ade8 | function | 0x03548f |
| 69 | GetTextBoxText | 0x00029db8 | function | 0x0354a1 |
| 70 | GetTime | 0x000252c0 | function | 0x0354b3 |
| 71 | GetTranslation | 0x0000d1ec | function | 0x0354c5 |
| 72 | GetTranslationName | 0x0000d2fc | function | 0x0354d7 |
| 73 | GetViewportX | 0x0002d7b8 | function | 0x0354e9 |
| 74 | GetViewportY | 0x0002d7dc | function | 0x0354fb |
| 75 | GetWalkableAreaAt | 0x0002bbac | function | 0x03550d |
| 76 | GiveScore | 0x0002bae8 | function | 0x03551f |
| 77 | InputBox | 0x00028ca8 | function | 0x035531 |
| 78 | InterfaceOff | 0x00029998 | function | 0x035543 |
| 79 | InterfaceOn | 0x0002986c | function | 0x035555 |
| 80 | InventoryScreen | 0x000340ac | function | 0x035567 |
| 81 | IsButtonDown | 0x00014b98 | function | 0x035579 |
| 82 | IsGamePaused | 0x00014b4c | function | 0x03558b |
| 83 | IsGUIOn | 0x000264b8 | function | 0x03559d |
| 84 | IsInterfaceEnabled | 0x0002b1ac | function | 0x0355af |
| 85 | IsKeyPressed | 0x00014de0 | function | 0x0355c1 |
| 86 | IsMusicPlaying | 0x00027fa0 | function | 0x0355d3 |
| 87 | IsMusicVoxAvailable | 0x00020d64 | function | 0x0355e5 |
| 88 | IsObjectAnimating | 0x0002716c | function | 0x0355f7 |
| 89 | IsObjectMoving | 0x000271dc | function | 0x035609 |
| 90 | IsSoundPlaying | 0x00016a40 | function | 0x03561b |
| 91 | IsTimerExpired | 0x0002e580 | function | 0x03562d |
| 92 | IsTranslationAvailable | 0x0000d28c | function | 0x03563f |
| 93 | IsVoxAvailable | 0x00020d48 | function | 0x035651 |
| 94 | ListBoxAdd | 0x0002a258 | function | 0x035663 |
| 95 | ListBoxClear | 0x0002a1fc | function | 0x035675 |
| 96 | ListBoxDirList | 0x0002a824 | function | 0x035687 |
| 97 | ListBoxGetItemText | 0x0002a34c | function | 0x035699 |
| 98 | ListBoxGetNumItems | 0x0002a2f4 | function | 0x0356ab |
| 99 | ListBoxGetSelected | 0x0002a298 | function | 0x0356bd |
| 100 | ListBoxSaveGameList | 0x0002a4b0 | function | 0x0356cf |
| 101 | ListBoxSetSelected | 0x0002a3c4 | function | 0x0356e1 |
| 102 | ListBoxSetTopItem | 0x0002a434 | function | 0x0356f3 |
| 103 | LoseInventory | 0x00025f78 | function | 0x035705 |
| 104 | MergeObject | 0x0002418c | function | 0x035717 |
| 105 | MoveCharacter | 0x0002c284 | function | 0x035729 |
| 106 | MoveCharacterBlocking | 0x0002d6a4 | function | 0x03573b |
| 107 | MoveCharacterDirect | 0x0002c2a4 | function | 0x03574d |
| 108 | MoveCharacterPath | 0x0002c4e8 | function | 0x03575f |
| 109 | MoveCharacterStraight | 0x0002c338 | function | 0x035771 |
| 110 | MoveCharacterToHotspot | 0x0002d5c4 | function | 0x035783 |
| 111 | MoveCharacterToObject | 0x0002d528 | function | 0x035795 |
| 112 | MoveObject | 0x0002c660 | function | 0x0357a7 |
| 113 | MoveObjectDirect | 0x0002c680 | function | 0x0357b9 |
| 114 | MoveOverlay | 0x0002060c | function | 0x0357cb |
| 115 | MoveToWalkableArea | 0x0000fac8 | function | 0x0357dd |
| 116 | NewRoom | 0x0002b230 | function | 0x0357ef |
| 117 | NewRoomEx | 0x0002b304 | function | 0x035801 |
| 118 | ObjectOff | 0x000242ec | function | 0x035813 |
| 119 | ObjectOn | 0x00024360 | function | 0x035825 |
| 120 | ParseText | 0x00029168 | function | 0x035837 |
| 121 | PauseGame | 0x00029d18 | function | 0x035849 |
| 122 | PlayAmbientSound | 0x0000c710 | function | 0x03585b |
| 123 | PlayFlic | 0x00025694 | function | 0x03586d |
| 124 | PlayMP3File | 0x00028438 | function | 0x03587f |
| 125 | PlayMusic | 0x000285b0 | function | 0x035891 |
| 126 | PlaySound | 0x00025c90 | function | 0x0358a3 |
| 127 | PlaySpeech | 0x00020cb0 | function | 0x0358b5 |
| 128 | PlayVideo | 0x00025b18 | function | 0x0358c7 |
| 129 | ProcessClick | 0x000276c0 | function | 0x0358d9 |
| 130 | QuitGame | 0x00028c70 | function | 0x0358eb |
| 131 | Random | 0x0002ba7c | function | 0x0358fd |
| 132 | RawClearScreen | 0x00022e4c | function | 0x03590f |
| 133 | RawDrawImage | 0x00023124 | function | 0x035921 |
| 134 | RawDrawLine | 0x000231d0 | function | 0x035933 |
| 135 | RawDrawTriangle | 0x0002329c | function | 0x035945 |
| 136 | RawPrint | 0x00022eac | function | 0x035957 |
| 137 | RawPrintMessageWrapped | 0x00022f94 | function | 0x035969 |
| 138 | RawRestoreScreen | 0x00022de4 | function | 0x03597b |
| 139 | RawSaveScreen | 0x00022d10 | function | 0x03598d |
| 140 | RawSetColor | 0x00022e94 | function | 0x03599f |
| 141 | RefreshMouse | 0x0002baa0 | function | 0x0359b1 |
| 142 | ReleaseCharacterView | 0x0002c9e8 | function | 0x0359c3 |
| 143 | ReleaseViewport | 0x0002d7a8 | function | 0x0359d5 |
| 144 | RemoveOverlay | 0x000202e4 | function | 0x0359e7 |
| 145 | RemoveWalkableArea | 0x00027c74 | function | 0x0359f9 |
| 146 | ResetRoom | 0x0002b37c | function | 0x035a0b |
| 147 | RestartGame | 0x0000cae4 | function | 0x035a1d |
| 148 | RestoreGameDialog | 0x0000da28 | function | 0x035a2f |
| 149 | RestoreGameSlot | 0x0000d974 | function | 0x035a41 |
| 150 | RestoreWalkableArea | 0x00027cf4 | function | 0x035a53 |
| 151 | RunCharacterInteraction | 0x00026f20 | function | 0x035a65 |
| 152 | RunDialog | 0x00026170 | function | 0x035a77 |
| 153 | RunHotspotInteraction | 0x00027548 | function | 0x035a89 |
| 154 | RunInventoryInteraction | 0x00015108 | function | 0x035a9b |
| 155 | RunObjectInteraction | 0x0002685c | function | 0x035aad |
| 156 | Said | 0x00029188 | function | 0x035abf |
| 157 | SaidUnknownWord | 0x00028d80 | function | 0x035ad1 |
| 158 | SaveGameDialog | 0x0000dab8 | function | 0x035ae3 |
| 159 | SaveGameSlot | 0x00030ea4 | function | 0x035af5 |
| 160 | SaveScreenShot | 0x00023340 | function | 0x035b07 |
| 161 | SeekMIDIPosition | 0x00028100 | function | 0x035b19 |
| 162 | SeekMODPattern | 0x00028040 | function | 0x035b2b |
| 163 | SeekMP3PosMillis | 0x00028068 | function | 0x035b3d |
| 164 | SetActiveInventory | 0x00014aa0 | function | 0x035b4f |
| 165 | SetAreaLightLevel | 0x0000f8b4 | function | 0x035b61 |
| 166 | SetBackgroundFrame | 0x0002d874 | function | 0x035b73 |
| 167 | SetButtonPic | 0x0002afbc | function | 0x035b85 |
| 168 | SetCharacterBaseline | 0x00023998 | function | 0x035b97 |
| 169 | SetCharacterClickable | 0x0002cdb0 | function | 0x035ba9 |
| 170 | SetCharacterIdle | 0x00014ca4 | function | 0x035bbb |
| 171 | SetCharacterIgnoreLight | 0x00028a60 | function | 0x035bcd |
| 172 | SetCharacterIgnoreWalkbehinds | 0x0002cea8 | function | 0x035bdf |
| 173 | SetCharacterProperty | 0x00028b80 | function | 0x035bf1 |
| 174 | SetCharacterSpeed | 0x0002c738 | function | 0x035c03 |
| 175 | SetCharacterTransparency | 0x00023a58 | function | 0x035c15 |
| 176 | SetCharacterView | 0x0002c89c | function | 0x035c27 |
| 177 | SetCursorMode | 0x00014280 | function | 0x035c39 |
| 178 | SetDefaultCursor | 0x00014044 | function | 0x035c4b |
| 179 | SetDialogOption | 0x0002b6b0 | function | 0x035c5d |
| 180 | SetFrameSound | 0x00016ad4 | function | 0x035c6f |
| 181 | SetGameSpeed | 0x0002b5c4 | function | 0x035c81 |
| 182 | SetGlobalInt | 0x0002230c | function | 0x035c93 |
| 183 | SetGUIBackgroundPic | 0x0002aec8 | function | 0x035ca5 |
| 184 | SetGUIPosition | 0x00029c48 | function | 0x035cb7 |
| 185 | SetInvItemPic | 0x00014334 | function | 0x035cc9 |
| 186 | SetInvDimensions | 0x000340c0 | function | 0x035cdb |
| 187 | SetLabelFont | 0x0002ab30 | function | 0x035ced |
| 188 | SetLabelText | 0x0002a940 | function | 0x035cff |
| 189 | SetMouseBounds | 0x0000fbe4 | function | 0x035d11 |
| 190 | SetMouseCursor | 0x00013dec | function | 0x035d23 |
| 191 | SetMusicMasterVolume | 0x000282e0 | function | 0x035d35 |
| 192 | SetMusicRepeat | 0x000283d8 | function | 0x035d47 |
| 193 | SetMusicVolume | 0x00028274 | function | 0x035d59 |
| 194 | SetNextCursorMode | 0x00014260 | function | 0x035d6b |
| 195 | SetNormalFont | 0x00020bf8 | function | 0x035d7d |
| 196 | SetObjectBaseline | 0x00023924 | function | 0x035d8f |
| 197 | SetObjectClickable | 0x0002cf98 | function | 0x035da1 |
| 198 | SetObjectFrame | 0x000235a8 | function | 0x035db3 |
| 199 | SetObjectGraphic | 0x000243dc | function | 0x035dc5 |
| 200 | SetObjectIgnoreWalkbehinds | 0x0002d068 | function | 0x035dd7 |
| 201 | SetObjectTransparency | 0x000237bc | function | 0x035de9 |
| 202 | SetObjectView | 0x000233f0 | function | 0x035dfb |
| 203 | SetPalRGB | 0x0002ba28 | function | 0x035e0d |
| 204 | SetPlayerCharacter | 0x000288bc | function | 0x035e1f |
| 205 | SetRestartPoint | 0x0002b53c | function | 0x035e31 |
| 206 | SetScreenTransition | 0x000223e8 | function | 0x035e43 |
| 207 | SetSkipSpeech | 0x0002244c | function | 0x035e55 |
| 208 | SetSliderValue | 0x0002acac | function | 0x035e67 |
| 209 | SetSoundVolume | 0x00028354 | function | 0x035e79 |
| 210 | SetSpeechFont | 0x00020ba4 | function | 0x035e8b |
| 211 | SetSpeechStyle | 0x00020c64 | function | 0x035e9d |
| 212 | SetSpeechVolume | 0x00020b18 | function | 0x035eaf |
| 213 | SetTalkingColor | 0x0002c7fc | function | 0x035ec1 |
| 214 | SetTextBoxText | 0x00029f6c | function | 0x035ed3 |
| 215 | SetTextOverlay | 0x0002055c | function | 0x035ee5 |
| 216 | SetTimer | 0x0002e51c | function | 0x035ef7 |
| 217 | SetViewport | 0x0002d774 | function | 0x035f09 |
| 218 | SetVoiceMode | 0x00020cf8 | function | 0x035f1b |
| 219 | SetWalkBehindBase | 0x00027e3c | function | 0x035f2d |
| 220 | ShakeScreen | 0x0002b918 | function | 0x035f3f |
| 221 | StartCutscene | 0x00034138 | function | 0x035f51 |
| 222 | StopAmbientSound | 0x0000c61c | function | 0x035f63 |
| 223 | StopDialog | 0x0002b628 | function | 0x035f75 |
| 224 | StopMoving | 0x0002d728 | function | 0x035f87 |
| 225 | StopMusic | 0x00027edc | function | 0x035f99 |
| 226 | StrCat | 0x0002e640 | function | 0x035fab |
| 227 | StrCaseComp | 0x00129070 | function | 0x035fbd |
| 228 | StrComp | 0x00127bc0 | function | 0x035fcf |
| 229 | StrCopy | 0x0002e6a4 | function | 0x035fe1 |
| 230 | StrFormat | 0x0002e744 | function | 0x035ff3 |
| 231 | StrGetCharAt | 0x00025264 | function | 0x036005 |
| 232 | StringToInt | 0x00025248 | function | 0x036017 |
| 233 | StrLen | 0x00127bf0 | function | 0x036029 |
| 234 | StrToLowerCase | 0x0002e6dc | function | 0x03603b |
| 235 | StrToUpperCase | 0x0002e710 | function | 0x03604d |
| 236 | TintScreen | 0x0000d714 | function | 0x03605f |
| 237 | UnPauseGame | 0x00029d24 | function | 0x036071 |
| 238 | UpdateInventory | 0x000199e0 | function | 0x036083 |
| 239 | UpdatePalette | 0x0000cb50 | function | 0x036095 |
| 240 | Wait | 0x000251ac | function | 0x0360a7 |
| 241 | WaitKey | 0x000251d0 | function | 0x0360b9 |
| 242 | WaitMouseKey | 0x0002520c | function | 0x0360cb |
| 243 | game | 0x0018d820 | object | 0x0360dd |
| 244 | gs_globals | 0x0018d834 | object | 0x0360ef |
| 245 | mouse | 0x0018ea10 | object | 0x036101 |
| 246 | palette | 0x0018e5a4 | object | 0x036113 |
| 247 | system | 0x0019ea18 | object | 0x036125 |
| 248 | savegameindex | 0x0018e55c | object | 0x036137 |
## 5. Auxiliary scAdd registrations outside setup_script_exports

Every call to `scAdd_External_Symbol` in each image was enumerated (last column of the table in section 0), not just the export-setup run. The remainder are:

| version | calls to scAdd | in setup_script_exports | auxiliary sc* | auxiliary string.*/vector.* | auxiliary QG* | unclassified |
|---|---|---|---|---|---|---|
| 2.05 | 157 | 77 | 27 | 50 | 0 | 0 |
| 2.06 | 164 | 84 | 27 | 50 | 0 | 0 |
| 2.07 | 180 | 100 | 27 | 50 | 0 | 0 |
| 2.20 | 161 | 159 | 0 | 0 | 0 | 0 |
| 2.50 | 255 | 249 | 0 | 0 | 4 | 0 |

Arithmetic check: 2.05 157 = 77 + 27 + 50 + 2 (character, player) + 1 unnamed call; 2.06 164 = 84 + 27 + 50 + 2 + 1;
2.07 180 = 100 + 27 + 50 + 2 + 1; 2.20 161 = 159 + 2; 2.50 255 = 249 + 4 + 2. The single unnamed call in each of
2.05-2.07 is at the thunk 0x6db4c (2.05) / 0x6ec74 (2.06) / 0x71290 (2.07), a 2-instruction wrapper that forwards
its two arguments to scAdd; it has no callers in the image, so no registration is hidden behind it.

The 27 `sc*` names (script-instance API) and the 50 `string.*`/`vector.*` names (C++ type methods) are the
same lists, in the same order, in 2.05, 2.06 and 2.07; the string names themselves are absent from the
2.20 and 2.50 images, so those sets were removed outright (not just unregistered).

### 2.05: 27 sc* registrations (identical in 2.05, 2.06, 2.07)

| # | name | address | site |
|---|---|---|---|
| 0 | scKill_My_Forked_Instances | 0x0006e750 | 0x06d201 |
| 1 | scKill_Forked | 0x0006decc | 0x06d210 |
| 2 | scGet_Forked_Status | 0x0006e6e8 | 0x06d21f |
| 3 | scGet_Actual_Priority | 0x00076ff0 | 0x06d231 |
| 4 | scCreate_Instance | 0x0006d5b8 | 0x075006 |
| 5 | scFork_Instance | 0x0006dc84 | 0x075015 |
| 6 | scFree_Instance | 0x0006e09c | 0x075024 |
| 7 | scCompile_File | 0x00092e14 | 0x075036 |
| 8 | scCompile_Text | 0x00092e6c | 0x075045 |
| 9 | scLoad_Script | 0x0006d310 | 0x075054 |
| 10 | scGet_This | 0x0006d308 | 0x075063 |
| 11 | scGet_Forked | 0x0006e65c | 0x075075 |
| 12 | scGet_Actual_Forked | 0x0006e6bc | 0x075084 |
| 13 | scPause_Instance | 0x0006e5e0 | 0x075093 |
| 14 | scKill_Instance | 0x0006e604 | 0x0750a2 |
| 15 | scKill_Forked_Instances | 0x0006dd90 | 0x0750b4 |
| 16 | scGet_Script_Size | 0x0006d3b0 | 0x0750c3 |
| 17 | scStart_Instance | 0x0006d8c0 | 0x0750d2 |
| 18 | scCall_Instance | 0x0006d930 | 0x0750e1 |
| 19 | scVCall_Instance | 0x0006e234 | 0x0750f3 |
| 20 | scGet_Symbol | 0x0006da58 | 0x075102 |
| 21 | scLaunch_Instance | 0x0006db88 | 0x075111 |
| 22 | scSet_Priority | 0x00076fcc | 0x075120 |
| 23 | scGet_Priority | 0x00076fdc | 0x075132 |
| 24 | scGet_Title | 0x0006d3c8 | 0x075141 |
| 25 | scGet_Author | 0x0006d484 | 0x075150 |
| 26 | scGet_Instance_Title | 0x0006d08c | 0x07515f |

### 2.05: 50 string.* / vector.* registrations (identical in 2.05, 2.06, 2.07)

| # | name | address | site |
|---|---|---|---|
| 0 | string.string | 0x0007648c | 0x07615a |
| 1 | string.string_SZ | 0x00076468 | 0x076169 |
| 2 | string.string_I | 0x000764e0 | 0x076178 |
| 3 | string.~string | 0x00076520 | 0x07618a |
| 4 | string.length | 0x000769cc | 0x076199 |
| 5 | string.operator=(int) | 0x00076498 | 0x0761a8 |
| 6 | string.stringCC | 0x0007653c | 0x0761b7 |
| 7 | string.operator= | 0x00076560 | 0x0761c9 |
| 8 | string.operator=(char*) | 0x00076594 | 0x0761d8 |
| 9 | string.operator+ | 0x000765d4 | 0x0761e7 |
| 10 | string.operator+(char*) | 0x00076648 | 0x0761f6 |
| 11 | string.sub | 0x000766b0 | 0x076208 |
| 12 | string.operator() | 0x000766b0 | 0x076217 |
| 13 | string.cmp | 0x0007674c | 0x076226 |
| 14 | string.operator== | 0x00076778 | 0x076235 |
| 15 | string.operator!= | 0x00076b48 | 0x076247 |
| 16 | string.operator==(char*) | 0x000767b0 | 0x076256 |
| 17 | string.operator> | 0x000767d0 | 0x076265 |
| 18 | string.operator< | 0x00076808 | 0x076274 |
| 19 | string.operator>= | 0x00076838 | 0x076286 |
| 20 | string.operator<= | 0x00076868 | 0x076295 |
| 21 | string.del | 0x000768a0 | 0x0762a4 |
| 22 | string.insert | 0x000768f8 | 0x0762b3 |
| 23 | string.find | 0x000769a4 | 0x0762c5 |
| 24 | string.replace | 0x00075bdc | 0x0762d4 |
| 25 | string.operator+= | 0x000769f8 | 0x0762e3 |
| 26 | string.operator+=(char*) | 0x00076a78 | 0x0762f2 |
| 27 | string.toInt | 0x00076af8 | 0x076304 |
| 28 | string.operator(int) | 0x00076af8 | 0x076313 |
| 29 | string.operator[] | 0x00076b14 | 0x076322 |
| 30 | string.reconstruct | 0x00076b44 | 0x076331 |
| 31 | vector.vectorVOID | 0x00076b80 | 0x076343 |
| 32 | vector.vector | 0x00076bb0 | 0x076352 |
| 33 | vector.vectorCC | 0x00076bd8 | 0x076361 |
| 34 | vector.~vector | 0x00076bd4 | 0x076370 |
| 35 | vector.operator= | 0x00076bd8 | 0x076382 |
| 36 | vector.operator+ | 0x00076bf0 | 0x076391 |
| 37 | vector.operator- | 0x00076c48 | 0x0763a0 |
| 38 | vector.operator* | 0x00076ca0 | 0x0763af |
| 39 | vector.operator+= | 0x00076d00 | 0x0763c1 |
| 40 | vector.operator-= | 0x00076d24 | 0x0763d0 |
| 41 | vector.operator*= | 0x00076d48 | 0x0763df |
| 42 | vector.operator== | 0x00076db0 | 0x0763ee |
| 43 | vector.operator!= | 0x00076e00 | 0x076400 |
| 44 | vector.operator< | 0x00076e54 | 0x07640f |
| 45 | vector.operator> | 0x00076ea0 | 0x07641e |
| 46 | vector.operator<= | 0x00076ee4 | 0x07642d |
| 47 | vector.operator>= | 0x00076f2c | 0x07643f |
| 48 | vector.normalize | 0x00076f90 | 0x07644e |
| 49 | vector.length | 0x00076f74 | 0x07645d |

### 2.20: no auxiliary registrations

2.20 has exactly two scAdd calls outside the export-setup run: the computed `character` (site 0x0104dd) and
`player` (site 0x010510) registrations.

### 2.50: 4 QG* registrations

| # | name | address | site |
|---|---|---|---|
| 0 | QGImport | 0x000419f0 | 0x04210d |
| 1 | qgstats | 0x001be0b4 | 0x04211f |
| 2 | QG2Export | 0x00041e3c | 0x042131 |
| 3 | qg2stats | 0x001f4438 | 0x042143 |

## 6. Validation, and what could not be established

Byte-presence validation: for every one of the 669 emitted names, `name + 0x00` occurs in the image the name was read from (`name_in_binary` true in the JSON), and the JSON carries the full presence matrix
(`name_presence_matrix`, columns in the order 2.05, 2.06, 2.07, 2.20, 2.50) so any claim can be re-tested.

Byte presence is necessary but **not** sufficient - it does not mean "registered". Two cases in this chain
show why:

* `interface` is a registration in 2.05, 2.06, 2.07 and 2.20, and **not** in 2.50, yet the string `interface\0`
  still exists in the 2.50 image (VMA 0x147ac and 0xa5531) - no instruction in 2.50 references either address,
  so nothing registers it. A grep-only test would wrongly report it as present in 2.50.
* `GetPalette` / `SetPalette` are registered in 2.05-2.07 and gone from 2.20 onward; their strings are absent
  from both the 2.20 and 2.50 images, so no ambiguity there.

Could not be established (stated, not guessed):

1. **Runtime address of `character` and `player`.** They are computed at init (`mov eax, ds:G; push eax`), so
   only the holding global is given (section 3). The registered value is whatever that global holds at that
   moment; the binary never stores a static address for them.
2. **Semantics/visibility of the auxiliary sets.** The 27 `sc*`, 50 `string.*`/`vector.*` and 4 `QG*` names
   go through the same `scAdd_External_Symbol` call, but they are registered from other routines and their
   purpose is not established here. They are kept out of the 2.05-2.50 export counts.
3. **Which module owns the 2.50 `QG*` names** (`QGImport`, `qgstats`, `QG2Export`, `qg2stats`, sites 0x4210d..
   0x42143). Only the registration and the addresses (0x419f0, 0x1be0b4, 0x41e3c, 0x1f4438) are measured.
4. **Why the dead `interface` string is still in 2.50**; no code reference exists, so this is a data leftover
   but its origin was not investigated.
5. **Whether any export could be registered through a path other than scAdd_External_Symbol.** Every direct
   call to scAdd in all five images was enumerated and accounted for (section 5); a forwarding thunk exists in
   2.05-2.07 and has no callers. No other registration path was observed.

Names: every name in this document is read from the image itself (the pushed string pointer). No name was
carried over from a report, a symbol file, or a source tree.

## 7. Claims in the three existing DELTA.md reports contradicted by these measurements

### 7.1 /workspace/work/ags207/DELTA.md

Agrees with the measurement: 2.06 = 84 registrations (79 functions + 5 objects), 2.07 = 100 (95 + 5);
16 added (all functions), 0 removed; all 100 rows (idx, site, address, name) match; the 84 common names keep
their relative order; the 5 object exports are `interface, game, gs_globals, mouse, system`; `character` and
`player` are registered elsewhere in both versions.

Contradicted:

| # | claim (location) | measurement | evidence |
|---|---|---|---|
| 1 | section 3.1: "2.06 runs 0x18183 -> 0x186eb (84 entries)" | the 84 entries of 2.06 run 0x18183 -> **0x18759** (last entry `system`); 0x186eb is not a registration site of 2.06 at all | stride 0x12 over 84 entries: 0x18183 + 83*0x12 = 0x18759; the 2.06 entry at 0x186eb is absent from the decoded stream (section 4, 2.06 table, idx 83) |

No other claim about the export table in this report is contradicted; the 16 "NEW" names match the measured
2.06 -> 2.07 added set exactly.

### 7.2 /workspace/work/ags220/DELTA.md

Agrees with the measurement: the 159-row table in section 3.1 matches in order, names and all 159 addresses
(the report quotes the call site, which is my push-site + 10); 2.20 makes 161 scAdd registrations = 159 +
`character` + `player`; the two removals relative to 2.06 (`GetPalette`, `SetPalette`) are real.

Contradicted:

| # | claim (location) | measurement | evidence |
|---|---|---|---|
| 1 | section 3: "2.06 and 2.07 export lists are **identical** (86 names, diff clean)" | 2.06 has 84 registrations (86 with `character`+`player`); 2.07 has 100 (102 with them); 16 names are registered in 2.07 and not in 2.06, none the other way | 2.07 cluster 0x19183..0x19879, 100 triples calling scAdd 0x71b00; 2.06 cluster 0x18183..0x18759, 84 triples calling scAdd 0x6f4e4; the 16 are the added set in section 4 (2.07) |
| 2 | section 3: "Counting: 86 - 2 removed + 77 added = 161" | the total 161 and the 2 removals are right, the baseline is not: correct is 102 - 2 + 61 = 161 | 2.07 has 102 named registrations (100 + character, player); 2.07 -> 2.20 adds 61 (60 functions + `palette`) |
| 3 | section 3.1: 77 entries marked **NEW** | 16 of the 77 are 2.07 exports, not 2.20 additions: ChangeCharacterView, FileReadInt, FileWriteInt, GetCurrentMusic, LoseInventory, MoveCharacterDirect, PauseGame, RemoveWalkableArea, RestoreWalkableArea, SetLabelText, SetMusicMasterVolume, SetMusicRepeat, SetMusicVolume, SetSoundVolume, ShakeScreen, UnPauseGame. Only 61 of the 77 are new in 2.20 (60 functions + the object `palette`) | each of the 16 is a registration in the 2.07 cluster and absent from the 2.06 cluster; each is byte-present in ags-207/ac.coff and byte-absent in ags-206/ac.coff (presence matrix in the JSON) |

Note that the 16 names above are exactly the 16 in the 2.07 report newest list, so the two reports disagree with
each other and the 2.06/2.07 measurement resolves it in favour of the 2.07 report.

### 7.3 /workspace/work/ags250/DELTA.md

Agrees with the measurement: cluster 0x34FC7..0x36137 with 249 registrations; all 249 rows match in name,
address and order; the 6 data symbols (`game, gs_globals, mouse, palette, system, savegameindex`) match; the
2.06 baseline figures (84 entries, 0x18183..0x18759, game 0xc24e8 at 0x18723, gs_globals 0xc24fc at 0x18735)
match. Its 172 "NEW" set is exactly the measured set difference 2.50 minus 2.06 (172 names).

Contradicted (as a statement about the chain):

| # | claim (location) | measurement | evidence |
|---|---|---|---|
| 1 | header / section 3: "**172** new exports" (labelled NEW where NEW = not present in the 2.06 export table) | relative to the previous version in the chain (2.20) 2.50 adds **96** (95 functions + `savegameindex`) and removes **6** (CallGlobalScript, CaptureScreen, CapturedPrint, EndCapture, GetLanguageString, `interface`). The 172 figure counts 76 names already added in 2.20 (16 of which came in 2.07) as new in 2.50 | 2.20 / 2.50 tables in section 4; diff 2.20 -> 2.50; set arithmetic 2.06 -> 2.50 = +172 / -7 |
| 2 | the NEW/same legend compares every row against 2.06 | internally consistent with its own legend, but 2.06 is two releases before 2.50; consequently the NEW column marks 16 names that are 2.07 exports and 60 further names that are 2.20 exports | same as above; the 16 are named in 7.2 #3 |
| 3 | the report never states the removals | 2.50 drops 7 names relative to 2.06 (CaptureScreen, CapturedPrint, EndCapture, GetLanguageString, GetPalette, SetPalette, interface) and 6 relative to 2.20 (the same list minus GetPalette and SetPalette, which 2.20 had already dropped) | diff 2.20 -> 2.50 removed_set in the JSON; set difference 2.06 minus 2.50 |

### 7.4 A cross-report inconsistency (no single report to blame)

The 2.20 report counts its table plus `character`/`player` (161); the 2.07 report counts its table plus the 5
object exports but leaves `character`/`player` out (100); the 2.50 report counts its table only (249). The
comparable numbers for the chain are 77 / 84 / 100 / 159 / 249 for the setup_script_exports cluster and
79 / 86 / 102 / 161 / 251 including the two computed registrations.
