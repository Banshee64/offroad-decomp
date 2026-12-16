# Retail oddities

Bugs, dead code and leftovers found while reading the retail code. The
matching source keeps every one of them, because it must compile to the
same bytes. Do not "fix" them in `src/c_targets/`.

All of these come from reading the code. None has been checked in the
running game, so the effect on play is a reading, not an observation.
Where the reading is uncertain, the entry says so.

## Likely bugs

| Function | Address | What happens |
| --- | --- | --- |
| `PathSnapNearest` | 0x80000F1C | The second midpoint uses `left[prev] + right[index]` instead of `right[prev]`, so the start heading follows the left edge, not the centre line. |
| `RacerPlaceOnGrid` | 0x800011E4 | The fallback ground height reuses a variable after it became the row distance, so the interpolation is wrong when no ground is found. |
| `RacerPhysicsPreRace` | 0x8001ADA4 | All four suspension heights use the front offset; the rear one is never read. |
| `ObjStartBehavior` | 0x80028460 | When no behaviour matches, it does `flags &= gObjFlagHasTask`, keeping only that bit, where every other user clears it with `&= ~`. |
| `ObjDriftAlongMtxTask` | 0x80029890 | Writes the same context word twice; the z velocity is never set. |
| `ObjFollowKeyframes` | 0x8002A788 | The third angle is wrapped using the second angle's sign test. |
| `MusicVolumeRestoreTask` | 0x8002F42C | Meant to raise the music again after a sound zone. `SoundSetVolume` scales the value before storing it and the next step starts from the stored value, so at the default setting the music gets quieter instead. |
| `RacerSurfaceSoundTask` | 0x8003B138 | `vol2 = -vol1` in the rolling-sound branch, copied from the skid branch. No audible effect is expected. |
| `SurfaceSoundStart` | 0x8003B0AC | Sets volume words on the creating task, not on the new tasks. Harmless. |
| `CollItemHeightYaw`, `CollObjHeightYaw`, `CollShapeHeightMesh` | 0x8003FA8C, 0x8003FE94, 0x8003E9DC | Test `gObjLastAlloc` (0x8012C334, the last object allocated) as if it were the face-hit flag. |
| `CollShapeHeightMesh` | 0x8003E9DC | Tests an x bound against 1.0 where its siblings use 0.0. |
| `CollObjHeightYaw` | 0x8003FE94 | On the flags-bit-0 path the surface pointer is never set. |
| `RacerUpdateCells` | 0x8001856C | Passes a value that is never set (retail never writes the register). |
| `RaceRewardsReset` | 0x80045980 | Clears what looks like row 1 of a reward table and the random index, never row 0. The table layout is not proven. |
| `ObjRelinkChildrenSel` | 0x80045650 | Can link a list record to itself when both children are active and the second is nearer. |
| `TrackObjectsRestart` | 0x800487FC | Copies one more section word than `TrackLoad` (`<=` against `<`). Possible bug. |
| `ObjDrawAll` | 0x80011BD0 | With object flag 2 it writes `pos.z` into `gModelViewMtx[1][3]` (the y translation). |
| `SeqAddCallback` | 0x80052DA0 | Never sets the new entry's `active` bit, so `SeqOpCallback` skips it. |
| `SynthReverb` | 0x8005AA88 | Calls `alSynSetPan`, so changing a playing voice's reverb moves its pan instead. |
| `SeqFreeTrackBuffers` | 0x80056BD0 | The loop that frees instances is bounded by the track count (the low byte of gSeqMaxTracks), not gSeqMaxInstances as in SeqStart. (This IDO function is still parked: not matched.) |
| Controller Pak stack switch | 0x8004E3F4, 0x8004E680 | The pak stack grows down from `gCabinetLamps` (0x80094960), and the saved stack pointer is stored in that word. The lamp bits are never read, so this has no visible effect. |

## Tests that are always true, values that are always zero

| Function | Address | What happens |
| --- | --- | --- |
| `ObjFindNearestAt` | 0x80040C68 | Tests `D_8007F9B8 != 0x8000`, but that word holds 0xFFFF, so the test is always true. |
| `RacerPhysicsDrive` | 0x8001D390 | `D_800881E8` is reset to 0 and only scaled afterwards, so the term it adds is always 0. |
| `gSynthDecayEnabled` | 0x80084B20 | Has no known writer, so `SynthEndAttack` never decays: voices stay at their attack level. |
| `gLinkSlotMaskInit` | 0x8009496C | A BSS word never written; always 0 when `GameModeStartTask` copies it (medium). |

## Unread or mismatched arguments

| Function | Address | What happens |
| --- | --- | --- |
| `ObjBounceRun` | 0x80049B84 | Calls `CollSectionItemsHeight` with five arguments; it reads four. |
| `CameraModeTimeSplit` | 0x800051F8 | Passes `CameraAdjustToRoad` a second argument it does not take. |
| `SoundPlayAtRacer` | 0x80017F10 | Calls `SoundPlayScaledForPlayer` (0x800475FC) with three arguments; it takes four. |
| `RacerSyncBody` | 0x80018848 | Passes an integer where `BodyAngleStep` takes a float. Our prototype or the original's: unverified. |

## Code that reads a fixed entry where a varying one seems meant

| Function | Address | What happens |
| --- | --- | --- |
| `AiStartControl` | 0x80001830 | Floors each CPU truck's torque scale and speed bonus at 0.85 times those of `gRacers[0]`, and tests `gRacers[0].flags`, whoever the player is. |
| `AiPaceMode` | 0x80003EC4 | Reads `gPlayerRacers` as one word, so the reference racer is always player 1's. |
| `CameraStartRace` | 0x800072BC | Inside the per-player loop it sets both players' `gPadViewFlag` words, not just the current one. |
| `AiTruckGroupMark` | 0x80037E3C | Marks which truck groups hold the player's trucks using the first track's `gAiTruckChances` table, whatever the current track. `RaceChooseAiTrucks` then rolls from the current track's table. |

## Dead and unused code

| Function or data | Address | Notes |
| --- | --- | --- |
| `MtxMulAcc33` | 0x80042074 | No caller. A 3x3-by-3x4 multiply-accumulate that resets its input and output pointers for every column, so it is not a real matrix product. |
| `RandSkip` | 0x8004671C | No caller. Does not mask the table index. |
| `PadComboCounters` | 0x80011A3C | No caller. Button combos that raise four arcade operator settings (see below). |
| Master volume (`gMasterVolume` and `MasterVolume*`) | 0x80046EB0 - | Adjusted by buttons and faded at the end of a race, but only reaches the empty `ArcadeStubSet`, so it has no effect. |
| `gSoundZone28BSteps` | 0x8006D708 | Counter with no reader (medium). |
| `SeqDebug*` | 0x800574B0 - | Debug strings of '0' and '1' per instance, track or voice. |

## Arcade leftovers

Off Road Challenge began as an arcade game. These parts of the N64 code
make the most sense as cabinet features. The first two are confirmed by the
arcade program (revision 1.63), which uses the same ids; the rest are medium
confidence:

- `ArcadeStubSet` (0x80048408) and `ArcadeStubCount` (0x80048410) are empty
  functions. The cabinet kept audit counters in battery-backed RAM: plays,
  continues, expired races, wins per truck and track, credits
  (`ArcadeAuditId`, named from the arcade's audit screens).
- `ArcadeValueGet` (0x80048388) returns four arcade operator settings:
  `gArcadeDifficulty`, `gArcadeStartBonusTime`, `gArcadeCheckpointBonusTime`
  and `gArcadeContinueCash`. They start at 0 and only the uncalled
  `PadComboCounters` raises them. Every other setting reads as 0, so the
  linked-play free race can never be awarded and the first-place one is never
  announced.
- The far limits `gObjFarLimit` (47296) and `gVertFarLimit` (63680) are
  copied by `ObjPoolInit` to words that nothing reads; the arcade compares
  object and corner depths with its copies.
- `gCabinetLamps` (0x80094960) gets lamp bits (start prompt, chosen view,
  link-slot blink) that nothing reads.
- `gRoadFeelRate` (0x8012C51C) and `gRoadFeelLevel` (0x8012C5A4) are eased by
  the one-player HUD and never read, likely force-feedback values. The
  two-player HUD never updates them.
- Coin and credit screens: `Credits*`, `ContinueTask` (0x8003371C).
- Link play: `gLinkPackets`, the "JOIN NOW!" code (`HudJoinNowStep`,
  0x80034920) and the empty `Link*` stubs.

## Names that may be wrong

- `gDigitPaletteBase` (0x800907E4) and `gDigitImageBase` (0x80095F90) are swapped:
  the first is the digit sheet's palette base (the HUD draw code adds
  `2 * palette` to it), the second its image base (`128 * row`). They are
  left as they are until the HUD files can be renamed with them.
- `gContinuePlayer` (0x8006DA14) is also the current player of the front-end
  truck select (`TruckSelectReadButton`, the overlay's stick and pick code),
  so it is more likely a "current menu player" than a continue index.

Settled (2026-12-13):

- 0x80007A20 is `TruckSelectReadButton` (was `ContinueReadButton`): its only
  caller, the overlay-5 truck-select handler at 0x80310254, passes a choice
  0-3 to 0x8030E308, which looks the truck up in `gDefaultRacerTrucks`.
- Sheet descriptors are {palette meta, palette address, image meta, image
  address}. `AssetDescUnpack` returns the palette (`AssetPaletteAddr`,
  0x80040E3C) and stores the image (`AssetImageAddr`, 0x80040E4C); the font
  slots follow the same rule. `gFontSlotTexels`/`gFontSlotPalettes` and the
  track object bases (now `gTrackObjPaletteBase`, `gTrackObjImageBase`,
  `gTrackObjPaletteTable`) had been swapped and are renamed.
- 0x80105FA4 is `gParticle2ImageBase` (written by `ParticleInit`, read by
  `ParticleInitWheelAlt`), and 0x80105FA0 is `gTextCellWidth`. The place-table
  code that reads them as racer pointers is `gRacersByPlace[i - 1]` (or
  `[i - 2]`, `[i + 1]`): GCC folds the constant into the address. Those files
  now index `gRacersByPlace` and are still byte-exact.
- `RacerPhysicsDrive` calls `RacerRumblePulse` with the racer only; the
  two-argument call was our prototype (the one-argument call is byte-exact).
- `gTruckStats` has 12 pointers (one per truck) to 11 distinct `RacerParams`
  tables: trucks 2 and 9 share one.
- `TaskCreateRawAfter` (80043D68) stores `item->next` into
  `activeSchedulerItemHead->next` where `TaskCreateAfter` moves the head to
  `item->next`; when the item is the head, its link is written onto itself and
  the item stays at the head of the list.
- `SurfaceSoundStart` (8003B0AC) writes 255 into words 9 and 12 of the task
  that calls it, not of the tasks it creates.
- `RewardDisplayTask` (800462F8) draws the two-player banner only when
  `gViewIndex != slot`, so each player sees the other's reward.
- `RaceFinishTask` reads `gPlayerRacers[1]` for the single-player average
  speed.
- `ObjDriftAlongMtxTask` (80029890) stores the y term and then the y term
  times the matrix z into the same task word 9, and passes an uninitialised
  float.
- `SoundPlayAtRacer` (80017F10) calls `SoundPlayScaledForPlayer` with four
  arguments; our earlier prototype had three, and the fourth (`found`) was
  already in a3 in retail.
