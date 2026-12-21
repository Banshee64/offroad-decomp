# Memory map

All addresses are KSEG0 RAM addresses. The main segment is loaded at
0x80000400 from ROM offset 0x1000, so for code and initialised data
RAM = ROM offset + 0x7FFFF400 (`configs/offroad.us.yaml`).

Boundaries below come from function names and source headers. Where a
boundary is inferred rather than shown directly, the table says so.

## Overview

| RAM range | ROM range | Contents |
| --- | --- | --- |
| 0x80000400 - 0x80000450 | 0x1000 - 0x1050 | Start of the main segment, before the first indexed function |
| 0x80000450 - 0x800501A0 | | Game code (KMC GCC `-g`) |
| 0x800501A0 - 0x8005C290 | | Game audio driver (IDO 5.3) |
| 0x8005C290 - 0x8005C2D0 | | Second copies of `__osDisableInt` / `__osRestoreInt` (hand-written assembly, linked with the audio objects) |
| 0x8005C2D0 - 0x80069C60 | | SDK: libaudio, libultra 2.0I, libc pieces, KMC 64-bit runtime |
| 0x80069EE0 - 0x8006B400 | 0x6AAE0 - 0x6C000 | Binary block, not identified (the split calls it `rsp_or_ucode`) |
| 0x8006B400 - 0x80087FC0 | 0x6C000 - 0x88BC0 | Initialised data: tables, strings, display lists, SDK data |
| 0x80087FC0 - about 0x8015E700 | none | BSS (zeroed data). The end is the last named global, not a proven boundary. |
| about 0x801A9DC0 and up | asset banks | Asset banks loaded at run time (fonts, sprite sheets, track data). Contents depend on the game mode. |
| 0x8030CA40 - about 0x80322CE0 | asset 0x05 (ROM 0x38A370) | Front-end overlay ("overlay 5") and its data |
| 0x803B5000 | none | Frame buffers (`gFramebufferMem`) |

The indexed code (the ranges in `configs/offroad.c_replacements.tsv`) is
0x80000450 to 0x80069C60, 432,144 bytes.

## Game code by subsystem

The game code is grouped by address, much like the original source files
were. The ranges below follow the names in `include/offroad_names.h` and
`include/offroad_sound.h`. Small helpers sometimes sit inside a range of a
different subsystem.

| Range | Subsystem | Examples |
| --- | --- | --- |
| 0x80000450 - 0x80001830 | Racing paths, progress, starting grid | `PathSnapNearest`, `PathUpdateProgress`, `RacerPlaceOnGrid` |
| 0x80001830 - 0x80004160 | AI control, catch-up, racer control and physics tasks | `AiControl`, `AiSteer`, `AiThrottle`, `RacerPhysicsTask` |
| 0x80004160 - 0x80004420 | Object animation scripts | `AnimInitPool`, `AnimStart`, `AnimTask` |
| 0x80004420 - 0x80007760 | Camera | `CameraTask`, `CameraFollow`, `CameraStartRace` |
| 0x80007760 - 0x80007AB8 | Checkpoints and race clock | `RacerCheckCheckpoint`, `ClockTick` |
| 0x80007AB8 - 0x80010FB0 | Racer collision (racers, edges, props, objects, ceiling, pickups) | `RacerCollideRacers`, `RacerCollideEdge`, `RacerCollideObjects` |
| 0x80010FB0 - 0x80011BD0 | Controller input mapping | `PadUpdateControls`, `PadReadSteering` |
| 0x80011BD0 - 0x80017F10 | Drawing: objects, models, faces, sprites, frame setup, sky | `ObjDrawAll`, `GfxDrawFace`, `GfxBeginFrame`, `SkyDraw` |
| 0x80017F10 - 0x800183E4 | Positional sound helpers | `SoundPlayAtRacer`, `SoundPlayAtObject` |
| 0x800183E4 - 0x80018CA0 | Racer cells and body sync | `RacerUpdateCells`, `RacerSyncBody` |
| 0x80018CA0 - 0x80019F80 | Player input, link-play input, auto-steer | `PlayerUpdateInput`, `RaceInputTask`, `RacerControlFromLink` |
| 0x80019F80 - 0x8002837C | Racer physics: nitro, spins, flips, pre-race, driving, crash | `RacerPhysicsDrive`, `RacerCrashPhysics` |
| 0x8002837C - 0x8002F960 | Object behaviours (scheduler tasks), sound zones | `ObjStartBehavior`, `ObjFlyPathStep`, `ObjSoundZoneStep` |
| 0x8002F960 - 0x80030E50 | Text drawing and string helpers | `TextDraw`, `TextDrawInt`, `StrCopy` |
| 0x80030E50 - 0x800323F4 | Game state and racer set-up | `GameStateInit`, `RacerInitAll`, `RacerInit` |
| 0x800323F4 - 0x80037EA0 | Race flow: game modes, demo, credits and continue, race start and finish, countdown, announcer, AI truck choice | `GameModeStartTask`, `RaceStartTask`, `RacerFinish` |
| 0x80037EA0 - 0x8003D0A0 | HUD, surface sounds, particles, markers | `HudDrawRace1P`, `ParticleUpdateTask`, `MarkerDraw` |
| 0x8003D0A0 - 0x80040C68 | Ground and collision queries | `WheelFindGround`, `CollGroundHeight`, `CollPointInFace` |
| 0x80040C68 - 0x80041030 | Object search, asset descriptors, truck assets | `ObjFindNearestAt`, `AssetDescUnpack`, `TruckLoadAsset` |
| 0x80041030 - 0x80041F50 | Main loop, frame functions, pause | `GameMain`, `GameLoop`, `FrameOnePlayer`, `PauseMenuUpdate` |
| 0x80041F50 - 0x80043C50 | Maths: matrices, angle tables, 3D sprite quads | `MtxEuler`, `AngleSinCos`, `AngleAtan2`, `SpriteQuadDraw3D` |
| 0x80043C50 - 0x80044300 | Task scheduler | `TaskInit`, `TaskCreate`, `TaskRunAll`, `TaskWait` |
| 0x80044300 - 0x80045980 | Object pools and lists | `ObjPoolInit`, `ObjAlloc`, `ObjSortAll` |
| 0x80045980 - 0x80046700 | Pickups and rewards | `PickupSpawnTask`, `RewardGive` |
| 0x80046700 - 0x800469E0 | Random numbers | `RandRange`, `RandUpTo` |
| 0x800469E0 - 0x80046D80 | Racer-to-player lookup, rumble helpers | `RacerFindPlayer`, `RacerRumblePulse` |
| 0x80046D80 - 0x80048310 | Sound module (music, effects, engine, radio) | `SoundPlay`, `MusicPlayTrack`, `SoundUpdateEngine` |
| 0x80048310 - 0x80048430 | Link-play and arcade stubs | `LinkStubDropped`, `ArcadeValueGet` |
| 0x80048430 - 0x800495D0 | Track loading and section streaming | `TrackLoad`, `TrackStreamTask`, `TrackSpawnSection` |
| 0x800495D0 - 0x8004C468 | Knocked props, falling and bouncing objects | `PropFallTask`, `ObjBounceRun`, `ObjTumbleTask` |
| 0x8004C468 - 0x8004CDD0 | Object release and list helpers | `ObjFree`, `ObjFreeTagged`, `ObjViewDistSq` |
| 0x8004CDD0 - 0x8004D160 | Camera mode tasks | `CameraMode0Task`, `CameraSetMode` |
| 0x8004D160 - 0x8004D3F4 | Full-screen sprite, HUD helpers | `SpriteDrawFullScreen`, `HudDrawTimeLeft` |
| 0x8004D3F4 - 0x8004D5C0 | Task context switch (hand-written assembly) | `TaskSaveContext`, `TaskSwitchContext` |
| 0x8004D5C0 - 0x8004E8E0 | Controllers, Controller Pak, Rumble Pak, asset loading | `PadRead`, `PakLoadSave`, `RumbleTask`, `AssetLoad` |
| 0x8004E8E0 - 0x8004EF70 | DMA queue and DMA thread | `DmaRead`, `DmaThread` |
| 0x8004EF70 - 0x8004FF9C | Boot, threads, video and graphics tasks | `BootMain`, `MainThread`, `VideoInit`, `VideoOnRetrace` |
| 0x8004FF9C - 0x800501A0 | Audio start-up (game side, KMC `-g`) | `AudioStartup`, `SeqLoadAll` |

## Audio driver (IDO 5.3)

| Range | Part | Header |
| --- | --- | --- |
| 0x800501A0 - 0x80051030 | Audio manager: starts the SDK synthesizer, builds one audio task per frame, streams samples by DMA | `offroad_audio.h` |
| 0x80051030 - 0x80059600 | Sequencer: sequence instances, tracks, command queue, control ops | `offroad_sequencer.h` |
| 0x80059600 - 0x8005B570 | Synth driver (sequencer driver 1): notes to SDK voices | `offroad_synth.h` |
| 0x8005B570 - 0x8005C290 | Sequence loader: reads the SSEQ file and its table | `offroad_sequencer.h` |

The sound data is three files in ROM: the "SN64" instrument file (ROM
0xC75030), the "SSEQ" file with 165 sequences (0xC84340), and the samples
(0xC871C0).

## SDK code

libultra and libaudio objects are interleaved in link order. Approximate
ranges, from the names in `offroad_names.h`:

| Range | Contents |
| --- | --- |
| 0x8005C2D0 - 0x8005D190 | libaudio: `alInit`, heap, `alAudioFrame`, synthesizer (`alSyn*`) |
| 0x8005D190 | `sqrtf` (hand-written assembly) |
| 0x8005D2D0 - 0x8005D6A0 | gu matrix helpers (`guFrustum`, `guMtxF2L` ...) |
| 0x8005D6A0 - 0x80062DD0 | libultra: AI, SP tasks, VI manager, controllers, Controller Pak file system, rumble, PI manager, `bcopy`/`bzero`, `ll.c` 64-bit helpers, interrupts and caches, threads, messages, timers |
| 0x80062DD0 - 0x800660E0 | libaudio filter chain (`alFxNew`, envelope mixer, ADPCM/raw loaders, resampler, aux and main bus, reverb) |
| 0x800660E0 - 0x80069800 | libultra: raw SP/SI/PI/VI access, Controller Pak internals, exception and thread dispatch, TLB, 64DD (`__osLeo*`) |
| 0x80069800 - 0x800698D0 | `memset` and a wrapper |
| 0x800698D0 - 0x80069C60 | KMC 64-bit integer runtime (`__divdi3`, `__moddi3`, `__udivdi3` ...) |

Labels from the n64sym scan of SDK 2.0I (`notes/sdk/`) are unreliable for
this ROM: some are shifted by 0x1000. The SDK names in the headers were
given from what the code does. `configs/offroad.us.symbol_addrs.txt` comes from the same scan (only
`scripts/kmc_text_blob.py` reads it, to resolve named relocations); its two
`osSetTime` entries were relabelled `AssetTableSet` (0x8004DFD0) and
`SeqSetErrorCallback` (0x80051310).

## Front-end overlay (overlay 5)

Asset 0x05 holds the front-end code. `GameModeStartTask` (0x80032630) loads
it to 0x8030CA40 before calling into it. Named entry points:

| Address | Name | Role (all medium confidence) |
| --- | --- | --- |
| 0x8030D078 | `FrontEndResultsTask` | Results after a race with no new record |
| 0x8030D4F8 | `FrontEndStateTask` | State machine for record entry and the attract mode |
| 0x8030EF04 | `FrontEndAssetsInit` | Loads banks 0x0F and 0x0E and unpacks sprite sheets |
| 0x80310254 | (unnamed) | Truck-select input: a direct pick from `TruckSelectReadButton` (0x80007A20) goes to 0x8030E308, else the stick moves `gPlayerTruckPick` |
| 0x803159E4 | `FrontEndSplashTask` | Splash screen for modes 0 and 6 |
| 0x8031C454 | `FrontEndMenuTask` | Menu task; takes a menu table |
| 0x8031EF68 | `gFrontEndMainMenu` | Data, not code: the main menu table |

Layout: ROM 0x38A370-0x39FC10 (0x158A0 bytes, stored raw), loaded to
0x8030CA40-0x803222E0. Code runs to 0x8031D0B0 (232 functions, listed in
`configs/offroad.us.overlay_functions.tsv`; no branch crosses a return, so
every return ends a function), then read-only data (switch tables from
0x803204D0 ...) and data (menu tables, screen table `0x8031E6B4`, shop prices
`0x8031E5C4`); its BSS follows (0x80322B68 ...). Pad words and the
string pools give six objects (source files):

| Code | Functions | Source | What |
| --- | --- | --- | --- |
| 0x8030CA40-0x8030D690 | 13 | `src/nonmatching/frontend/fe_main.c` (10 match) | entry tasks, shop purchase, shift choice, results |
| 0x8030D690-0x80313C80 | 50 | `src/frontend/fe_select.c` | truck-select turntable, blits, shop and track-select screens |
| 0x80313C80-0x803140A0 | 5 | `src/frontend/fe_credits.c` | credits scroll |
| 0x803140A0-0x80315880 | 11 | `src/nonmatching/frontend/fe_obj4.c` (10 match) | best-times table and initials entry |
| 0x80315880-0x80315AD0 | 3 | `src/frontend/fe_splash.c` | splash screen |
| 0x80315AD0-0x8031D0B0 | 150 | `src/frontend/fe_menus.c` | logo, Controller Pak screens, menus and the menu task |

The last object is one translation unit (its string literals are shared
across the whole range); `fe_menus.c` defines its .data (0x8031EBD0-
0x803204D0) and .rodata (0x80320E60-0x803222D8), which compile to the
retail bytes.

It was built like the game code: KMC GCC 2.7.2 -O2 -g. The build splits the
asset into labelled words at each function (`scripts/generate_c_integration.py`),
so a module under `src/frontend` replaces overlay rows like main-code rows;
`c_modules.rom_offset` maps overlay addresses to the ROM. The wrappers of
overlay rows keep their labels local: they are linked inside the asset's ROM
image, and the main code's absolute symbols for overlay functions
(`undefined_symbols.inc`) keep the run addresses.

What the first object shows: an upgrade shop (`0x8030CB34`: one level of
engine, tires, nitro, top speed or boost per purchase, at most 10, paid from
`gPlayerCash`, spend added to tuning word 5), an automatic/manual shift choice
(`0x8030CDD4`, audits 0x9A/0x9B), a checksum of the cabinet settings memory
(`ArcadeStubRead` blocks) and the qualifying results record. The overlay also
writes `gAiDifficulty`, `gAiPacing`, `gQualifyMode`, `gQualifyStage` and
`gContinuePlayer`, which the main code only reads.

## Main global tables

Initialised data (0x8006B400 - 0x80087FC0):

| Address | Name | Contents |
| --- | --- | --- |
| 0x8006BFE8 | `gAiPaceTable` | AI pace rows by AI place (`TrackAiPaceRow`) |
| 0x8006C5B8 | `gCameraPresets` | Camera mode parameters (`CameraParams`) |
| 0x8006C5E8 | `gCameraModeFuncs` | Camera mode functions |
| 0x8006CD84 | `gTruckStats` | 12 pointers, one per truck, to the `RacerParams` tables (11 distinct: trucks 2 and 9 share one) |
| 0x8006D1E0 | `gObjBehaviorStarters` | Starter function per object behaviour |
| 0x8006D2B4 | `gObjBehaviorTasks` | Task entry per object behaviour |
| 0x8006D388 | `gObjSoundZones` | Sound zone records |
| 0x8006D710 | `gAssetRomTable` | 41 asset entries {ROM start, ROM end, RAM, flags} |
| 0x8006DA18 | `gBestTimeTables` | Best-time tables per track (medium) |
| 0x8006E124 | `gTrackDescs` | Track descriptors (assets, sections, placements, start camera) |
| 0x8006E190 | `gTruckModels` | Truck body assets (`RacerTruckModel`) |
| 0x8006E2A0 | `gAiTruckChances` | Computer truck choice tables |
| 0x8007F9C0 | `gObjTemplates` | Object templates (medium) |
| 0x80080720 | `gRandTable` | Random number table |
| 0x80081850 | `gSoundDefs` | Sound definitions (`SoundDef`) |
| 0x8008277C | `gLinkPackets` | Pointer to the four link-play slot records |
| 0x80087290 | `gSurfaceGrip` | Grip per ground surface |
| 0x80087440 | `gEngineTorqueCurve` | Engine torque curve |
| 0x80087560 - 0x80087998 | `gText*` | Game strings ("PRESS START", "YOU PLACED" ...) |

BSS:

| Address | Name | Contents |
| --- | --- | --- |
| 0x80094A70 | `gCameras` | Two `Camera` records, one per view |
| 0x80096AA0 | `gCameraFollower` | Per-view camera followers (`Racer` records) |
| 0x80100100 | `gCamera` | Pointer to the current view's camera |
| 0x80102210 | `gGameMode` | Game mode (see subsystems.md) |
| 0x80102340 | `gAnimPool` | 200 animation states |
| 0x80103380 | `gSoundSlots` | Six sound slots (`SoundSlot`, volatile) |
| 0x80103AFC | `gTrackSections` | Pointer to the track's section records |
| 0x80103BB0 | `gPaths` | Racing paths |
| 0x80103BF0 | `gRacers` | Racer records (`Racer`, 0x2F4 bytes each) |
| 0x80105FA0 | `gTextCellWidth` | Current font's cell width |
| 0x80105FA4 | `gParticle2ImageBase` | Image base of the second particle sheet |
| 0x80105FA8 | `gRacersByPlace` | Racer pointers by place. Code reading 0x80105FA4/0x80105FA0 as racers is `gRacersByPlace[i - 1]`/`[i - 2]` with the offset folded into the address |
| 0x80106000 | `gCurrentTask` | The task now running |
| 0x8012C270 | `gObjActiveList` | Head of the active object list |
| 0x8012C350 | `gFrameFunc` | Frame function called by `GameLoop` |
| 0x8012C594 | `gTrack` | Current track index (nine per-track entries) |
| 0x800D5310 | `gPlayerRacers` | Racer index for each player |

The code loops over `gNumRacers` racers. `RaceSetupEntrants` sets the
count to 2 or 8 (medium confidence). The next named global after `gRacers`
is 0x1D88 bytes on, which is room for ten records; whether the last two
slots are ever used is not known.
