# Off Road Challenge (N64): a guide to the code

These pages are an overview for people who want to read or work on the
decompilation. They describe how the code is laid out, what each part of
the game does, the main data records, and the rules for changing a source
file without breaking the match.

Everything here comes from reading the code. None of it has been checked
in the running game. Names, types and comments are research results: a
byte match shows the code compiles to the same bytes, not that a name is
the one the original programmers used. Names marked "(medium)" in the
headers rest on less evidence.

## What the project is

The project is C source that compiles back into the retail US ROM, byte
for byte. Three toolchains were used for the retail build, and the project
uses the same ones:

| Code | Address range | Compiler |
| --- | --- | --- |
| Game code | 0x80000450 to 0x800501A0 | KMC GCC 2.7.2 with `-g` (debug line info) |
| Game audio driver (sequencer, synth driver, audio manager) | 0x800501A0 to 0x8005C2D0 | SGI IDO 5.3, `-O2 -mips1` |
| SDK libraries (libultra 2.0I, libaudio, libc, 64-bit runtime) | 0x8005C2D0 to 0x80069C60 | Rebuilt here with KMC GCC without `-g`; some routines were hand-written assembly |

The game-code boundary is often quoted as 0x80050000. The last two
game-side functions, `AudioStartup` (0x8004FFA4) and `SeqLoadAll`
(0x80050128), are KMC `-g` code, so the IDO region really starts at
0x800501A0.

Nearly all of the indexed code is now matching C. Current figures are in
the top-level `README.md` and come from `scripts/report_semantic_progress.py`.
A few ranges stay as assembly because they were hand-written assembly in
the retail build (`configs/offroad.us.handwritten_asm.tsv`), or because
they need something C cannot express (`configs/offroad.us.inherent_asm.tsv`).

## How the source is organised

| Path | Contents |
| --- | --- |
| `src/c_targets/func_<addr>.c` | One file per function range, named by its start address: the few functions that are not in a module (listed in the rows below, plus `memset` 0x80069800 and its wrapper 0x800698A0, whose object boundary the ROM does not show). |
| `src/game/<subject>.c` | Modules: one file per retail object, holding all its functions in address order. The first line after the title gives the range (`/* module: 0x80044300 0x80045940 */`); the build compiles the file once and cuts each function out by address. All game code (below 0x800501A0) is in 41 C modules and one assembly module except five functions: the parked 0x8003F464, and four functions whose volatile declarations conflict with the rest of their object (0x80006EE4, 0x80007088, 0x800332DC, 0x8003D0A0). `python3 scripts/c_modules.py list` lists the modules. |
| `src/audio/<subject>.c` | The IDO audio driver (0x800501A0-0x8005C2D0) as 14 modules, one per retail object, with the object's `/* ido: */` flags and `/* section: */` addresses. Left out: SeqFreeTrackBuffers 0x80056BD0 (parked; it is a whole object by itself). |
| `src/libultra/<dir>/<object>.c` | libultra and libaudio (KMC without `-g`, 0x8005C2D0-0x80069800) as 109 modules, one per retail object, named after the SDK archive member and grouped as ultralib does: `audio/`, `gu/`, `io/`, `libc/`, `os/`, `debug/`. Each title names the functions and the archive member. Object boundaries come from the pad words and 16-byte object alignment; where those disagree with the archive, the ROM wins (`contpfs.c` holds the bank select that is `pfsselectbank.o` in the archive). |
| `src/**/*.s` | Assembly modules: the 24 retail objects that were hand-written assembly, one `.s` file each, with register names, named labels and comments. `src/libultra/os/` (exception handler, interrupt masks, caches, TLB, CPU registers), `src/libultra/libc/` (bcopy, bzero), `src/libultra/gu/sqrtf.s`, `src/libgcc/` (the KMC 64-bit multiply and divide runtime), `src/game/context.s` (task context switch) and `src/audio/interrupt.s` (the audio driver's copy of the interrupt pair). They are disassembled from the ROM, so like the `OFFROAD_GAS_EXACT` scaffolds they are kept out of the public repository. |
| `src/nonmatching/` | Drafts that do not match yet (`parked/`) and helpers for host tests. |
| `include/offroad_*.h` | Shared records (types with offsets in comments) and readable names. |
| `include/offroad_names.h` | About 1,900 `#define` aliases from readable names to address names, each with a one-line evidence note. |
| `configs/offroad.c_replacements.tsv` | Every indexed function range and its size. |
| `scripts/` | Build, matching, analysis and test tools. |
| `tests/` | C harnesses used by the host tests. |

### Readable names are aliases

Symbols, file names, the linker scripts and the tests all use address
names (`func_80001DCC`, `D_80103BF0`). Readable names are macros on top:

```c
#define AiSteer func_80001DCC /* averages offset to the lane line ... */
```

So a source file can say `AiSteer(r)` and `gRacers[i]`, while the object
file still defines `func_80001DCC`. `offroad_names.h` is included at the end
of `offroad_types.h`. The subsystem headers (`offroad_sound.h`,
`offroad_sequencer.h`, `offroad_synth.h`, `offroad_audio.h`) hold their own
names. Some symbols keep their address names on purpose; see
[conventions.md](conventions.md).

### Markers at the top of a source file

| Marker | Meaning |
| --- | --- |
| `/* kmc-flags: -g */` | Compile with KMC `-g` (all game code). |
| `/* ido: 5.3 */` | Compile with IDO 5.3 (the audio driver). |
| `/* kmc-rodata: 0xADDR SIZE */` | Place this file's compiler-made read-only data (jump tables, float pools) at its retail address. |
| `/* section: .bss 0xADDR */` | Place an IDO file's function-local statics at their retail address. |
| `OFFROAD_TRAILING_ZERO_PADDING` | The range ends with zero padding that the build must keep. |
| `OFFROAD_GAS_EXACT` | An assembly scaffold made from the ROM, not C. These are generated locally and are not in the public repository. |

## The other pages

- [memory-map.md](memory-map.md): address ranges of the code areas, the
  data and BSS, the front-end overlay, and the main global tables.
- [subsystems.md](subsystems.md): what each part of the game does, its main
  functions, and the headers that hold its records.
- [records.md](records.md): the shared records (Racer, SceneObject, Camera,
  TrackSection, DrawBlit ...) with sizes and key fields.
- [retail-oddities.md](retail-oddities.md): bugs and leftovers found in the
  retail code.
- [conventions.md](conventions.md): naming conventions, the rules for
  matching edits, and how to check a change.

## Further reading

- `notes/naming-pass-20261208.md` (local research notes; may not be in
  every checkout) lists bugs and wrong old labels found during naming.
- `docs/asm-differ.md` explains the single-function diff tool.
