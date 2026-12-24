# Conventions

How things are named, the rules for editing matching source, and how to
check a change.

## Naming

### Address names and readable names

Every function and global has an address name: `func_80001DCC`,
`D_80103BF0`. Files, symbols, the linker scripts and the tests use these.
Readable names are `#define` aliases in the headers, so a rename never
touches the build:

```c
#define RacerPhysicsDrive func_8001D390 /* Main racer physics fn: ... */
```

Rules for the aliases:

- Each alias has a one-line note on the evidence for it. "(medium)" means
  likely, with less evidence.
- Game names are in `include/offroad_names.h`. The audio code and the sound
  module keep theirs in `offroad_sound.h`, `offroad_sequencer.h`,
  `offroad_synth.h` and `offroad_audio.h`.
- SDK functions and globals use their SDK names (`osCreateThread`,
  `alSynNew`, `__osPiGetAccess`). They were named from what the code does,
  not from symbol scans, which are unreliable for this ROM.
- Not aliased on purpose: compiler builtins (`memcpy`, `memset`, `strlen`,
  `sqrtf`), because an alias would change how calls compile; and `strchr`,
  because host `string.h` defines it as a macro. An SDK name that is also
  in the symbol file gets an alias like any other (the alias and the
  symbol must name the same address).
- Names that say little, on purpose:
  - `<Area>Unused<N>`: a function with no callers and no pointers anywhere
    in the ROM, the front-end overlay included (mostly empty), numbered in
    address order within its area.
  - `...Unused...` globals are written but never read; the note says where
    they are written.
  - A field or element of a named global that the code reads by its own
    address gets an alias that names the parent (`gTachLevel1` is
    `gTachLevel[1]`, `gPickupListHead` is word 1 of `gPickupList`). Writing
    the parent form instead can change the code.
- The front-end overlay (`src/frontend`) uses `Fe` for its functions and
  `gFe` for its globals (`FeMenuPush`, `gFeMenu`); its menu tables are
  `gFeMenu<Screen>` and its message pages `FeMsg<Message>`. The overlay's
  first names (`FrontEndMenuTask` ...) predate this and stay.
- Files that are assembly scaffolds (`OFFROAD_GAS_EXACT`) must not gain an
  `#include`.

### Prefixes

Functions start with their subsystem, then what they do:

| Prefix | Subsystem |
| --- | --- |
| `Racer` | Racer records, physics, collision |
| `Ai` | Computer drivers |
| `Path`, `Track` | Racing paths, track sections and loading |
| `Coll`, `Wheel` | Ground and collision queries |
| `Obj`, `Prop`, `Anim`, `Particle`, `Marker`, `Pickup`, `Reward` | Scene objects and behaviours |
| `Camera` | Cameras |
| `Gfx`, `Model`, `Sky`, `Sprite`, `Mtx`, `Angle`, `Vec` | Drawing and maths |
| `Hud`, `Text`, `Pause`, `FrontEnd`, `Credits`, `Continue` | Screen output and menus |
| `Race`, `Clock`, `Demo`, `Announcer`, `Countdown` | Race flow |
| `Sound`, `Music`, `Radio`, `MasterVolume` | The game's sound module |
| `Audio`, `Seq`, `Synth` | The audio driver |
| `Pad`, `Pak`, `Rumble`, `Player` | Controllers and paks |
| `Task`, `Dma`, `Video`, `Frame`, `Game`, `Boot` | Scheduler, DMA, threads, main loop |
| `Link`, `Arcade` | Link play and arcade leftovers |

Task code follows a pattern: `...Task` is the entry a task is created
with, `...Step` is a later step it resumes at, and `...Wait` is a step that
waits for something.

Globals start with `g` (`gRacers`, `gCameraMode`). Struct fields use
camelCase. Unknown fields are `unkNN` or `padNNN` (NN is the offset).

### Palette and image bases

Textures are colour-indexed. Images are CI4 (or CI8) with rows of 256
texels; palettes are big-endian RGBA5551. An object's binding is three
words:

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x48 | `paletteTable` | u32 palette offsets in colours, indexed by face byte 1 |
| 0x4C | `paletteBase` | palette address = `paletteBase + 2 * paletteTable[i]` |
| 0x50 | `imageBase` | image address = `imageBase + 128 * face row` (CI4) |

Older names had palette and image swapped in many places. The shared
headers and the `g*PaletteBase` / `g*ImageBase` globals now follow the
consumers. In `DrawBlit`, `palette` is at 0x04 and `texture` (the image) at
0x38. One pair is still unsettled (see
[retail-oddities.md](retail-oddities.md)) and is left unnamed.

### Angles, matrices and axes

- Angles are 32-bit binary angles: 2^32 is one full turn. Some code uses
  float degrees (for example `Racer.spinAngle`).
- Angle triples are always **pitch, yaw, roll**. `MtxEuler` rotates
  `angle[0]` about x and `angle[1]` about the vertical y. Two camera files
  once had yaw and pitch swapped; they were fixed.
- y is up. Body-frame offsets use x across, y up, z along the truck.
- 3x4 matrices (`MtxF34`, `Camera.mtx`) are rotation rows with the
  translation in column 3.
- 2D drawing uses a 512x400 screen with y down.

## Rules for matching edits

Every file in `src/c_targets/` and every module (`src/game/`, `src/audio/`,
`src/libultra/`, `src/frontend/`) compiles to
exactly the retail bytes. A
change that alters one byte breaks the ROM match. These rules keep edits
safe.

### Line layout matters with `-g`

Game code is built with KMC `-g`. The compiler puts a line label between
code from different source lines. The assembler does not schedule across
those labels and adds hazard `nop`s at them. So:

- Which statements share a line changes the output. Do not join, split or
  reflow code lines.
- When editing comments, keep the same number of lines. The project
  rewrote wrong comments "in place, line counts kept".
- Brace placement can matter too (for example a one-line `else x = ...;`).

IDO code (`/* ido: 5.3 */`) has no such line rule, but IDO `-O2` uses
facts about functions defined earlier in the same file, so keep whole
objects together.

### No steering forms

Do not write code whose only purpose is to push the compiler into the
right output, with no evidence in the retail code. Examples that are not
allowed: empty `asm` statements, register pins, scheduling-barrier macros,
dead assignments, copies that leave no trace in retail, identical if/else
arms written to change allocation, and a bare `do { } while (0)` added
only for its effect. Near misses that would need such forms stay parked in
`src/nonmatching/parked/`, with the form noted in the draft's header.

### Evidence-backed forms are fine, with a comment

Some source shapes look odd but are proven by the retail instructions.
These are allowed. Explain the evidence in a comment at the top of the
file. Examples in the tree:

- A constant held in a variable, when retail materialises it in a register
  (`func_80013450.c`: a hoisted `li 8` means a variable subscript).
- A single-use pointer copy, when retail moves the pointer at entry.
- Declaring address globals or parameters as `s32`.
- A named `do { } while (0)` macro when retail's registers pin the exact
  region (`func_8002D2A0.c`).
- Single-member union locals in `func_800332DC.c`, marked QUESTIONABLE in
  its header.

### Other rules

- **Keep retail bugs.** The source must do what retail does. Write the
  oddity down in a comment instead (see
  [retail-oddities.md](retail-oddities.md)).
- **Prototypes matter.** Declare a callee the way retail calls it. The
  argument count changes delay slots and register use.
- **`volatile` is evidence too.** Some globals are reloaded after every
  store in retail (pad state, the sound slots); they are declared
  `volatile`.
- **Types change scheduling.** Reading a field through a typed struct and
  reading `((u32 *)p)[n]` can compile differently (aliasing rules). Check
  the bytes after any type change.
- **One declaration per symbol.** Every global and function is declared
  once, in its subsystem header, with the type retail uses; source files
  do not keep their own `extern` copies or private type copies. When one
  function reads a symbol through another type, it uses a commented cast
  at that use. `python3 tools/ngcc/decl_check.py game|ido|lib|frontend`
  (a maintainers' tool, not in the public repository) compiles a
  whole region as one unit and lists symbols whose declarations disagree
  (three camera globals are known exceptions; see offroad_camera.h).
- **Headers affect many files.** A change to a shared header rebuilds
  every user. Check all of them, not only the file you meant to change.
- **Host tests quote source.** Some tests in `scripts/` quote lines of a
  source file or build its structs. If you change those lines, update the
  test, and do not remove or loosen any check.

## Checking a change

### The full ROM check

`make c-verify` is the final check. It builds the ROM with every C
replacement, then:

1. checks compiler-generated read-only data against the ROM
   (`scripts/audit_compiler_pools.py`),
2. checks the FX constructor data (`scripts/verify_fx_constructor_data.py`),
3. compares the built ROM with the base ROM (`scripts/check_match.sh`,
   which prints MATCH or MISMATCH).

It needs local inputs that the public repository does not include: the US
ROM at `baseroms/offroad.us.z64`, the SDK's KMC GCC under Wine, the IDO 5.3
static recompilation in `tools/ido/5.3/`, the n64split tools, and a local
split. In a fresh clone run `make setup` once: it splits the ROM, indexes
its functions and writes stand-ins from your ROM for the assembly the
repository leaves out (`src/generated/`, ignored by Git); see the top-level
README. A full rebuild is
slow (KMC runs under Wine). If KMC fails under Wine with "Error Code=487",
use a separate `WINEPREFIX`. Do not run other KMC jobs at the same time.

### One file or module

Maintainers use the native KMC replica (local only, see "Local-only tools"):

```sh
python3 tools/ngcc/score.py src/game/obj_list.c   # native KMC replica: every function of a module
python3 tools/ngcc/score.py src/c_targets/func_8003D0A0.c  # a function left in src/c_targets
```

A module's range must start and end on manifest rows. Normally it is one
whole retail object: a pad word follows it, or the next function starts a
new subject on a 16-byte boundary. Inside a module, function order and code
are the retail ones; declarations at the top are free.

A module has one declaration per symbol. When two functions of an object
need different qualifiers for the same global (volatile in one, plain in
the other) and no single declaration matches both, the function that
disagrees stays in src/c_targets and the object is split into modules
around it; the module header says so (camera.c, race_setup.c,
collision.c). A macro that changes between functions gets an #undef
before each new #define.

An assembly module (`.s`) uses the same `/* module: */` header and is put
through GNU as. Labels and calls can use the readable names: the build
swaps in the address names from the `#define` aliases before assembling.
Write ABI register names (`$a0`, `$t9`, `$ra`), keep coprocessor register
numbers (`mfc0 $t0, $12`) with a comment naming the register, use `.L`
labels inside a routine, and `.set NAME, offset` for structure fields
(context.s, exceptasm.s). A routine inside another routine's object needs
no `.globl` unless other code calls it. `score.py` scores a `.s` module like
any other.

Host tests read a function through `c_modules.function_source(name)` or
`resolve_includes(harness)`: a view with the module's declarations and that
function. Views of one module can share a harness (types and helpers are
guarded, extern declarations repeat). Mutation checks use
`c_modules.mutate(harness, name, old, new)`.

### One function

```sh
python3 scripts/asm_diff.py func_80001DCC           # report the diff
python3 scripts/asm_diff.py func_80001DCC --check   # fail on any byte difference
```

Reports go to `notes/asm-differ/<function>/`. The tool prefers a draft in
`src/nonmatching/` if there is one; use `--source` to pick a file. See
`docs/asm-differ.md`. Exact bytes over the whole range are what counts,
not a zero diff score.

### Coverage

```sh
python3 scripts/report_semantic_progress.py
```

### Host tests

Tests in `scripts/` that do not need the ROM:

- `scripts/test_*_host.py` (86 tests) compile matched C with the host C
  compiler and test its behaviour with stub callees. Run each one with
  `python3`. Eleven of them build with `-m32`, so they need a compiler that
  can target 32-bit x86. Some honour the `CC` environment variable.
- Several other `scripts/test_*.py` files test the tools and asset parsers
  with synthetic data.

Tests that need the ROM:

- `scripts/test_*_mips.py` (38 tests) run the retail MIPS code and the
  compiled code side by side under the `unicorn` emulator and compare the
  results. They need the ROM and the `unicorn` Python module (the project
  uses a virtual environment at `tools/venv-unicorn`).

Callees in these tests are test doubles. Passing tests show the C does what
the retail code does for the tested inputs; they do not run the game.

### Local-only tools

The maintainers also use tools under `tools/ngcc/` (for example `score.py`,
a fast native replica of the KMC toolchain, and `check_changed.py`). These
are not in the public repository. Public contributors should rely on
`make c-verify`, `scripts/asm_diff.py` and the host tests above.
