# Shared records

The main data records, with their size, header, and key fields. This is a
summary: the headers list every field with its offset and an evidence
comment. Offsets are in hex. Fields called `unkNN` or `padNNN` in the
headers are still unknown.

All records follow the retail layout byte for byte, because the code reads
them at fixed offsets. Pointers are 4 bytes. Host tests that build these
records on a 64-bit machine either compile with `-m32` or check by field
name instead of offset.

## Racer records (`include/offroad_racer.h`)

### Racer (0x2F4 bytes)

One per truck in `gRacers` (0x80103BF0), players first. The camera
followers (`gCameraFollower`) are also `Racer` records.

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x000 | `flags` | Racer state flags |
| 0x004 | `truck` | Truck type |
| 0x00C | `slot` | Grid slot (indexes `gPlayerTuning`, `gMarkers`) |
| 0x010 | `body` | The truck's body object (`RacerBody`) |
| 0x014 / 0x018 | `physicsFunc` / `controlFunc` | Per-frame callbacks; swapped as the racer's state changes |
| 0x020 - 0x02C | `steer`, `throttle`, `brake`, `gear` | The control block (`RacerControls`) |
| 0x034 | `section` | Current track section (not the lap) |
| 0x038 | `path` | Current racing path (`TrackPath`) |
| 0x040 | `pathPoint` | Point on that path |
| 0x048 | `aiState` | AI flags; the top byte holds the AI place |
| 0x054 | `progress` | Track progress, used for places |
| 0x064 / 0x068 | `place` / `lap` | Race place and lap |
| 0x06C | `params` | Truck tuning (`RacerParams`) |
| 0x070 / 0x07C / 0x088 | `pos` / `vel` / `accel` | World position, velocity, acceleration |
| 0x094 | `angle[3]` | Pitch, yaw, roll |
| 0x0A0 / 0x0AC | `angVel` / `angAccel` | Angular rates |
| 0x0B8 | `wheelLoad[4]` | Eased vertical load per wheel |
| 0x0C8 | `groundedWheels` | Wheel contact mask |
| 0x0D8 | `rpm` | Engine rpm |
| 0x0E8 / 0x0F0 | `forwardSpeed` / `speed` | Speed along the body and total |
| 0x0FC | `grip[2]` | Front and rear grip, recover toward 1.0 |
| 0x104 | `airTime` | Frames with no wheel down |
| 0x110 | `spinAngle` | Accumulated spin or flip, in degrees |
| 0x114 | `steerAngle` | Front wheel angle |
| 0x118 | `wheel[4]` | Four `RacerWheel` records |
| 0x2B8 | `catchUpBoost` | Catch-up boost |
| 0x2BC / 0x2C8 | `nitroTimer` / `nitroCount` | Nitro state |
| 0x2D0 - 0x2E4 | `boost`, `driveRatio`, `torqueScale`, `gripScale`, `baseDriveRatio`, `speedBonus` | Engine and tyre multipliers; nitro, catch-up and AI pacing change them |
| 0x2E8 | `prevPos` | Position at the start of the frame |

Some older sources put the wheel array at 0x124, which is 0xC into each
wheel. The shared header settles it at 0x118.

### RacerWheel (0x68 bytes)

`spin` (rolling rate), `suspLen`, `localX`/`localY` (position in the body
frame), `radius`, `compression`, `worldPos`, `normal`, `groundPoint`,
`groundHeight`, `surface` (ground surface id), `surfaceFlags`,
`terrainFlags`, `groundObj`/`groundTri` (what it stands on), `cell`, and
`groundKey` (last ground hit, -1 for none).

### RacerParams (0xAC bytes)

A truck's tuning table (`Racer.params`, `gCurRacerParams`; `gTruckStats` has
one pointer per truck id, 12 in all, but only 11 distinct tables: trucks 2
and 9 share the one at 0x8006C824). Front and rear values come in pairs: suspension mount,
minimum and maximum; axle masses; wheel inertia; torque split; axle z
positions; half-tracks and grip. Also `cgHeight`, `wheelbase` and its
inverse, `steerRange`, `dragScale`, `bodyMass`, damping and inverse inertia
per axis, `gearRatio[4]` at 0x80, `engineTorque`, and spring, bump and
rebound per axle.

`invInertiaZ` at 0x7C is also gear 0's ratio slot: the physics reads
`gearRatio[gear - 1]`.

### Other racer records

| Record | Size | Notes |
| --- | --- | --- |
| `RacerControls` | 0x10 | steer, throttle, brake, gear. `Racer` 0x20-0x2F; one per pad in `gPadControls`; carried in link packets |
| `RacerTruckModel` | 0x10 | A truck's body template, texture sheet descriptor, palette and image base (`gTruckModels`) |
| `RacerVec3` | 0xC | x, y, z floats; the shared vector type |

## Scene records (`include/offroad_scene.h`)

### SceneObject (0x60 bytes)

The head of every scene object: props, truck parts, markers, particles.

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 / 0x04 | `next` / `listNext` | List links |
| 0x08 / 0x10 | `slot` / `prevSlot` | Slot indexes; some kinds keep pointers here, in either order |
| 0x14 | `flags` | Object flags (`gObjFlag*` masks) |
| 0x18 | `tag` | Placed objects: `(index << 24) | (section << 16) | 0x8000` |
| 0x1C | `kind` | Object kind; for props the top half is the placement index |
| 0x20 / 0x24 | `progress` / `cameraDelta` | Track distance, and its distance from the camera |
| 0x28 | `viewDepth[2]` | Depth key per view |
| 0x30 / 0x3C | `pos` / `angle[3]` | Position; pitch, yaw, roll |
| 0x48 / 0x4C / 0x50 | `paletteTable` / `paletteBase` / `imageBase` | Texture binding (see [conventions.md](conventions.md)) |
| 0x54 / 0x58 / 0x5C | `model` / `task` / `alpha` | Model, behaviour task, fade |

Macros `OBJ_TAG_HI`, `OBJ_KIND_HI`, `OBJ_TAG_INDEX` and `OBJ_SECTION` read
parts of `tag` and `kind` the way retail does.

### RacerBody (0xEC bytes)

A truck's body object (`Racer.body`). It starts with the same 0x60 bytes as
`SceneObject`, then: `dims`, `steerAngle`, `frontSpin`/`rearSpin`, axle
offsets `frontZ`/`frontY`/`rearZ`/`rearY`, four `BodyWheel` records at
0x80, `partModel` at 0xD0, and `chassisPos`/`chassisAngle[3]` at 0xD4/0xE0.
`RacerSyncBody` writes it; the object render loop reads it.

`BodyWheel` (0x14): lateral offset `x` (0x00), height `y` (0x04, a copy
of `RacerWheel.localY`), the wheel's model pointer (0x08; older sources
read it as a float `pos.z`), `sprites` (0x0C, pending particle sprites)
and `restY` (0x10).

### Other scene records

| Record | Size | Notes |
| --- | --- | --- |
| `SceneModel` | 0x30 | Model header: `radius`, bounding box `min`/`max`, last vertex index and vertex list, last normal index, last face index and face list |
| `Camera` | 0x48 | `angle[3]` (pitch, yaw, roll), `mtx[3][4]` (rotation rows, translation in column 3), `eye`. Two in `gCameras` |
| `MtxF34` | 0x30 | 3x4 float matrix: rotation rows, translation in column 3 |

## Camera records (`include/offroad_camera.h`)

| Record | Size | Notes |
| --- | --- | --- |
| `CameraParams` | 0x2C | A camera mode's parameters: `pitch`/`yaw`/`roll` offsets, `dist`, `height`, `blend[3]`, `followRate[3]`. Used by the presets and the per-view target and smoothed records |
| `CameraKeyTrack` | 0x10 | Keyframe track: count, key pointers, end times, durations |

## Track records (`include/offroad_track.h`)

| Record | Size | Notes |
| --- | --- | --- |
| `TrackPath` | at least 0x48 | A racing path (also `struct RacerPath`): point count, `left`/`right` road edges, up to three `prev` and `next` branches, `outerLeft`/`outerRight` outer edges, `dist` table and `baseDist`, `heading` table |
| `TrackSection` | 0x10 | `flags`, `id`, `backward`/`forward` window counts, `data` |
| `TrackSectionData` | variable | Boundary edges to the next and previous section, `groupCount[6]`, `itemCount`, then the items |
| `TrackItem` | 0x24 | One item of a section: `flags`, `model`, `progress`, `kind`, `refs`, `pos`, `yaw`. Serves as a placement, ground triangle, prop or guard-rail point |
| `TrackAiPace` | 0x8 | AI place threshold and bias |
| `TrackAiPaceRow` | 0x10 | `gAiPaceTable` row: two targets, speed bonus, torque scale |
| `TrackObjPoint` | 0x10 | Point of an object path with cumulative distance. Both path lists (`gFlyPathPoints`, `gTwoPointPathNodes`) are a count word followed by these points |
| `TrackObjKey` | 0x18 | Keyframe: position and rotation in degrees |

`TrackSection.flags`: bit 0 and the sign bit mark wrap points of the
section window; the value 2 (not bit 2) is tested by the ceiling
collision, by the surface sound code (sound 915) and by an edge speed cap;
8 is used by `RacerVelTowardPath`.

The item groups in `TrackSectionData`: group 1 is ground triangles, group 3
solid props, group 4 loose props.

## Collision and face records

| Record | Header | Size | Notes |
| --- | --- | --- | --- |
| `CollFace` | `offroad_collision.h` | 0x18 | Face of a collision or marker mesh: `tex`, `uv01`, `uv23`, `normal`, `vert[2]`. Halfwords read with `FACE_HI` / `FACE_LO` |
| `CollWheelSet` | `offroad_collision.h` | 0x60 | The triangles or objects the wheels stood on last frame |
| `DrawFace` | `offroad_draw.h` | 0x18 | Textured model face: `flags` (byte 1 indexes the palette table), `uv01`, `uv23`, `normal`, `row` (image row), `vert01`, `vert23` (vertex offsets, 3 x index) |

`CollFace` and `DrawFace` are the same 0x18-byte face record read at
different widths. The project keeps both views.

## Drawing records (`include/offroad_draw.h`)

| Record | Size | Notes |
| --- | --- | --- |
| `DrawBlit` | 0x3C | Screen quad for `GfxDrawSprite`: `flags`, `palette` (0x04), four corners on the 512x400 screen, `st[4]`, `texture` (image, 0x38). Flags: 0x100 textured, 0x200 texel coordinates, 0x2000 half transparent, 0x4000 CI8 |
| `DrawSprite` | 0x18 | HUD sprite sheet entry: flags, palette offset, width, height, column, row |
| `DrawSprite3D` | 0x4C | Sprite placed in 3D for `SpriteQuadDraw3D` |
| `DrawBspNode` | 0x1C | BSP node for `ModelDrawBsp`: a `DrawFace` whose plane splits the model, then the two child indices. Leaf types -1 to -4 stand for the wheels |
| `DrawVertex` | 0x18 | Projected vertex: view x, y, z and screen sx, sy |
| `TextGlyph` | 0x8 | Font glyph cell and width |
| `HudNeedleKey` | 0xC | Tachometer needle key: centre and angle |

## Tasks and object behaviours (`include/offroad_object.h`)

Every task is an `OffroadSchedulerItem` (0x4B0 bytes, `offroad_types.h`):

| Offset | Contents |
| --- | --- |
| 0x000 - 0x013 | Head (`GAME_TASK_HEAD`): `next`, `callback` (resume point), `entry`, `classMask`, `delay` |
| 0x014 - 0x067 | Task words; their meaning depends on the task |
| 0x068 - 0x0C7 | Saved registers (ra, sp, fp, gp, s0-s7, f20-f30) |
| 0x0C8 - 0x4AF | The task's stack (0x3E8 bytes) |

Object behaviour tasks keep their object at 0x14. Each behaviour has its
own type that repeats the head and names the words it uses:

| Record | Used by |
| --- | --- |
| `SceneTask` | Default object task: velocity, spin, landing sound, ground contact |
| `ObjBounceCtx`, `ObjTumbleCtx`, `ObjHopCtx`, `ObjSlideTrailCtx` | Falling, tumbling, hopping and sliding objects |
| `ObjFlyPathCtx`, `ObjFlyBankCtx`, `ObjFlySpinCtx`, `ObjDelayedFlyCtx` | Flying objects |
| `ObjMoveCtx`, `ObjDriftCtx`, `ObjKeyCtx`, `ObjKeyPathCtx` | Moving, drifting and keyframed objects |
| `ObjRiseCtx`, `ObjSlideCtx`, `ObjToppleCtx`, `ObjHoverCtx`, `ObjEmitterCtx` | Other behaviours |
| `PropFallCtx` | Knocked props falling over |
| `SoundZoneCtx` | Sound zone task; zones are `SoundZone` records (0x24) |

Other object records:

| Record | Size | Notes |
| --- | --- | --- |
| `Particle` | 0x28 | Live particle: next, sprite, the wheel it trails, offset, velocity, age |
| `ParticleSprite` | 0x60 | A particle's sprite object (SceneObject layout, different use of some words) |
| `AnimState` | 0x14 | An object animation state: next, object, timer, pc, script. 200 in `gAnimPool`; `ParticleSprite.anim` points to one |
| `ObjBehaviorEntry` | 0x8 | Behaviour map entry: tag and starter index (0xFFFF ends the map) |
| `ObjTemplateEntry` | 0x8 | Template base and offset |
| `ObjDListNode` | 0xC | View of a SceneObject on the double lists |

## Race records (`include/offroad_race.h`)

| Record | Size | Notes |
| --- | --- | --- |
| `RaceLinkPacket` | 0x24 | Link-play slot: header (slot state, game mode, flags), time and random index, racer flags, controls, init mask |
| `RacePad` | 0x6 | One controller's buttons, stick and error |
| `RaceButtonMap` | 0xA | Bit number of the button for each action: steer, accel, brake, shift up and down, nitro, view, radio |
| `RaceTime` | 0xC | Minutes, seconds, hundredths |
| `RaceRecordTime` | 0x14 | Best-times row: initials (medium), minutes, seconds, hundredths, truck (medium) |
| `RaceTuning` | 0x18 | A grid slot's six tuning words |
| `RaceTruckChance` | 0x8 | Truck and cumulative chance |
| `RaceTaskList` | 0x8 | Count and list of a track's tasks |

## Sound and audio records

| Record | Header | Size | Notes |
| --- | --- | --- | --- |
| `SoundDef` | `offroad_sound.h` | 0x8 | Sequence id, slot, flags, priority |
| `SoundSlot` | `offroad_sound.h` | 0x10 | Volume, sound id, flags, priority, priority scale |
| `SeqTrack` | `offroad_sequencer.h` | 0x50 | A playing track: state bits, program, pitch bend, volume, pan, reverb, tempo, timing, command pointer, call stack |
| `SeqConfig` | `offroad_sequencer.h` | 0x3C | Sequencer settings |
| `SynthRegion` | `offroad_synth.h` | 0x14 | Key range, sample, tuning and envelope for part of a program |
| `SynthVoice` | `offroad_synth.h` | 0x14 | A synth driver voice |

`offroad_libaudio.h` and `offroad_os.h` hold the SDK's own records
(`ALSynth`, `ALVoice`, `OSThread`, `OSMesgQueue`, `OSPfs` ...), written
from the layouts the code uses. They use the SDK's type and field names.

## Other records (`include/offroad_types.h`)

| Record | Size | Notes |
| --- | --- | --- |
| `OffroadDmaRequest` | 0x1C | DMA queue entry: links, ROM and RAM address, size, flags |
| `OffroadSchedulerItem` | 0x4B0 | A task (see above) |
| `OffroadSchedulerContext` | 0x60 | Saved registers of a task |
