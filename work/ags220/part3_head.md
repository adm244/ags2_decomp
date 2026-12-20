## 3. Script export table, 2.20, in registration order, diffed against 2.06 / 2.07

2.06 and 2.07 export lists are **identical** (86 names, `diff` clean). 2.20 registers **161**
names: the 159-entry table below, plus `character` and `player` which are registered
earlier in the same init routine from computed pointers (0x104dd / 0x10510, see §1).
Counting: 86 - 2 removed + 77 added = 161.

Name strings came from the pointer pushed right before each `call 0x2d9e0`
(`scAdd_External_Symbol`); the registration *order* is the ascending site address.

### 3.1 Full table (registration order)

| idx | name | impl | registration site | vs 2.06/2.07 |
|---|---|---|---|---|
| — | `character` | value of `game.chars` (0xb5264) | 0x104dd | in 2.06 |
| — | `player` | 0xcf770 = `&game.chars[game.playercharacter]` | 0x10510 | in 2.06 |
| 1 | `AddInventory` | 0x15388 | 0x1f351 | same |
| 2 | `AnimateObject` | 0x13dd8 | 0x1f363 | same |
| 3 | `AreCharactersColliding` | 0x149f0 | 0x1f375 | **NEW** |
| 4 | `AreCharObjColliding` | 0x145e4 | 0x1f387 | same |
| 5 | `AreObjectsColliding` | 0x14290 | 0x1f399 | same |
| 6 | `CallGlobalScript` | 0x18e6c | 0x1f3ab | **NEW** |
| 7 | `CapturedPrint` | 0x13360 | 0x1f3bd | same |
| 8 | `CaptureScreen` | 0x13274 | 0x1f3cf | same |
| 9 | `CDAudio` | 0x1aa34 | 0x1f3e1 | same |
| 10 | `ChangeCharacterView` | 0x1a014 | 0x1f3f3 | **NEW** |
| 11 | `CreateGraphicOverlay` | 0x11660 | 0x1f405 | **NEW** |
| 12 | `CreateTextOverlay` | 0x11734 | 0x1f417 | **NEW** |
| 13 | `CyclePalette` | 0x19294 | 0x1f429 | same |
| 14 | `Debug` | 0x1a7e8 | 0x1f43b | same |
| 15 | `DisableCursorMode` | 0xa8f0 | 0x1f44d | same |
| 16 | `DisableHotspot` | 0x174b4 | 0x1f45f | **NEW** |
| 17 | `DisableInterface` | 0x18b1c | 0x1f471 | same |
| 18 | `Display` | 0x12c2c | 0x1f483 | same |
| 19 | `DisplayAt` | 0x11a60 | 0x1f495 | same |
| 20 | `DisplayMessage` | 0x13084 | 0x1f4a7 | same |
| 21 | `DisplaySpeech` | 0x12cf0 | 0x1f4b9 | same |
| 22 | `DisplaySpeechBackground` | 0x119a0 | 0x1f4cb | **NEW** |
| 23 | `EnableCursorMode` | 0xa798 | 0x1f4dd | same |
| 24 | `EnableHotspot` | 0x1751c | 0x1f4ef | **NEW** |
| 25 | `EnableInterface` | 0x18b34 | 0x1f501 | same |
| 26 | `EndCapture` | 0x13304 | 0x1f513 | same |
| 27 | `FaceCharacter` | 0x1a334 | 0x1f525 | same |
| 28 | `FaceLocation` | 0x1a1cc | 0x1f537 | same |
| 29 | `FadeIn` | 0x19308 | 0x1f549 | same |
| 30 | `FadeOut` | 0x7b20 | 0x1f55b | same |
| 31 | `FileClose` | 0x17fa0 | 0x1f56d | same |
| 32 | `FileOpen` | 0x17f80 | 0x1f57f | same |
| 33 | `FileRead` | 0x18028 | 0x1f591 | same |
| 34 | `FileReadInt` | 0x180d4 | 0x1f5a3 | **NEW** |
| 35 | `FileReadRawChar` | 0x18110 | 0x1f5b5 | **NEW** |
| 36 | `FileReadRawInt` | 0x1812c | 0x1f5c7 | **NEW** |
| 37 | `FileWrite` | 0x17fb4 | 0x1f5d9 | same |
| 38 | `FileWriteInt` | 0x18084 | 0x1f5eb | **NEW** |
| 39 | `FlipScreen` | 0x175fc | 0x1f5fd | **NEW** |
| 40 | `FollowCharacter` | 0x17e50 | 0x1f60f | **NEW** |
| 41 | `FollowCharacterEx` | 0x17dbc | 0x1f621 | **NEW** |
| 42 | `GetBackgroundFrame` | 0x1a73c | 0x1f633 | **NEW** |
| 43 | `GetCurrentMusic` | 0x179a8 | 0x1f645 | **NEW** |
| 44 | `GetCursorMode` | 0x19378 | 0x1f657 | same |
| 45 | `GetGameSpeed` | 0x18ee8 | 0x1f669 | **NEW** |
| 46 | `GetGlobalInt` | 0x12b2c | 0x1f67b | same |
| 47 | `GetHotspotAt` | 0x193bc | 0x1f68d | **NEW** |
| 48 | `GetInvName` | 0x19918 | 0x1f69f | same |
| 49 | `GetLanguageString` | 0x1a5d8 | 0x1f6b1 | same |
| 50 | `GetLocationName` | 0x1953c | 0x1f6c3 | same |
| 51 | `GetLocationType` | 0x1943c | 0x1f6d5 | **NEW** |
| 52 | `GetObjectAt` | 0x16108 | 0x1f6e7 | **NEW** |
| 53 | `GetObjectX` | 0x168e8 | 0x1f6f9 | **NEW** |
| 54 | `GetObjectY` | 0x1694c | 0x1f70b | **NEW** |
| 55 | `GetPlayerCharacter` | 0x19b40 | 0x1f71d | same |
| 56 | `GetSaveSlotDescription` | 0x6eb8 | 0x1f72f | **NEW** |
| 57 | `GetSliderValue` | 0x18844 | 0x1f741 | **NEW** |
| 58 | `GetTime` | 0x14d34 | 0x1f753 | **NEW** |
| 59 | `GetViewportX` | 0x1a668 | 0x1f765 | **NEW** |
| 60 | `GetViewportY` | 0x1a68c | 0x1f777 | **NEW** |
| 61 | `GiveScore` | 0x1938c | 0x1f789 | same |
| 62 | `InputBox` | 0x17f60 | 0x1f79b | **NEW** |
| 63 | `InterfaceOff` | 0x1828c | 0x1f7ad | same |
| 64 | `InterfaceOn` | 0x1816c | 0x1f7bf | same |
| 65 | `InventoryScreen` | 0x1ea80 | 0x1f7d1 | same |
| 66 | `IsGamePaused` | 0x184d0 | 0x1f7e3 | same |
| 67 | `IsMusicPlaying` | 0x176e4 | 0x1f7f5 | **NEW** |
| 68 | `IsObjectAnimating` | 0x169b4 | 0x1f807 | **NEW** |
| 69 | `IsSoundPlaying` | 0x15230 | 0x1f819 | **NEW** |
| 70 | `LoseInventory` | 0x153f4 | 0x1f82b | **NEW** |
| 71 | `MergeObject` | 0x13fc0 | 0x1f83d | **NEW** |
| 72 | `MoveCharacter` | 0x19970 | 0x1f84f | same |
| 73 | `MoveCharacterBlocking` | 0x1a528 | 0x1f861 | **NEW** |
| 74 | `MoveCharacterDirect` | 0x19990 | 0x1f873 | **NEW** |
| 75 | `MoveCharacterStraight` | 0x19a24 | 0x1f885 | **NEW** |
| 76 | `MoveCharacterToHotspot` | 0x1a47c | 0x1f897 | same |
| 77 | `MoveCharacterToObject` | 0x1a3e8 | 0x1f8a9 | same |
| 78 | `MoveObject` | 0x19b00 | 0x1f8bb | same |
| 79 | `MoveObjectDirect` | 0x19b20 | 0x1f8cd | **NEW** |
| 80 | `MoveOverlay` | 0x11920 | 0x1f8df | **NEW** |
| 81 | `NewRoom` | 0x18bd4 | 0x1f8f1 | same |
| 82 | `NewRoomEx` | 0x18c88 | 0x1f903 | same |
| 83 | `ObjectOff` | 0x14120 | 0x1f915 | same |
| 84 | `ObjectOn` | 0x14194 | 0x1f927 | same |
| 85 | `PauseGame` | 0x184ec | 0x1f939 | **NEW** |
| 86 | `PlayFlic` | 0x14f6c | 0x1f94b | same |
| 87 | `PlayMusic` | 0x17a2c | 0x1f95d | same |
| 88 | `PlaySound` | 0x1527c | 0x1f96f | same |
| 89 | `ProcessClick` | 0x16cfc | 0x1f981 | same |
| 90 | `QuitGame` | 0x17f28 | 0x1f993 | same |
| 91 | `Random` | 0x19320 | 0x1f9a5 | same |
| 92 | `RefreshMouse` | 0x19344 | 0x1f9b7 | same |
| 93 | `ReleaseCharacterView` | 0x19eb8 | 0x1f9c9 | same |
| 94 | `ReleaseViewport` | 0x1a658 | 0x1f9db | **NEW** |
| 95 | `RemoveOverlay` | 0x11630 | 0x1f9ed | **NEW** |
| 96 | `RemoveWalkableArea` | 0x173c8 | 0x1f9ff | **NEW** |
| 97 | `ResetRoom` | 0x18d00 | 0x1fa11 | **NEW** |
| 98 | `RestartGame` | 0x6b60 | 0x1fa23 | same |
| 99 | `RestoreGameDialog` | 0x6f14 | 0x1fa35 | same |
| 100 | `RestoreGameSlot` | 0x6e7c | 0x1fa47 | **NEW** |
| 101 | `RestoreWalkableArea` | 0x17448 | 0x1fa59 | **NEW** |
| 102 | `RunDialog` | 0x154d8 | 0x1fa6b | same |
| 103 | `SaveGameDialog` | 0x6f8c | 0x1fa7d | same |
| 104 | `SaveGameSlot` | 0x1c454 | 0x1fa8f | **NEW** |
| 105 | `SaveScreenShot` | 0x1346c | 0x1faa1 | same |
| 106 | `SeekMODPattern` | 0x17768 | 0x1fab3 | **NEW** |
| 107 | `SetActiveInventory` | 0xae30 | 0x1fac5 | **NEW** |
| 108 | `SetBackgroundFrame` | 0x1a6e4 | 0x1fad7 | same |
| 109 | `SetButtonPic` | 0x18994 | 0x1fae9 | **NEW** |
| 110 | `SetCharacterClickable` | 0x1a104 | 0x1fafb | **NEW** |
| 111 | `SetCharacterIdle` | 0x17e98 | 0x1fb0d | **NEW** |
| 112 | `SetCharacterSpeed` | 0x19bd8 | 0x1fb1f | **NEW** |
| 113 | `SetCharacterTransparency` | 0x13a10 | 0x1fb31 | **NEW** |
| 114 | `SetCharacterView` | 0x19dbc | 0x1fb43 | same |
| 115 | `SetCursorMode` | 0xa674 | 0x1fb55 | same |
| 116 | `SetDefaultCursor` | 0xa5cc | 0x1fb67 | same |
| 117 | `SetDialogOption` | 0x18fa8 | 0x1fb79 | same |
| 118 | `SetGameSpeed` | 0x18ebc | 0x1fb8b | same |
| 119 | `SetGlobalInt` | 0x12acc | 0x1fb9d | same |
| 120 | `SetGUIPosition` | 0x18410 | 0x1fbaf | **NEW** |
| 121 | `SetInvItemPic` | 0xa71c | 0x1fbc1 | **NEW** |
| 122 | `SetLabelText` | 0x18598 | 0x1fbd3 | **NEW** |
| 123 | `SetMouseCursor` | 0xa534 | 0x1fbe5 | same |
| 124 | `SetMusicMasterVolume` | 0x178f8 | 0x1fbf7 | **NEW** |
| 125 | `SetMusicRepeat` | 0x179bc | 0x1fc09 | **NEW** |
| 126 | `SetMusicVolume` | 0x17890 | 0x1fc1b | **NEW** |
| 127 | `SetObjectFrame` | 0x136a8 | 0x1fc2d | same |
| 128 | `SetObjectGraphic` | 0x14210 | 0x1fc3f | same |
| 129 | `SetObjectTransparency` | 0x138a0 | 0x1fc51 | **NEW** |
| 130 | `SetObjectView` | 0x134f4 | 0x1fc63 | same |
| 131 | `SetPalRGB` | 0x192cc | 0x1fc75 | same |
| 132 | `SetPlayerCharacter` | 0x17d2c | 0x1fc87 | same |
| 133 | `SetScreenTransition` | 0x12ba0 | 0x1fc99 | **NEW** |
| 134 | `SetSkipSpeech` | 0x12c00 | 0x1fcab | **NEW** |
| 135 | `SetSliderValue` | 0x18710 | 0x1fcbd | **NEW** |
| 136 | `SetSoundVolume` | 0x1796c | 0x1fccf | **NEW** |
| 137 | `SetTalkingColor` | 0x19cb8 | 0x1fce1 | **NEW** |
| 138 | `SetTextOverlay` | 0x1187c | 0x1fcf3 | **NEW** |
| 139 | `SetViewport` | 0x1a62c | 0x1fd05 | **NEW** |
| 140 | `SetVoiceMode` | 0x11cf8 | 0x1fd17 | **NEW** |
| 141 | `SetWalkBehindBase` | 0x17590 | 0x1fd29 | **NEW** |
| 142 | `ShakeScreen` | 0x191d0 | 0x1fd3b | **NEW** |
| 143 | `StopDialog` | 0x18f20 | 0x1fd4d | **NEW** |
| 144 | `StopMoving` | 0x1a584 | 0x1fd5f | same |
| 145 | `StrCat` | 0x1abdc | 0x1fd71 | same |
| 146 | `StrComp` | 0x94968 | 0x1fd83 | same |
| 147 | `StrCopy` | 0x1ac30 | 0x1fd95 | same |
| 148 | `StrFormat` | 0x1ac58 | 0x1fda7 | **NEW** |
| 149 | `StringToInt` | 0x14cf4 | 0x1fdb9 | **NEW** |
| 150 | `StrLen` | 0x94be0 | 0x1fdcb | same |
| 151 | `UnPauseGame` | 0x184f8 | 0x1fddd | **NEW** |
| 152 | `UpdatePalette` | 0x6bcc | 0x1fdef | **NEW** |
| 153 | `Wait` | 0x14cd8 | 0x1fe01 | same |
| 154 | `interface` | 0xb2e28 | 0x1fe13 | same |
| 155 | `game` | 0xc52ac | 0x1fe25 | same |
| 156 | `gs_globals` | 0xc52c0 | 0x1fe37 | same |
| 157 | `mouse` | 0xcf774 | 0x1fe49 | same |
| 158 | `palette` | 0xc5714 | 0x1fe5b | **NEW** |
| 159 | `system` | 0xdf77c | 0x1fe6d | same |

### 3.2 Removed since 2.07

`character`, `player`, `GetPalette`, `SetPalette`

### 3.3 Added since 2.07 (77 names, alphabetical in the binary)

- `AreCharactersColliding`, `CallGlobalScript`, `ChangeCharacterView`, `CreateGraphicOverlay`, `CreateTextOverlay`, `DisableHotspot`
- `DisplaySpeechBackground`, `EnableHotspot`, `FileReadInt`, `FileReadRawChar`, `FileReadRawInt`, `FileWriteInt`
- `FlipScreen`, `FollowCharacter`, `FollowCharacterEx`, `GetBackgroundFrame`, `GetCurrentMusic`, `GetGameSpeed`
- `GetHotspotAt`, `GetLocationType`, `GetObjectAt`, `GetObjectX`, `GetObjectY`, `GetSaveSlotDescription`
- `GetSliderValue`, `GetTime`, `GetViewportX`, `GetViewportY`, `InputBox`, `IsMusicPlaying`
- `IsObjectAnimating`, `IsSoundPlaying`, `LoseInventory`, `MergeObject`, `MoveCharacterBlocking`, `MoveCharacterDirect`
- `MoveCharacterStraight`, `MoveObjectDirect`, `MoveOverlay`, `PauseGame`, `ReleaseViewport`, `RemoveOverlay`
- `RemoveWalkableArea`, `ResetRoom`, `RestoreGameSlot`, `RestoreWalkableArea`, `SaveGameSlot`, `SeekMODPattern`
- `SetActiveInventory`, `SetButtonPic`, `SetCharacterClickable`, `SetCharacterIdle`, `SetCharacterSpeed`, `SetCharacterTransparency`
- `SetGUIPosition`, `SetInvItemPic`, `SetLabelText`, `SetMusicMasterVolume`, `SetMusicRepeat`, `SetMusicVolume`
- `SetObjectTransparency`, `SetScreenTransition`, `SetSkipSpeech`, `SetSliderValue`, `SetSoundVolume`, `SetTalkingColor`
- `SetTextOverlay`, `SetViewport`, `SetVoiceMode`, `SetWalkBehindBase`, `ShakeScreen`, `StopDialog`
- `StrFormat`, `StringToInt`, `UnPauseGame`, `UpdatePalette`, `palette`

Registration-order index and address of the new ones:

| idx | name | impl |
|---|---|---|
| 3 | `AreCharactersColliding` | 0x149f0 |
| 6 | `CallGlobalScript` | 0x18e6c |
| 10 | `ChangeCharacterView` | 0x1a014 |
| 11 | `CreateGraphicOverlay` | 0x11660 |
| 12 | `CreateTextOverlay` | 0x11734 |
| 16 | `DisableHotspot` | 0x174b4 |
| 22 | `DisplaySpeechBackground` | 0x119a0 |
| 24 | `EnableHotspot` | 0x1751c |
| 34 | `FileReadInt` | 0x180d4 |
| 35 | `FileReadRawChar` | 0x18110 |
| 36 | `FileReadRawInt` | 0x1812c |
| 38 | `FileWriteInt` | 0x18084 |
| 39 | `FlipScreen` | 0x175fc |
| 40 | `FollowCharacter` | 0x17e50 |
| 41 | `FollowCharacterEx` | 0x17dbc |
| 42 | `GetBackgroundFrame` | 0x1a73c |
| 43 | `GetCurrentMusic` | 0x179a8 |
| 45 | `GetGameSpeed` | 0x18ee8 |
| 47 | `GetHotspotAt` | 0x193bc |
| 51 | `GetLocationType` | 0x1943c |
| 52 | `GetObjectAt` | 0x16108 |
| 53 | `GetObjectX` | 0x168e8 |
| 54 | `GetObjectY` | 0x1694c |
| 56 | `GetSaveSlotDescription` | 0x6eb8 |
| 57 | `GetSliderValue` | 0x18844 |
| 58 | `GetTime` | 0x14d34 |
| 59 | `GetViewportX` | 0x1a668 |
| 60 | `GetViewportY` | 0x1a68c |
| 62 | `InputBox` | 0x17f60 |
| 67 | `IsMusicPlaying` | 0x176e4 |
| 68 | `IsObjectAnimating` | 0x169b4 |
| 69 | `IsSoundPlaying` | 0x15230 |
| 70 | `LoseInventory` | 0x153f4 |
| 71 | `MergeObject` | 0x13fc0 |
| 73 | `MoveCharacterBlocking` | 0x1a528 |
| 74 | `MoveCharacterDirect` | 0x19990 |
| 75 | `MoveCharacterStraight` | 0x19a24 |
| 79 | `MoveObjectDirect` | 0x19b20 |
| 80 | `MoveOverlay` | 0x11920 |
| 85 | `PauseGame` | 0x184ec |
| 94 | `ReleaseViewport` | 0x1a658 |
| 95 | `RemoveOverlay` | 0x11630 |
| 96 | `RemoveWalkableArea` | 0x173c8 |
| 97 | `ResetRoom` | 0x18d00 |
| 100 | `RestoreGameSlot` | 0x6e7c |
| 101 | `RestoreWalkableArea` | 0x17448 |
| 104 | `SaveGameSlot` | 0x1c454 |
| 106 | `SeekMODPattern` | 0x17768 |
| 107 | `SetActiveInventory` | 0xae30 |
| 109 | `SetButtonPic` | 0x18994 |
| 110 | `SetCharacterClickable` | 0x1a104 |
| 111 | `SetCharacterIdle` | 0x17e98 |
| 112 | `SetCharacterSpeed` | 0x19bd8 |
| 113 | `SetCharacterTransparency` | 0x13a10 |
| 120 | `SetGUIPosition` | 0x18410 |
| 121 | `SetInvItemPic` | 0xa71c |
| 122 | `SetLabelText` | 0x18598 |
| 124 | `SetMusicMasterVolume` | 0x178f8 |
| 125 | `SetMusicRepeat` | 0x179bc |
| 126 | `SetMusicVolume` | 0x17890 |
| 129 | `SetObjectTransparency` | 0x138a0 |
| 133 | `SetScreenTransition` | 0x12ba0 |
| 134 | `SetSkipSpeech` | 0x12c00 |
| 135 | `SetSliderValue` | 0x18710 |
| 136 | `SetSoundVolume` | 0x1796c |
| 137 | `SetTalkingColor` | 0x19cb8 |
| 138 | `SetTextOverlay` | 0x1187c |
| 139 | `SetViewport` | 0x1a62c |
| 140 | `SetVoiceMode` | 0x11cf8 |
| 141 | `SetWalkBehindBase` | 0x17590 |
| 142 | `ShakeScreen` | 0x191d0 |
| 143 | `StopDialog` | 0x18f20 |
| 148 | `StrFormat` | 0x1ac58 |
| 149 | `StringToInt` | 0x14cf4 |
| 151 | `UnPauseGame` | 0x184f8 |
| 152 | `UpdatePalette` | 0x6bcc |
| 158 | `palette` | 0xc5714 |

Note on the order: 2.20 registers the script-visible functions alphabetically
(uppercase ASCII, so `AreCharactersColliding` < `CallGlobalScript` < `ChangeCharacterView`),
and then the six script data objects at the end (`interface`, `game`, `gs_globals`,
`mouse`, `palette`, `system`) at 0x1fe09..0x1fe6d. 2.06 used the same style;
the ordering itself therefore carries no additional information beyond the names.

### 3.4 Bodies of the 77 new exports

For every name new since 2.07: implementation address, the full annotated disassembly
(strings, `quit()` targets and known callees annotated), and a C transcription.
Conventions used in the transcriptions:
* `[ebp+0x8]` is the first argument (plain cdecl, return value in eax).
* `play` = 0xc52ac, `game` = 0xb2c28, `game.chars` = `*(CharacterInfo**)0xb5264`,
  `game.numcharacters` = `*(int*)0xb5260`, CharacterInfo stride **0x140** (identical to
  2.06 — see below).
* `scalex` = 0xaf204, `scaley` = 0xaf208 (the two coordinate multipliers that
  `multiply_up_coordinates` uses in 3.2.1).
* Tables: `views` 0xbff88, `spritewidth[]` 0xc5b2c, `spriteheight[]` 0xca94c,
  `palette[]` 0xc5714, `guis` 0xbff78 / `numguis` 0xbd414, `guibuts`? per-GUI control
  array at `guis[g].controls` ([guis+g*0x1c1? see notes], control ptr table at +0x94),
  objects 0xcf76c (stride 0x20), `playerchar` 0xcf770, screen overlays 0xe5690
  (stride 0x14), `roominst` 0xbff80, `inside_script` 0xc0328, `curscript` 0xc0240,
  `displayed_room` 0xc0290, `abuf` 0xc03f4, `virtual_screen` 0xc5294, `scrnwid` 0xc5298,
  `scrnheight` 0xc529c, `frames_per_second` 0xc031c, `crover_id` 0xc0390,
  `pause` 0xbff58, `viewport x/y` 0xbff60/0xbff64, `interrupted_script` 0xc0324.
* Callees identified from the transferred 2.20 symbol list where it is reliable:
  `scAdd_External_Symbol` 0x2d9e0, `quit` 0xfb30, `is_valid_character` 0x2403c,
  `is_valid_object` 0x24004, `walk_character` 0x16b98, `can_see_from` 0x3f854,
  `do_main_cycle` 0x20480, `update_music_volume` 0x17790, `stopmusic` 0x17630,
  `update_invorder` 0xd468, `update_screen` 0xf3c0, `setpal` 0x6bcc,
  `remove_screen_overlay` 0x76b8, `run_text_script_2iparam` 0x7604,
  `setup_for_dialog` 0x6e30, `restore_after_dialog` 0x6e58,
  `set_cursor_mode` 0xa674, `set_mouse_cursor` 0xa534, `_display_at` 0x11070,
  `wputblock` 0x23c8, `wsetscreen` 0x1668, `wnewblock` 0x17d0,
  `process_event` 0x9ec4, `processallevents` 0xa3d8, `run_event_block` 0x15650,
  `MoveCharacter` 0x19970, `poll_mp3` 0x10614.

**CharacterInfo is byte-for-byte the 2.06 layout** (size 0x140): the offsets used by the
new exports are `+0x00 defview`, `+0x08 view`, `+0x0C room`, `+0x14 x`, `+0x18 y`,
`+0x1C wait`, `+0x20 flags`, `+0x28 idleview`, `+0x2C idletime`, `+0x2E idleleft`,
`+0x30 transparency`, `+0x34 activeinv`, `+0x38 loop`, `+0x3A frame`, `+0x3C walking`,
`+0x3E animating`, `+0x40 walkspeed`, `+0x44 inv[100]`. Offsets 0x28..0x30 are
`reserved[]` in 2.06 (3.2.1 calls them idleview/idletime/idleleft/transparency), and
0x20 `flags` packs the talk colour into the top byte (see SetTalkingColor).
