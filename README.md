# Off Road Challenge (N64) Decompilation

A work-in-progress matching decompilation of **Off Road Challenge** (N64, US).
The goal is readable C that compiles back into a byte-identical ROM.

This repository contains **no game data**: no ROM, no extracted assets, no
SDK files or compilers, and no assembly generated from the ROM. You must
supply your own legally obtained ROM and toolchain.

Much of the work was done with AI coding assistants (OpenAI Codex, Anthropic
Claude). Recovered names, types and comments are research hypotheses: a byte
match shows the code compiles identically, not that a name is the original.

## Status

- Indexed code: 432,144 bytes in 1,083 function ranges.
- Semantic C: **424,268 bytes (98.2%)** in 1,039 ranges, each matching its
  retail bytes exactly; the rest is assembly.
- Of that, **423,276 bytes (97.9%)** is clean C with no inline asm at all;
  2 ranges (992 bytes, the Controller Pak open/init code) keep
  inline asm the original also needed to move `$sp` onto a separate stack,
  which C cannot express (`configs/offroad.us.inherent_asm.tsv`;
  `scripts/report_semantic_progress.py` reports these figures).
- 42 ranges (6,124 bytes) were hand-written assembly in the retail build
  (libultra `.s` routines, the compiler's 64-bit integer runtime and the
  game's context switch), listed in `configs/offroad.us.handwritten_asm.tsv`.
  Locally they are readable `.s` files, one per retail object; being
  disassembled from the ROM, they are not in this repository.
  Leaving those out, clean C covers **99.4% of compiler-generated code**.
- Game code (below `0x800501A0`) was built with KMC GCC using `-g`. Sources
  opt in with a `/* kmc-flags: -g */` marker. libultra code was not built
  with `-g`.
- The audio manager and sequencer at `0x800501A0`-`0x8005C2D0` were built
  with SGI IDO 5.3 (`-O2 -mips1`). Those sources carry `/* ido: 5.3 */`
  (the synth voice object also used the SDK's `-Wab,-r4300_mul`).
- IDO -O2 uses what it knows about functions defined earlier in the same
  file, so two IDO objects are kept whole as single ranges
  (`80057DB0` sequence player, `80059758` synth voices).
- A guide to the code (memory map, subsystems, main records, retail oddities,
  conventions) is in [`docs/game/`](docs/game/README.md).
- Readability work: the audio code and the game's sound module now have shared
  types and readable names in `include/offroad_sequencer.h`,
  `offroad_synth.h`, `offroad_audio.h` and `offroad_sound.h`. The rest of
  the code has about 1,900 function and global names in
  `include/offroad_names.h`, each with a short note on the evidence (names
  marked "(medium)" rest on less of it). The names are aliases of the
  address-based symbols that the build scripts use.

## Layout

| Path | Contents |
| --- | --- |
| `src/c_targets/` | Matched C, one file per function range |
| `src/nonmatching/` | Drafts that do not match yet, plus host-test helpers |
| `include/` | Project headers (types, scheduler, projection, ...) |
| `configs/` | Split config, symbol addresses, function index inputs, C replacement manifest |
| `scripts/` | Build, matching, analysis, m2c sweep, boundary recovery and test tools |
| `tests/` | Host-side C test harnesses |
| `offroad.us.sha1` | SHA-1 of the expected US ROM |

## Requirements

- The US ROM in big-endian `.z64` format at `baseroms/offroad.us.z64`. Check it
  with `sha1sum -c offroad.us.sha1`.
- The N64 SDK's KMC GCC toolchain (`sdk/partner106/...`) and libultra headers
  (`sdk/os20i/...`). Neither is distributed here; see `scripts/kmc_text_blob.py`
  for the expected paths. KMC runs under **Wine**.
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
make split      # disassemble the ROM with n64split (local, not committed)
make c-verify   # build the ROM with the C replacements and compare it
```

`configs/offroad.c_replacements.tsv` lists every indexed range. Ranges not yet
written in C are compiled from **assembly scaffolds** (`OFFROAD_GAS_EXACT`
files in `src/c_targets/`). Those scaffolds are disassembly of the ROM, so
**they are not committed**; they have to be generated locally from your own
split before a full rebuild can work (see `scripts/promote_raw_to_mnemonic.py`
and `scripts/sync_function_manifest.py`). A one-step regeneration script is
still to be written.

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
  `configs/offroad.us.function_label_ignores.txt` to recover real boundaries.
- Compiler-generated `.rodata` (jump tables, float pools such as the 2^32
  double for unsigned-to-float conversion) is mapped to its retail address,
  either in `scripts/kmc_text_blob.py` or with a per-source
  `/* kmc-rodata: 0xADDRESS SIZE */` marker. `scripts/audit_compiler_pools.py`
  checks every mapping against the ROM.
- IDO sources that use function-local `static` variables map the object's
  `.bss` to its retail address with `/* section: .bss 0xADDRESS */`.

## Credits

Structure loosely follows [pokemonsnap](https://github.com/ethteck/pokemonsnap).
Tooling draws on RetroReversing's n64split/sm64tools, n64sym, m2c, asm-differ,
ido-static-recomp and decomp-permuter.
