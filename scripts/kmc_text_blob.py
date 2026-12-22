#!/usr/bin/env python3
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path


KMC_FLAGS = ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0"]
# Per-source extra flags, e.g. "/* kmc-flags: -g */". Retail game code shows
# the assembler behavior of -g: two NOPs after every mfhi/mflo and unfilled
# return delay slots. Only whitelisted flags are accepted.
KMC_FLAGS_RE = re.compile(r"/\*\s*kmc-flags:([^*]*)\*/")
KMC_EXTRA_ALLOWED = {"-g"}
# Per-source runtime address of the compiler's .rodata (jump tables, float
# pools) and its payload size, e.g. "/* kmc-rodata: 0x80087B28 44 */".
# Checked against the ROM by audit_compiler_pools.py.
KMC_RODATA_RE = re.compile(r"/\*\s*kmc-rodata:\s*(0x[0-9A-Fa-f]{8})(?:\s+(\d+))?\s*\*/")
# SDK code in 0x80050000-0x8005C2D0 (audio driver) was built with SGI IDO,
# not KMC: "/* ido: 5.3 */" compiles the source with the ido-static-recomp
# binaries in tools/ido/VERSION (not distributed). Extra flags may follow
# the version and replace the defaults (-O2, and -mips1: retail keeps loads
# out of jal delay slots and pads load-use hazards with nops).
IDO_RE = re.compile(r"/\*\s*ido:\s*(5\.3|7\.1)([^*]*)\*/")
IDO_FLAGS = ["-c", "-G", "0", "-non_shared", "-Xfullwarn", "-Xcpluscomm"]
# -Wab,-r4300_mul: the SDK's VR4300 multiply-bug workaround (the assembler
# puts a nop after mul.s/mul.d where the next instruction could trip it).
IDO_EXTRA_ALLOWED = {"-O1", "-O2", "-O3", "-g", "-g3", "-mips1", "-mips2", "-Wab,-r4300_mul"}
# Per-source runtime address of the object's static storage, e.g.
# "/* section: .bss 0x8008DAE8 */". IDO register-promotes function-local
# statics and writes them back at loop exits; retail keeps those statics at
# fixed addresses, so the source declares them in retail layout order and
# maps the section base. Wrong layouts change the patched .text and fail
# the byte comparison.
SECTION_MARKER_RE = re.compile(r"/\*\s*section:\s*(\.bss|\.data)\s+(0x[0-9A-Fa-f]{8})\s*\*/")
RELOC_RE = re.compile(
    r"^\s*([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+"
    r"(R_MIPS_(?:HI16|LO16|26|PC16))\s+[0-9a-fA-F]+\s+(\S+)"
)
RELOC_SECTION_RE = re.compile(r"^Relocation section '([^']+)' ")
ADDR_NAME_RE = re.compile(r"^(?:D|func)_([0-9A-Fa-f]{8})$")
LOCAL_ADDR_NAME_RE = re.compile(r"^L([0-9A-Fa-f]{8})$")
SYMBOL_ADDR_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(0x[0-9A-Fa-f]+);")
ELF_FUNC_RE = re.compile(
    r"^\s*\d+:\s+([0-9a-fA-F]+)\s+(\d+)\s+FUNC\s+\S+\s+\S+\s+\d+\s+(\S+)\s*$"
)
RAW_WORD_RE = re.compile(r"\.word\s+(0x[0-9A-Fa-f]{8})")
ASM_STRING_RE = re.compile(r'"((?:[^"\\]|\\.)*)"')
# Runtime locations for compiler-generated sections retained from the base ROM.
SECTION_SYMBOL_ADDRS = {
    # Five unsigned tuning-value conversions; five verified 2^32 doubles.
    "func_80031B08": {".rodata": 0x80087798},
    "func_80031C9C": {".rodata": 0x800877C0},
    # Race-result state switch: 8-word jump table right after 80031C9C's pool.
    "func_80032630": {".rodata": 0x800877C8},
    # Three unsigned-to-float conversions; three verified 2^32 doubles.
    "func_80035358": {".rodata": 0x80087900},
    "func_80046814": {".rodata": 0x800879D0},
    "func_80046964": {".rodata": 0x800879D8},
    # Unsigned digit loop (u32 to float); verified 2^32 double.
    "func_80030718": {".rodata": 0x80087558},
    # Unsigned value split for printing (u32 to float); verified 2^32 double.
    "func_80030544": {".rodata": 0x80087550},
    # Four-word game-code constant pool; verified against the ROM.
    "func_8003AF08": {".rodata": 0x80087960},
    # Unsigned D_800963B8 to float; verified 2^32 double.
    "func_8004D1B4": {".rodata": 0x80087A50},
    # Controller Pak result switches: two jump tables (6 + 7 words).
    "func_8004E248": {".rodata": 0x80087A60},
    # osAiSetFrequency's unsigned-int-to-float conversion uses this SDK pool.
    "func_8005D6B0": {".rodata": 0x80087C60},
    # __osViSwapContext's unsigned field-scale conversion uses this SDK pool.
    "func_8005E110": {".rodata": 0x80087C70},
    "func_80060F10": {".rodata": 0x80087C80},
    "func_80062E74": {".rodata": 0x80087D28},
    "func_80064220": {".rodata": 0x80087D70},
    "func_80064B40": {".rodata": 0x80087DB8},
    "func_80064C44": {".rodata": 0x80087DD0},
    "func_800650E0": {".rodata": 0x80087E60},
    "func_800652CC": {".rodata": 0x80087E68},
    "func_80065390": {".rodata": 0x80087E90},
    "func_80065754": {".rodata": 0x80087EA0},
    "func_80065944": {".rodata": 0x80087ED0},
    "func_80065ED8": {".rodata": 0x80087ED8},
    "func_80065F70": {".rodata": 0x80087EF0},
}


def extra_kmc_flags(source: Path) -> list[str]:
    match = KMC_FLAGS_RE.search(source.read_text(errors="replace"))
    flags = match.group(1).split() if match else []
    flags += os.environ.get("OFFROAD_KMC_EXTRA_FLAGS", "").split()
    bad = [flag for flag in flags if flag not in KMC_EXTRA_ALLOWED]
    if bad:
        raise SystemExit(f"unsupported kmc-flags: {' '.join(bad)}")
    return list(dict.fromkeys(flags))


def ido_settings(source: Path) -> tuple[str, list[str]] | None:
    match = IDO_RE.search(source.read_text(errors="replace"))
    if not match:
        return None
    flags = match.group(2).split()
    if not any(flag.startswith("-O") or flag.startswith("-g") for flag in flags):
        flags.append("-O2")
    if not any(flag.startswith("-mips") for flag in flags):
        flags.append("-mips1")
    bad = [flag for flag in flags if flag not in IDO_EXTRA_ALLOWED]
    if bad:
        raise SystemExit(f"unsupported ido flags: {' '.join(bad)}")
    return match.group(1), flags


def source_section_addrs(symbol: str, source: Path) -> dict[str, int]:
    mapped = dict(SECTION_SYMBOL_ADDRS.get(symbol, {}))
    match = KMC_RODATA_RE.search(source.read_text(errors="replace"))
    if match:
        mapped.setdefault(".rodata", int(match.group(1), 16))
    for name, addr in SECTION_MARKER_RE.findall(source.read_text(errors="replace")):
        mapped.setdefault(name, int(addr, 16))
    return mapped


def run(cmd, **kwargs):
    return subprocess.run(
        cmd,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        **kwargs,
    )


def decode_c_string(text: str) -> str:
    return bytes(text, "utf-8").decode("unicode_escape")


def inline_asm_text(source: Path) -> str:
    text = source.read_text()
    return "\n".join(decode_c_string(match.group(1)) for match in ASM_STRING_RE.finditer(text))


def raw_word_blob(source: Path, byte_count: int) -> bytes | None:
    text = source.read_text()
    if ".word" not in text or "__asm__" not in text:
        return None

    asm_text = inline_asm_text(source)
    significant = [
        line.strip()
        for line in asm_text.splitlines()
        if line.strip() and not line.strip().endswith(":")
    ]
    if not significant:
        return None
    if not all(line.startswith(".word ") for line in significant):
        return None

    words = [int(match.group(1), 16) for match in RAW_WORD_RE.finditer(asm_text)]
    data = b"".join(word.to_bytes(4, "big") for word in words)
    if len(data) < byte_count:
        raise SystemExit(f"{source} emitted {len(data)} raw bytes, expected at least {byte_count}")
    return data[:byte_count]


def write_blob_wrapper(asm_out: Path, bin_out: Path, symbol: str) -> None:
    rel_bin = os.path.relpath(bin_out, asm_out.parent)
    asm_out.write_text(
        ".set noat\n"
        ".set noreorder\n\n"
        ".section .text80000400, \"ax\"\n"
        f".global {symbol}\n"
        f"{symbol}:\n"
        f'.incbin "{rel_bin}"\n'
    )


def trailing_zero_padding(source: Path, available: int, byte_count: int) -> bytes:
    """Return explicitly requested zero-only alignment padding, if applicable."""
    missing = byte_count - available
    if (missing <= 0 or missing > 16 or
            "OFFROAD_TRAILING_ZERO_PADDING" not in source.read_text()):
        return b""
    return b"\0" * missing


def load_symbol_addresses(repo: Path) -> dict[str, int]:
    symbols: dict[str, int] = {}

    symbol_addrs = repo / "configs" / "offroad.us.symbol_addrs.txt"
    if symbol_addrs.exists():
        for line in symbol_addrs.read_text().splitlines():
            match = SYMBOL_ADDR_RE.match(line.strip())
            if match:
                symbols[match.group(1)] = int(match.group(2), 16)

    manual_labels = repo / "configs" / "offroad.us.manual_labels.tsv"
    if manual_labels.exists():
        for line in manual_labels.read_text().splitlines()[1:]:
            parts = line.split("\t")
            if len(parts) >= 2:
                symbols[parts[1]] = int(parts[0], 16)

    return symbols


def resolve_symbol(name: str, symbols: dict[str, int]) -> int | None:
    match = ADDR_NAME_RE.match(name)
    if match:
        return int(match.group(1), 16)
    match = LOCAL_ADDR_NAME_RE.match(name)
    if match:
        return int(match.group(1), 16)
    return symbols.get(name)


def read_function_symbol(readelf: str, obj_out: Path, symbol: str) -> tuple[int, int]:
    result = run([readelf, "-sW", str(obj_out)])
    if result.returncode != 0:
        raise SystemExit(result.stdout)
    for line in result.stdout.splitlines():
        match = ELF_FUNC_RE.match(line)
        if match and match.group(3) == symbol:
            return int(match.group(1), 16), int(match.group(2))
    raise SystemExit(f"cannot locate ELF function symbol {symbol} in {obj_out}")


def patch_word_imm16(data: bytearray, offset: int, imm: int) -> None:
    word = int.from_bytes(data[offset : offset + 4], "big")
    word = (word & 0xFFFF0000) | (imm & 0xFFFF)
    data[offset : offset + 4] = word.to_bytes(4, "big")


def read_imm16(data: bytes, offset: int) -> int:
    imm = int.from_bytes(data[offset + 2 : offset + 4], "big")
    return imm - 0x10000 if imm & 0x8000 else imm


def patch_known_relocations(
    repo: Path,
    readelf: str,
    obj_out: Path,
    full_bin: Path,
    section_addr: int,
    section_symbol_addrs: dict[str, int] | None = None,
) -> None:
    relocations = run([readelf, "-rW", str(obj_out)])
    if relocations.returncode != 0:
        raise SystemExit(relocations.stdout)
    if "There are no relocations in this file." in relocations.stdout:
        return

    symbols = load_symbol_addresses(repo)
    entries = []
    relocation_section = None
    section_symbol_addrs = section_symbol_addrs or {}
    for line in relocations.stdout.splitlines():
        section_match = RELOC_SECTION_RE.match(line)
        if section_match:
            relocation_section = section_match.group(1)
            continue
        if relocation_section not in (".rel.text", ".rela.text"):
            continue
        match = RELOC_RE.match(line)
        if not match:
            continue
        offset = int(match.group(1), 16)
        reloc_type = match.group(2)
        symbol_name = match.group(3)
        symbol_addr = (
            section_addr
            if symbol_name == ".text"
            else section_symbol_addrs.get(symbol_name, resolve_symbol(symbol_name, symbols))
        )
        if symbol_addr is None:
            raise SystemExit(
                f"{obj_out} emitted relocation for unknown symbol {symbol_name}; "
                "raw .text wrapping is unsafe\n"
                f"{relocations.stdout}"
            )
        entries.append((offset, reloc_type, symbol_name, symbol_addr))

    unparsed_relocs = []
    relocation_section = None
    for line in relocations.stdout.splitlines():
        section_match = RELOC_SECTION_RE.match(line)
        if section_match:
            relocation_section = section_match.group(1)
            continue
        if (
            relocation_section in (".rel.text", ".rela.text")
            and "R_MIPS_" in line
            and not RELOC_RE.match(line)
        ):
            unparsed_relocs.append(line)
    if unparsed_relocs:
        raise SystemExit(
            f"{obj_out} emitted unsupported relocations; raw .text wrapping is unsafe\n"
            + "\n".join(unparsed_relocs)
        )

    data = bytearray(full_bin.read_bytes())
    for index, (offset, reloc_type, symbol_name, symbol_addr) in enumerate(entries):
        if reloc_type == "R_MIPS_HI16":
            matching_lo = next(
                (
                    later_offset
                    for later_offset, later_type, later_name, _ in entries[index + 1 :]
                    if later_type == "R_MIPS_LO16" and later_name == symbol_name
                ),
                None,
            )
            if matching_lo is None:
                raise SystemExit(f"unpaired HI16 relocation for {symbol_name}")
            # REL addend AHL = (AHI << 16) + (s16)ALO, e.g. `sym - 0x80000000`.
            addend_hi = int.from_bytes(data[offset + 2 : offset + 4], "big") << 16
            value = (symbol_addr + addend_hi + read_imm16(data, matching_lo)) & 0xFFFFFFFF
            imm = (value + 0x8000) >> 16
        elif reloc_type == "R_MIPS_LO16":
            imm = symbol_addr + read_imm16(data, offset)
        elif reloc_type == "R_MIPS_26":
            word = int.from_bytes(data[offset : offset + 4], "big")
            value = symbol_addr + ((word & 0x03FFFFFF) << 2)
            word = (word & 0xFC000000) | ((value >> 2) & 0x03FFFFFF)
            data[offset : offset + 4] = word.to_bytes(4, "big")
            continue
        elif reloc_type == "R_MIPS_PC16":
            addend = read_imm16(data, offset) << 2
            displacement = symbol_addr + addend - (section_addr + offset)
            if displacement % 4:
                raise SystemExit(f"unaligned PC16 relocation for {symbol_name}")
            patch_word_imm16(data, offset, displacement >> 2)
            continue
        else:
            raise AssertionError(reloc_type)
        patch_word_imm16(data, offset, imm)

    full_bin.write_bytes(data)


def pure_asm_blob(repo: Path, source: Path, symbol: str, byte_count: int, bin_out: Path) -> bytes | None:
    text = source.read_text()
    if "__asm__" not in text or ".word" in text:
        return None
    if "OFFROAD_GAS_EXACT" not in text:
        return None
    if ": :" in text or ':"' in text or ': "' in text:
        return None

    assembler = shutil.which("mips64-elf-as")
    objcopy = shutil.which("mips64-elf-objcopy")
    readelf = shutil.which("mips64-elf-readelf")
    missing = [
        name
        for name, path in (
            ("mips64-elf-as", assembler),
            ("mips64-elf-objcopy", objcopy),
            ("mips64-elf-readelf", readelf),
        )
        if not path
    ]
    if missing:
        raise SystemExit(f"missing assembler tools: {', '.join(missing)}")

    asm_source = bin_out.with_suffix(".pure.s")
    obj_out = bin_out.with_suffix(".pure.o")
    full_bin = bin_out.with_suffix(".pure.full.bin")
    asm_source.write_text(
        ".section .text, \"ax\"\n"
        f".global {symbol}\n"
        f"{symbol}:\n"
        ".set noat\n"
        ".set noreorder\n"
        ".set gp=64\n"
        f"{inline_asm_text(source)}\n"
    )

    assembled = run(
        [
            assembler,
            "-mtune=vr4300",
            "-march=vr4300",
            "-mgp32",
            "-mfp32",
            "-o",
            str(obj_out),
            str(asm_source),
        ]
    )
    if assembled.returncode != 0:
        raise SystemExit(assembled.stdout)

    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj_out), str(full_bin)])
    if copied.returncode != 0:
        raise SystemExit(copied.stdout)
    section_addr = resolve_symbol(symbol, {})
    if section_addr is None:
        raise SystemExit(f"cannot determine runtime address for {symbol}")
    patch_known_relocations(
        repo,
        readelf,
        obj_out,
        full_bin,
        section_addr,
        source_section_addrs(symbol, source),
    )

    data = full_bin.read_bytes()
    if len(data) < byte_count:
        raise SystemExit(f"{source} emitted {len(data)} asm bytes, expected at least {byte_count}")
    return data[:byte_count]


def main() -> None:
    if len(sys.argv) != 6:
        raise SystemExit("usage: scripts/kmc_text_blob.py input.c symbol byte_count output.s output.bin")

    repo = Path(__file__).resolve().parent.parent
    source = Path(sys.argv[1]).resolve()
    symbol = sys.argv[2]
    byte_count = int(sys.argv[3], 0)
    asm_out = Path(sys.argv[4]).resolve()
    bin_out = Path(sys.argv[5]).resolve()

    objcopy = shutil.which("mips64-elf-objcopy")
    if not objcopy:
        raise SystemExit("missing mips64-elf-objcopy")
    readelf = shutil.which("mips64-elf-readelf")
    if not readelf:
        raise SystemExit("missing mips64-elf-readelf")

    gcc_root, bin_dir, exew32, gcc_out, os20i_include = toolchain(repo)
    missing = [str(path) for path in (exew32, gcc_out) if not path.exists()]
    if missing:
        raise SystemExit(f"missing KMC toolchain files: {', '.join(missing)}")

    asm_out.parent.mkdir(parents=True, exist_ok=True)
    bin_out.parent.mkdir(parents=True, exist_ok=True)
    obj_out = bin_out.with_suffix(".kmc.o")
    full_bin = bin_out.with_suffix(".full.bin")

    raw_blob = raw_word_blob(source, byte_count)
    if raw_blob is not None:
        bin_out.write_bytes(raw_blob)
        write_blob_wrapper(asm_out, bin_out, symbol)
        return

    asm_blob = pure_asm_blob(repo, source, symbol, byte_count, bin_out)
    if asm_blob is not None:
        bin_out.write_bytes(asm_blob)
        write_blob_wrapper(asm_out, bin_out, symbol)
        return

    compile_object(repo, source, obj_out)
    finish_blob(repo, readelf, objcopy, source, symbol, byte_count, obj_out, full_bin, bin_out, asm_out)


def toolchain(repo: Path):
    gcc_root = repo / "sdk" / "partner106" / "toolroot" / "gcc"
    bin_dir = gcc_root / "mipse" / "bin"
    os20i_include = repo / "sdk" / "os20i" / "extracted-20260903-1" / "usr" / "include"
    return gcc_root, bin_dir, bin_dir / "Exew32.exe", bin_dir / "Gcc.out", os20i_include


def assemble_object(repo: Path, source: Path, obj_out: Path) -> None:
    """Assemble a hand-written assembly module (.s) with GNU as. Like a C file
    it may use the readable names of include/*.h: each `#define Name func_X`
    or `#define Name D_X` alias is replaced by its address name first, as the
    C preprocessor would."""
    sys.path.insert(0, str(repo / "scripts"))
    import c_modules
    names = c_modules.aliases(repo)
    for header in sorted((repo / "include").glob("*.h")):
        for match in re.finditer(r"^#define (\w+) (D_[0-9A-F]{8})\b", header.read_text(errors="replace"), re.M):
            names.setdefault(match.group(1), match.group(2))
    text = re.sub(r"(?<![$%.\w])([A-Za-z_]\w*)\b", lambda m: names.get(m.group(1), m.group(1)),
                  source.read_text())
    expanded = obj_out.with_suffix(".expanded.s")
    expanded.write_text(text)
    assembler = shutil.which("mips64-elf-as")
    if not assembler:
        raise SystemExit("missing mips64-elf-as")
    assembled = run([assembler, "-mtune=vr4300", "-march=vr4300", "-mgp32", "-mfp32",
                     "-o", str(obj_out), str(expanded)])
    if assembled.returncode != 0:
        raise SystemExit(f"{source}:\n{assembled.stdout}")


def compile_object(repo: Path, source: Path, obj_out: Path) -> None:
    """Compile one C file with the compiler its markers ask for (IDO or KMC);
    an assembly module (.s) goes to assemble_object."""
    if source.suffix == ".s":
        assemble_object(repo, source, obj_out)
        return
    gcc_root, bin_dir, exew32, gcc_out, os20i_include = toolchain(repo)
    ido = ido_settings(source)
    if ido is not None:
        ido_cc = repo / "tools" / "ido" / ido[0] / "cc"
        if not ido_cc.exists():
            raise SystemExit(f"missing IDO compiler: {ido_cc}")
        compiled = run(
            [
                str(ido_cc),
                *IDO_FLAGS,
                *ido[1],
                "-I",
                str(repo / "include"),
                "-I",
                str(os20i_include),
                "-I",
                str(os20i_include / "PR"),
                str(source),
                "-o",
                str(obj_out),
            ],
            timeout=60,
        )
        if compiled.returncode != 0 or not obj_out.exists():
            print(compiled.stdout, end="")
            raise SystemExit(compiled.returncode or 1)
    else:
        compile_kmc(source, obj_out, gcc_root, bin_dir, exew32, gcc_out, repo, os20i_include)


def module_text(repo: Path, source: Path, start: int, end: int, first: str, obj_out: Path) -> bytes:
    """Compile a module (see scripts/c_modules.py) once and return its
    relocation-patched .text from address `start` (function `first`) to `end`.
    Missing bytes at the end are zero padding: the module ends where retail
    pads the object to 16 bytes."""
    objcopy = shutil.which("mips64-elf-objcopy")
    readelf = shutil.which("mips64-elf-readelf")
    if not objcopy or not readelf:
        raise SystemExit("missing mips64-elf-objcopy or mips64-elf-readelf")
    full_bin = obj_out.with_suffix(".full.bin")
    compile_object(repo, source, obj_out)
    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj_out), str(full_bin)])
    if copied.returncode != 0:
        raise SystemExit(copied.stdout)
    offset, _size = read_function_symbol(readelf, obj_out, first)
    patch_known_relocations(repo, readelf, obj_out, full_bin, start - offset,
                            source_section_addrs(first, source))
    data = full_bin.read_bytes()[offset:]
    if len(data) > end - start and not any(data[end - start:]):
        # A module that stops inside a retail object: the bytes past its
        # range are this compile's own alignment padding.
        data = data[:end - start]
    if len(data) > end - start:
        raise SystemExit(f"{source} emitted {len(data):#x} bytes from {first}, "
                         f"more than its range {start:#010x}-{end:#010x}")
    if end - start - len(data) > 12:
        raise SystemExit(f"{source} emitted {len(data):#x} bytes, short of its range "
                         f"{start:#010x}-{end:#010x} by more than alignment padding")
    return data + bytes(end - start - len(data))


def compile_kmc(source, obj_out, gcc_root, bin_dir, exew32, gcc_out, repo, os20i_include) -> None:
    env = os.environ.copy()
    env.update(
        {
            "WINEDEBUG": "-all",
            "WINEDLLOVERRIDES": "winedbg.exe=d",
            "GCCDIR": str(gcc_root),
            "GCC_CELF": "on",
            "N64ALIGN": "on",
        }
    )
    compiled = run(
        [
            "timeout",
            "-k",
            "2s",
            "20s",
            "wine",
            str(exew32),
            str(gcc_out),
            "-c",
            *KMC_FLAGS,
            *extra_kmc_flags(source),
            "-I",
            str(repo / "include"),
            "-I",
            str(os20i_include),
            "-I",
            str(os20i_include / "PR"),
            str(source),
            "-o",
            str(obj_out),
        ],
        cwd=bin_dir,
        env=env,
        timeout=25,
    )
    if compiled.stdout:
        print(compiled.stdout, end="")

    if not obj_out.exists():
        lower_obj = obj_out.with_name(obj_out.name.lower())
        if lower_obj.exists():
            lower_obj.replace(obj_out)
        else:
            raise SystemExit(compiled.returncode or 1)


def finish_blob(repo, readelf, objcopy, source, symbol, byte_count, obj_out, full_bin, bin_out, asm_out) -> None:
    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj_out), str(full_bin)])
    if copied.returncode != 0:
        raise SystemExit(copied.stdout)
    symbol_addr = resolve_symbol(symbol, {})
    if symbol_addr is None:
        raise SystemExit(f"cannot determine runtime address for {symbol}")
    symbol_offset, _symbol_size = read_function_symbol(readelf, obj_out, symbol)
    section_addr = symbol_addr - symbol_offset
    patch_known_relocations(
        repo,
        readelf,
        obj_out,
        full_bin,
        section_addr,
        source_section_addrs(symbol, source),
    )

    data = full_bin.read_bytes()
    available = len(data) - symbol_offset
    if available < byte_count:
        padding = trailing_zero_padding(source, available, byte_count)
        if not padding:
            raise SystemExit(
                f"{source} emitted {available} bytes for {symbol}, expected at least {byte_count}"
            )
        data += padding
    trimmed = data[symbol_offset : symbol_offset + byte_count]
    bin_out.write_bytes(trimmed)
    write_blob_wrapper(asm_out, bin_out, symbol)


if __name__ == "__main__":
    main()
