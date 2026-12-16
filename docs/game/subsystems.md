# Subsystems

One section per part of the game. Each lists what it does, the main
functions (readable name and start address), and the headers that hold
its records. Addresses are the `func_` names the build uses. For the
address ranges, see [memory-map.md](memory-map.md). For the records, see
[records.md](records.md).

Names marked (medium) in `include/offroad_names.h` rest on less evidence.
Descriptions here follow the evidence notes in the headers.

## Boot, threads, frame loop and the task scheduler

**What it does.** `BootMain` calls `osInitialize` and starts thread 1
(`IdleThread`). The idle thread sets the VI mode for the TV type, starts the
PI manager and thread 2 (`MainThread`), then spins. The main thread starts
the DMA thread (thread 3) and runs `GameMain`. `VideoInit` sets up the
display-list slots, frame buffers, audio, pads and the video event thread
(thread 4), plus a PAL timer thread.

`GameMain` waits five retraces, starts the tasks, sound and objects, and
enters `GameLoop`, which calls the frame function `gFrameFunc` forever.
The frame functions run the tasks, cull and sort objects, and draw the
scene: `FrameOnePlayer` for one view, `FrameTwoPlayer` for split screen
(it draws one view per frame, chosen by frame parity).

Game logic runs as **tasks**: cooperative threads with their own small
stacks. A task is an `OffroadSchedulerItem` (0x4B0 bytes: a five-word head,
task words, saved registers, a 0x3E8-byte stack). `TaskRunAll` runs each
task until it waits. `TaskWait` or `TaskSetNext(step, ticks)` resumes it
later; `TaskExit` ends it. The context switch is hand-written assembly.
Tasks have a class mask so groups can be found or killed together.

`gGameMode` (medium) selects what runs: 0 new race, 1 demo race, 2 menu,
3 racing, 4 race over, 6 boot, 7 attract.

| Function | Address | Role |
| --- | --- | --- |
| `BootMain` | 0x8004EF70 | Entry: `osInitialize`, start thread 1 |
| `IdleThread` | 0x8004EFCC | Thread 1: VI mode, PI manager, start main thread |
| `MainThread` | 0x8004F0CC | Thread 2: DMA queue and thread, then `GameMain` |
| `VideoInit` | 0x8004F148 | Display lists, frame buffers, audio, pads, video thread |
| `VideoEventThread` | 0x8004F6F4 | Thread 4: SP done, DP done, retrace, kick, pre-NMI |
| `VideoOnRetrace` | 0x8004FAA8 | Queues the audio task, tracks the shown frame buffer |
| `GameMain` | 0x80041030 | Game start-up, then `GameLoop` |
| `GameLoop` | 0x80041118 | Calls `gFrameFunc` forever |
| `FrameOnePlayer` | 0x80041248 | One-view frame |
| `FrameTwoPlayer` | 0x800416F8 | Split-screen frame |
| `GameStateInit` | 0x80030E50 | Boot-time state (medium) |
| `GameModeStartTask` | 0x80032630 | Starts the tasks for `gGameMode` (medium) |
| `TaskInit` | 0x80043C50 | Clear the task lists |
| `TaskCreate` | 0x80043E28 | Start a task |
| `TaskRunAll` | 0x80043EFC | Run every task once per frame |
| `TaskWait` / `TaskSetNext` / `TaskExit` | 0x80043FBC / 0x80043EBC / 0x80043FF0 | Wait, set the resume step, end |
| `TaskSwitchContext` | 0x8004D4B8 | Context switch (assembly) |
| `DmaRead` | 0x8004EBF0 | ROM-to-RAM DMA in 0x6000-byte pieces |
| `AssetLoad` | 0x8004DFE8 | Load an entry of the asset table |

Headers: `offroad_types.h` (`OffroadSchedulerItem`, DMA requests),
`offroad_object.h` (`GAME_TASK_HEAD`, task layouts), `offroad_os.h`
(libultra records).

## Racer physics

**What it does.** Each truck is a `Racer` record in `gRacers`.
`RacerPhysicsTask` runs every racer's physics callback each frame, saves
the previous position, and updates path progress and checkpoints.
`RacerControlTask` runs the control callbacks (player input or AI).

The physics callback changes with the racer's state:
`RacerPhysicsPreRace` before the start (engine revs and suspension only),
`RacerPhysicsDrive` while driving (sub-steps of engine and gears, steering,
axle loads, tyre grip, integration, ground contact), and
`RacerCrashPhysics` during a tumble or flip. Truck tuning comes from a
`RacerParams` table per truck (`gTruckStats`).

| Function | Address | Role |
| --- | --- | --- |
| `RacerInit` | 0x80031F10 | Reset a racer for its truck and grid slot |
| `RacerInitAll` | 0x800316E8 | Init every racer at race start |
| `RacerPhysicsTask` | 0x80003674 | Per-frame physics task |
| `RacerControlTask` | 0x80003470 | Per-frame control task, timers |
| `RacerPhysicsPreRace` | 0x8001ADA4 | Physics before the start (medium) |
| `RacerPhysicsDrive` | 0x8001D390 | Main driving physics |
| `RacerCrashPhysics` | 0x8002601C | Crash and tumble physics |
| `RacerStartSpinOut` / `RacerStartFlip` / `RacerStartRoll` | 0x8001A4CC / 0x8001A604 / 0x8001A998 | Start a spin or crash |
| `RacerStartNitro` | 0x80019FBC | Use a nitro |
| `RacerUpdateWheels` | 0x80002FEC | Place the four wheels in world space |
| `RacerSyncBody` | 0x80018848 | Copy racer state to the body object |
| `RacerApplyTuning` | 0x80031B08 | Add grid-slot tuning values (medium) |
| `RacerTopSpeed` | 0x8001A170 | Top speed from gearing |

Headers: `offroad_racer.h` (`Racer`, `RacerWheel`, `RacerParams`,
`RacerControls`), `offroad_scene.h` (`RacerBody`).

## AI

**What it does.** Computer trucks get the `AiStartControl` callback at the
start, then `AiControl`. Each frame `AiControl` shifts gears, steers toward
a lane line ahead, picks a free lane, updates place flags and sets the
throttle. Pace tables per AI place, difficulty, track and qualifying stage
decide how hard each truck pushes. A catch-up system eases the throttle
scale by the human racer's position. `RaceChooseAiTrucks` picks the
computer trucks from per-track chance tables.

| Function | Address | Role |
| --- | --- | --- |
| `AiStartControl` | 0x80001830 | Control before hand-off; seeds pace values (medium) |
| `AiControl` | 0x80002DA4 | Per-frame CPU control |
| `AiAutoShift` | 0x80001CB0 | Gear changes from speed tables |
| `AiSteer` | 0x80001DCC | Steering toward the lane line |
| `AiPickLane` | 0x800021D4 | Choose a free lane |
| `AiThrottle` | 0x800028EC | Throttle, brake, nitro |
| `AiPaceMode` | 0x80003EC4 | Push or ease off against the leader (medium) |
| `AiUpdateCatchUp` | 0x80002E64 | Catch-up throttle scale |
| `RaceChooseAiTrucks` | 0x80037B00 | Choose computer trucks |

Headers: `offroad_track.h` (`TrackAiPace`, `TrackAiPaceRow`),
`offroad_race.h` (`RaceTruckChance`).

## Track, paths and sections

**What it does.** A track has racing **paths** and **sections**. Paths are
lists of left and right road-edge points with branches; they drive
progress, place, lap counting, the AI and the camera follower. Sections are
16-byte records with an item block (ground triangles, props, guard-rail
points, object placements). `TrackStreamTask` follows each player's section
and keeps a window of sections ahead and behind loaded, spawning their
objects and unloading the rest.

| Function | Address | Role |
| --- | --- | --- |
| `TrackLoad` | 0x80048430 | Load the track's assets and copy its descriptor |
| `TrackObjectsInit` | 0x80048768 | Spawn track-wide placements and visible sections (medium) |
| `TrackStreamTask` | 0x80048D54 | Step each player's section, rebuild windows |
| `TrackSectionStep` | 0x8004904C | Test a point against a section's boundary edges |
| `TrackMarkWindow` | 0x80048A50 | Mark sections ahead and behind |
| `TrackSpawnSection` | 0x800493CC | Create one object per placement |
| `PathSnapNearest` | 0x80000F1C | Find the nearest path point |
| `PathUpdateProgress` | 0x80000A94 | Step along the path, lap check, progress |
| `PathRoadFraction` | 0x800004C0 | Position across the road (0 to 1) |
| `RacerPlaceOnGrid` | 0x800011E4 | Starting grid |
| `RacerCheckCheckpoint` | 0x80007760 | Checkpoints and time bonus |

Headers: `offroad_track.h` (`TrackPath`, `TrackSection`,
`TrackSectionData`, `TrackItem`).

## Collision

**What it does.** Racers collide with each other, the track's outer edges,
solid and loose props, other objects and ceilings. Wheels find their ground
in the current section's triangles and objects. A family of height
samplers returns the ground height of a shape at (x, z): plain, rotated,
mesh, and per-item versions.

| Function | Address | Role |
| --- | --- | --- |
| `RacerCollideRacers` | 0x80007B5C | Racer against racer |
| `RacerCollideEdge` | 0x80009C68 | Racer against the track edge |
| `RacerCollideProps` | 0x8000B570 | Posts and fences (medium) |
| `RacerCollideObjects` | 0x8000DA7C | Knock or break objects |
| `RacerCollideCeiling` | 0x8000FC1C | Ceiling push |
| `RacerCollectPickups` | 0x80010330 | Pick up nitro and cash |
| `WheelFindGround` | 0x8003D0A0 | Ground plane for each wheel |
| `CollGroundHeight` | 0x8003DA6C | Ground height at a point (medium) |
| `CollShapeHeightMesh` | 0x8003E9DC | Height on a collision mesh |
| `CollPointInFace` | 0x80040648 | Point-in-face test |

Headers: `offroad_collision.h` (`CollFace`, `CollWheelSet`),
`offroad_track.h` (`TrackItem`, `TrackSectionData`).

## Objects and behaviour tasks

**What it does.** Scene objects (props, truck parts, markers, particles)
are 0x60-byte `SceneObject` records from a pool of 1,600. Objects sit on
active, dormant and side lists; objects outside the player's window become
dormant. `ObjSortAll` sorts the active list for drawing.

When a placement spawns, `ObjStartBehavior` looks up the object's tag in
the track's behaviour map and calls a starter, which usually creates a
task. Behaviour tasks fly objects along paths, spin, slide, topple, hover,
follow keyframes, emit pieces, or play a sound zone. Knocked props fall and
bounce with their own tasks. Particles and markers have their own pools.

| Function | Address | Role |
| --- | --- | --- |
| `ObjPoolInit` | 0x80044300 | Link the object pool |
| `ObjAlloc` | 0x80044510 | Take an object from a template |
| `ObjSortAll` | 0x800451D0 | Sort the active list (medium) |
| `ObjDeactivateOutside` | 0x80044F68 | Move far objects to the dormant list (medium) |
| `ObjFree` | 0x8004C658 | Release an object |
| `ObjStartBehavior` | 0x80028460 | Start an object's behaviour |
| `ObjFlyPathStep` | 0x8002ACC8 | Fly along a path |
| `ObjSoundZoneStep` | 0x8002ECEC | Sound zone by distance |
| `PropFallTask` | 0x8004976C | Knocked prop falls over |
| `ObjBounceRun` | 0x80049B84 | Falling, bouncing object |
| `AnimStart` / `AnimTask` | 0x800041AC / 0x800042E4 | Animation scripts |
| `ParticleUpdateTask` | 0x8003C2A8 | Move and free particles |
| `MarkerCreate` / `MarkerDraw` | 0x8003C6DC / 0x8003CABC | Racer markers |
| `PickupSpawnTask` | 0x80045A90 | Spawn nitro and cash pickups |
| `RewardGive` | 0x800464AC | Apply a pickup reward |

Headers: `offroad_scene.h` (`SceneObject`, `SceneModel`),
`offroad_object.h` (`SceneTask` and behaviour contexts, particles,
behaviour map, `AnimState`).

## Camera

**What it does.** Each view has a `Camera` (angles, matrix, eye) in
`gCameras`. Camera modes are tasks; each has a `CameraParams` preset
(angle offsets, distance, height, blend and follow rates). `CameraFollow`
places the eye behind and above the followed body and turns toward its
angles. A camera follower (a `Racer` record per view) runs the path code so
the camera knows its track position. Keyframe tracks drive the demo and
race-start cameras. Nitro pulls the camera back.

| Function | Address | Role |
| --- | --- | --- |
| `CameraTask` | 0x80004420 | Per-frame camera update |
| `CameraFollow` | 0x80004644 | Follow camera, pitch clamp in 1P modes 1 and 2 |
| `CameraKeyframeStep` | 0x80004C50 | Keyframed camera |
| `CameraAdjustToRoad` | 0x80006228 | Keep the camera clear of the road |
| `CameraUpdateFollower` | 0x80005D58 | Run the path code for the follower |
| `CameraStartRace` | 0x800072BC | Set up the cameras for a race |
| `CameraSetMode` | 0x8004CFA4 | Change camera mode |

Headers: `offroad_scene.h` (`Camera`), `offroad_camera.h`
(`CameraParams`, `CameraKeyTrack`).

## Drawing and graphics lists

**What it does.** `GfxBeginFrame` waits for a free buffer and sets up the
frame. `ObjDrawAll` walks the draw list, computes depth keys, fades by
distance, culls, picks the level of detail, builds the model matrix and
draws the faces, BSP trees and wheels. Vertices are transformed by
`VecTransformProject` into screen records. Faces are colour-indexed (CI4
or CI8) with RGBA5551 palettes. 2D drawing (HUD, text, sky) goes through
the `DrawBlit` screen quad. The sky is drawn as screen quads scrolled by the
camera, not as a 3D model. Display lists are built in two buffers and sent
to the RSP by the video thread.

| Function | Address | Role |
| --- | --- | --- |
| `GfxBeginFrame` | 0x80016A28 | Frame set-up |
| `ObjDrawAll` | 0x80011BD0 | Object render loop |
| `ModelDrawBsp` | 0x8001364C | BSP model, back to front |
| `ObjDrawWheel` | 0x80013908 | Wheel part and its sprites (medium) |
| `GfxDrawFace` | 0x80013E7C | One textured face |
| `GfxDrawMesh` | 0x80014820 | Mesh of up to 32 vertices |
| `GfxDrawSprite` | 0x80015160 | Screen quad (`DrawBlit`) |
| `VecTransformProject` | 0x80017370 | Transform and project points (medium) |
| `SkyLoad` / `SkyDraw` | 0x800175C0 / 0x8001775C | Sky backdrop (medium) |
| `MtxEuler` | 0x800433A4 | Rotation matrix from pitch, yaw, roll |
| `AngleSinCos` | 0x800421A8 | Sine and cosine of an angle |
| `GfxBeginList` / `GfxEndList` | 0x8004F538 / 0x8004F600 | Open and close a display list |
| `RspStartTask` | 0x8004FE8C | Start an RSP task |

Headers: `offroad_draw.h` (`DrawBlit`, `DrawSprite`, `DrawFace`,
`DrawVertex`, `TextGlyph`), `offroad_scene.h` (`MtxF34`, `SceneModel`).

## HUD, front end and menus

**What it does.** The race HUD draws time, lap, place, tachometer,
speedometer, gear, nitro and a progress strip (`HudDrawRace1P`, or
`HudDrawRace2P` per player). Text uses font slots and glyph tables. The
pause menu offers CONTINUE and QUIT. Most of the front end (title, menus,
record entry) is in the front-end overlay (overlay 5), loaded only outside
races; see [memory-map.md](memory-map.md).

| Function | Address | Role |
| --- | --- | --- |
| `HudDrawRace1P` | 0x800380E0 | One-player HUD |
| `HudDrawRace2P` | 0x80039160 | Two-player HUD |
| `HudDrawTachNeedle` | 0x8003A1A8 | Tachometer needle |
| `TextDraw` | 0x8002FDD0 | Draw a string |
| `TextDrawInt` | 0x80030544 | Draw a number |
| `PauseMenuUpdate` | 0x80041AC4 | Pause menu |
| `SpriteDrawFullScreen` | 0x8004D160 | Full-screen picture |
| `FrontEndMenuTask` | 0x8031C454 | Overlay menu task (medium) |

Headers: `offroad_draw.h`.

## Race flow and records

**What it does.** `RaceStartTask` sets up a race: assets, racers,
per-track tasks and the race-loop tasks. `RaceIntroTask` plays the intro
and the countdown. At the start, `RaceJudgeLaunchStep` rewards a good
launch (extra nitro) and punishes an over-revved one. Crossing the line
calls `RacerCountLap`; at the end, `RacerFinish` records the time and starts
the results. `ScoreBestTimeRank` ranks the time in the track's best-times
table. A demo race cycles tracks in attract mode. Clock functions run the
race timer and time limit.

| Function | Address | Role |
| --- | --- | --- |
| `RaceStartTask` | 0x80034A08 | Race set-up |
| `RaceIntroTask` | 0x80036974 | Intro and countdown |
| `RaceJudgeLaunchStep` | 0x80036DE0 | Launch judgement (medium) |
| `RacerCountLap` | 0x800371A8 | Count a lap |
| `RacerFinish` | 0x800371F4 | Finish, times, results |
| `RaceResultsStep` | 0x80035890 | Results screen |
| `ScoreBestTimeRank` | 0x80037A10 | Rank in the best-times table |
| `ClockTick` | 0x80007930 | Race clock |
| `DemoRaceStartTask` | 0x80032B7C | Demo race (medium) |
| `AnnouncerTask` | 0x80036420 | Announcer lines (medium) |

Headers: `offroad_race.h` (`RaceTime`, `RaceRecordTime`, `RaceTuning`,
`RaceTaskList`).

## Sound and music

**What it does.** The game's sound module (0x80046D80 - 0x80048310) sits
on top of the audio driver. A sound id is three times an index into
`gSoundDefs`, which names the sequence to play. There are six slots: slot 0
is music, slot 1 is for definitions that name it (speech among them), and
slots 2-5 are shared by effects. Engine sounds use sequencer tags 7 and 8.
A radio lets the player switch music tracks.

The audio driver (IDO code) has an audio manager that builds one audio
task per frame, a sequencer that runs tracks 120 times a second, a synth
driver that turns notes into SDK voices, and a sequence loader.

| Function | Address | Role |
| --- | --- | --- |
| `AudioStartup` | 0x8004FFA4 | Game-side audio start-up |
| `SoundPlay` | 0x80047668 | Play a sound |
| `SoundStart` | 0x80047A08 | Start a sound in a slot |
| `SoundUpdateEngine` | 0x80047E28 | Engine pitch bend and volume |
| `MusicPlayTrack` | 0x800473C4 | Play a music track |
| `SoundPlayAtRacer` | 0x80017F10 | Positional sound |
| `AudioInit` | 0x800502BC | Start the audio manager |
| `SeqStart` | 0x8005221C | Start a sequence |
| `SeqUpdateTracks` | 0x8005925C | Run the active tracks |
| `SynthNoteOn` | 0x8005B2E4 | Start voices for a note |

Headers: `offroad_sound.h`, `offroad_audio.h`, `offroad_sequencer.h`,
`offroad_synth.h`, `offroad_libaudio.h` (SDK libaudio records).

## Controllers, Controller Pak and rumble

**What it does.** `PadRead` reads both pads and remaps buttons.
`PadUpdateControls` turns buttons into input flags, throttle and brake,
view changes and gear selection, through a per-pad button map. Steering
uses a curve and a sensitivity setting. The Controller Pak holds the save
note; the pak routines run on a separate stack, switched with inline
assembly. A Rumble Pak is detected at init and pulsed by `RumbleTask`.

| Function | Address | Role |
| --- | --- | --- |
| `PadRead` | 0x8004D910 | Read both pads |
| `PadUpdateControls` | 0x800111EC | Buttons to controls |
| `PadReadSteering` | 0x80011748 | Stick to steering |
| `PlayerUpdateInput` | 0x80018CA0 | Shifter and link packet (medium) |
| `PakLoadSave` | 0x8004E248 | Read and check the save note |
| `PakWriteSave` | 0x8004E3F4 | Write the save (on the pak stack) |
| `PakInitPort` | 0x8004E680 | Init a port; detects a Rumble Pak |
| `RumbleStart` | 0x8004DC50 | Start a rumble |
| `RumbleTask` | 0x8004DDC4 | Pulse the motor |

Headers: `offroad_race.h` (`RacePad`, `RaceButtonMap`,
`RaceButtonRemap`), `offroad_racer.h` (`RacerControls`), `offroad_os.h`.

## Link play and arcade leftovers

Off Road Challenge came from an arcade game, and some of its machinery is
still in the N64 code. All entries below are (medium) confidence.

- **Link play.** `gLinkPackets` points at four slot records, one per
  linked machine. `LinkWaitTask` (0x8001968C) publishes this machine's slot
  and waits for the others; `RacerControlFromLink` (0x80019A00) drives a
  racer from its slot's controls. The `Link*` stubs (0x80048310 -) are
  empty. `HudJoinNowStep` (0x80034920) draws "JOIN NOW!".
- **Coins and credits.** `Credits*` and `ContinueTask` (0x8003371C) draw
  INSERT COINS and continue screens, with credit counts.
- **Audit hooks.** `ArcadeStubSet` (0x80048408) and `ArcadeStubCount`
  (0x80048410) are empty functions; the cabinet stored audit counters and
  operator settings there. `ArcadeValueGet` (0x80048388) returns four of the
  operator settings, which start at 0 and are raised only by a button-combo
  routine (`PadComboCounters`, 0x80011A3C, which has no caller). The ids are
  `ArcadeSettingId` and `ArcadeAuditId`, named from the labels on the
  arcade's own adjustment and audit screens.
- **Cabinet outputs.** `gCabinetLamps` gets lamp bits that nothing reads.
  `gRoadFeelRate` and `gRoadFeelLevel` are eased by the one-player HUD and
  never read (likely force-feedback values).

Header: `offroad_race.h` (`RaceLinkPacket`).
