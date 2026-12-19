# AGS 2.06 - measured deltas against 2.05

Sources: `ags206/DOCS/CHANGES.TXT` (quoted in `version_deltas.md`), the 2.06
image in `ags206/orig/ac.coff`, and the transfer report for 2.05 -> 2.06.

## Script exports (measured from the binary)

2.05 registers 79 names, 2.06 registers 86.  The seven additions were located
by their position in the image (`tools/export_table.py`), which reproduces the
order of `setup_script_exports()`:

| new export            | inserted after      | before            |
|-----------------------|---------------------|-------------------|
| AreCharObjColliding   | AnimateObject       | AreObjectsColliding |
| DisableInterface      | DisableCursorMode   | Display           |
| EnableInterface       | EnableCursorMode    | EndCapture        |
| GetGlobalInt          | GetCursorMode       | GetInvName        |
| SetBackgroundFrame    | SaveScreenShot      | SetCharacterView  |
| SetGlobalInt          | SetGameSpeed        | SetMouseCursor    |
| Wait                  | StrLen              | interface         |

The full measured order is in `ags206/orig/ac_exports.txt`.

## Reference implementations (AGS 3.2.1 source, for intent only)

* `AreCharObjColliding` - validates character and object, then a collision
  test; the 2.05 analogue is `AreObjectsColliding` (`ac.cpp`).
* `Wait` - the modern engine calls it `scrWait`: it requires at least one loop,
  stores a counter, clears the key-skip flag and runs the main cycle until the
  counter expires.
* `DisableInterface` / `EnableInterface` - increment/decrement a
  disabled-interface counter, request a GUI update and switch the cursor.
* `SetBackgroundFrame` - validates the frame against the room's scene count,
  locks the background frame, and calls the frame-change handler.
* `SetGlobalInt` / `GetGlobalInt` - bounds-check against the global-variable
  count and read/write the script globals array.

These are 2011 implementations; the 2.06 originals must be matched against the
image before they can be considered reconstructed.

## Functions that changed

The transfer classified the 348 known 2.05 functions as:

* 236 identical instruction sequences (addresses moved only)
* 17 identical but ambiguous (several candidates)
* 44 modified (paired with their 2.06 counterpart by similarity)
* 51 not matched - these need fresh reverse engineering

## Other documented changes

Character numbers (object number = character + 100), maximum characters
15 -> 50, the 'Enters screen after fade-in' event, the instant room-change
option, 320x240 and 640x480 letterbox modes, and WAV background music.
