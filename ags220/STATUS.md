## AGS 2.20 status

| Stage | State |
|---|---|
| RE | partial: GameState (0x468) and the 161 script exports measured; GameStruct head and the SCOM3/AGSScript runtime NOT derived |
| SR | partial: ags206 baseline + the measured 2.07/2.20 deltas (see README.md) |
| IM | not started (nothing instruction-matched) |

Measured export chain for this version (from /workspace/research/export_chain.md):

| version | named registrations | functions | data objects | + character/player |
|---|---|---|---|---|
| 2.20 | 161 | 153 | 6 | 2 |

- Added since 2.07: 61 (60 functions + `palette`); removed: 2 (`GetPalette`, `SetPalette`).
- Struct sizes verified statically (g++ -m32 + static_assert): GameState 0x468,
  GameStruct 0xBF84, InterfaceElement 0x184, InventoryItemInfo 0x14,
  CharacterInfo 0x140.
- The tree does not build: the SCOM3/AGSScript rewrite and several 2.20
  callee signatures are not reconstructed.
