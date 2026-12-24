# Off Road Challenge (N64) Decompilation

A work-in-progress matching decompilation of **Off Road Challenge** (N64, US).
The goal is readable C that compiles back into a byte-identical ROM.

This repository contains **no game data**: no ROM, no extracted assets, no
SDK files or compilers, and no assembly disassembled from the ROM. You must
supply your own legally obtained ROM and toolchain.

> **Disclaimer:** this project was written with heavy AI assistance (OpenAI's Codex, and Anthropic's Claude through Claude Code). Every matched function compiles to the retail bytes and the full build is checked against the ROM, but recovered names, types and comments are research hypotheses: a byte match shows the code compiles identically, not that a name is the original. Review it as you would any AI-assisted code.

## Status

- Indexed code: 496,176 bytes in 1,302 function ranges: the main program
  and the front-end overlay (menus, truck select, best times; asset 0x05).
- **488,364 bytes (98.4%)** in 1,259 ranges are C that compiles to the
  retail bytes exactly. Of that, 487,372 bytes are clean C with no inline
  asm; 2 ranges (992 bytes, the Controller Pak open/init code) keep inline
  asm the original also needed to move `$sp` onto a separate stack
  (`configs/offroad.us.inherent_asm.tsv`).
- 41 ranges (6,060 bytes) were hand-written assembly in the retail build
  (libultra `.s` routines, the compiler's 64-bit integer runtime, the
  game's context switch); see `configs/offroad.us.handwritten_asm.tsv`.
  Leaving those out, clean C covers **99.4% of compiler-generated code**.
  Two more ranges (1,752 bytes) are still assembly.
- The front-end overlay has 232 functions; 219 are built from C
  (`src/frontend/`). The other 13 (`src/nonmatching/frontend/fe_main.c`)
  are drafts and are not yet indexed.
- `python3 scripts/report_semantic_progress.py` prints these figures.

### Compilers

- Game code and the front-end overlay were built with KMC GCC 2.7.2 using
  `-O2 -g`; sources opt in with a `/* kmc-flags: -g */` marker. libultra was
  not built with `-g`.
- The audio manager and sequencer at `0x800501A0`-`0x8005C2D0` were built
  with SGI IDO 5.3 (`-O2 -mips1`); those sources carry `/* ido: 5.3 */`.

### Readability

- Almost all code is grouped into modules, one per retail object, under
  `src/game/`, `src/audio/`, `src/frontend/` and `src/libultra/` (the SDK
  libraries, laid out like ultralib: `audio/`, `gu/`, `io/`, `libc/`, `os/`).
- About 2,200 functions and globals have names in `include/offroad_names.h`,
  each with a short note on the evidence (names marked "(medium)" rest on
  less of it). The names are aliases of the address-based symbols the build
  uses. Subsystem headers (`include/offroad_*.h`) hold the shared types.
- A guide to the code (memory map, subsystems, main records, retail oddities,
  conventions) is in [`docs/game/`](docs/game/README.md).

## Layout

| Path | Contents |
| --- | --- |
| `src/game/`, `src/audio/`, `src/frontend/`, `src/libultra/` | Matched C modules: one file per retail object |
| `src/c_targets/` | The few matched functions outside a module, one file per range |
| `src/nonmatching/` | Drafts that do not match yet, plus host-test helpers |
| `include/` | Shared types, names and subsystem headers |
| `configs/` | Split config, symbol addresses, function index inputs, C replacement manifest |
| `scripts/` | Build, matching, analysis, m2c sweep and test tools |
| `tests/` | Host-side C test harnesses |
| `docs/game/` | Guide to the code |
| `offroad.us.sha1` | SHA-1 of the expected US ROM |

## Requirements

- The US ROM in big-endian `.z64` format at `baseroms/offroad.us.z64`. Check
  it with `sha1sum -c offroad.us.sha1`.
- The N64 SDK's KMC GCC toolchain (`sdk/partner106/...`) and libultra
  headers (`sdk/os20i/...`). Neither is distributed here; see
  `scripts/kmc_text_blob.py` for the expected paths. KMC runs under
  **Wine**.
- IDO 5.3 for the `/* ido: 5.3 */` sources: the
  [ido-static-recomp](https://github.com/decompals/ido-static-recomp) Linux
  release unpacked into `tools/ido/5.3/`.
- `mips64-elf` binutils (assembler, objcopy, readelf, objdump).
- RetroReversing's n64split tools (`n64split`, `mipsdisasm`, ...) built into
  `tools/bin/`.
- Python 3. Some optional tools use their own virtual environments:
  [m2c](https://github.com/matt-kempster/m2c) for the decompilation sweep,
  `unicorn` for MIPS behaviour tests, and `asm-differ` for diffs.

## Building

```sh
make setup      # once: split the ROM, index its functions, write stand-ins
make c-verify   # build the ROM from the sources and compare it (prints MATCH)
```

`make setup` disassembles your ROM with n64split into `split/`, writes the
function index to `notes/`, and runs `scripts/generate_local_sources.py`.
That script writes a stand-in from your ROM into `src/generated/` for each
range whose source is not in the repository (the hand-written assembly and
the two remaining assembly ranges). Those files are ignored by Git and are
only used for ranges with no source in the tree, so every C file here is
compiled and compared.

`make c-verify` compiles every source listed in
`configs/offroad.c_replacements.tsv`, checks compiler-generated read-only
data against the ROM, and compares the built ROM with yours. A full build
takes a while because KMC runs under Wine. If KMC stops with
"Error Code=487", give it its own prefix: `WINEPREFIX=$PWD/tools/wine-kmc
make c-verify`.

## Useful tools

```sh
python3 scripts/report_semantic_progress.py          # coverage
python3 scripts/asm_diff.py func_XXXXXXXX            # diff one function's C against the ROM
python3 scripts/m2c_g_sweep.py OUT_DIR [--ido]       # m2c sweep (KMC -g, or IDO for the audio region)
python3 scripts/audit_split_functions.py             # ranges that branch into neighbours
python3 scripts/derive_function_starts.py            # recover function boundaries from code
python3 scripts/audit_compiler_pools.py              # compiler-generated rodata checks
```

## Matching notes

- With `-g`, KMC emits a line-number label between source lines, so the
  assembler cannot schedule across lines and adds hazard `nop`s there. Which
  statements share a line can change the output.
- n64split names every `j` target as a function. The index uses
  `configs/offroad.us.function_starts.tsv` and
  `configs/offroad.us.function_label_ignores.txt` to recover real
  boundaries.
- Compiler-generated `.rodata` (jump tables, float pools) is mapped to its
  retail address with a per-source `/* kmc-rodata: 0xADDRESS */` marker;
  `scripts/audit_compiler_pools.py` checks every mapping against the ROM.
- A module's `/* module: 0xSTART 0xEND */` line gives its retail range; it
  must start and end on rows of the replacement manifest.
- IDO -O2 uses what it knows about functions defined earlier in the same
  file, so IDO objects are kept whole.
- More in [`docs/game/conventions.md`](docs/game/conventions.md).

## Credits

Structure loosely follows [pokemonsnap](https://github.com/ethteck/pokemonsnap).
Tooling draws on RetroReversing's n64split/sm64tools, n64sym, m2c,
asm-differ, ido-static-recomp and decomp-permuter.
