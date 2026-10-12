#!/usr/bin/env python3
"""Check retained alFxNew data independently of the compiled text match."""
import struct
import re
import subprocess
import tempfile
from pathlib import Path

from kmc_text_blob import RELOC_SECTION_RE, read_function_symbol

POOL_RELOC_RE = re.compile(
    r"^\s*([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+"
    r"(R_MIPS_32)\s+[0-9a-fA-F]+\s+(\S+)\s*$")


def check_compiled_pool(root: Path, expected: bytes) -> None:
    obj = root / "split/offroad.us/build/func_80062E74.text.kmc.o"
    offset, size = read_function_symbol("mips64-elf-readelf", obj, "func_80062E74")
    if size != 0x498:
        raise SystemExit(f"unexpected constructor symbol size: {size:#x}")
    with tempfile.TemporaryDirectory(prefix="offroad-fx-pool-") as tmp:
        output = Path(tmp) / "rodata.bin"
        subprocess.run(["mips64-elf-objcopy", "-O", "binary", "--only-section=.rodata",
                        "--set-section-flags", ".rodata=alloc,load,readonly,data,contents",
                        str(obj), str(output)], check=True)
        data = bytearray(output.read_bytes())
    relocations = subprocess.check_output(
        ["mips64-elf-readelf", "-rW", str(obj)], text=True)
    section = None
    patched = []
    for line in relocations.splitlines():
        match = RELOC_SECTION_RE.match(line)
        if match:
            section = match.group(1)
            continue
        if section != ".rel.rodata" or "R_MIPS_" not in line:
            continue
        match = POOL_RELOC_RE.match(line)
        if not match or match.group(2, 3) != ("R_MIPS_32", ".text"):
            raise SystemExit(f"unexpected pool relocation: {line}")
        position = int(match.group(1), 16)
        if position not in range(0, 24, 4):
            raise SystemExit(f"unexpected table offset: {position:#x}")
        addend = struct.unpack_from(">I", data, position)[0]
        struct.pack_into(">I", data, position, addend + 0x80062E74 - offset)
        patched.append(position)
    if sorted(patched) != list(range(0, 24, 4)):
        raise SystemExit("missing or duplicate switch relocations")
    if len(data) < len(expected) or data[:len(expected)] != expected:
        raise SystemExit("compiled switch table/literal pool differs from retained ROM data")
    print("MATCH: relocated compiler switch table and literal pool (48 bytes)")


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    rom = (root / "baseroms/offroad.us.z64").read_bytes()

    def unpack(address: int, fmt: str):
        return struct.unpack_from(">" + fmt, rom, address - 0x80000000 + 0xC00)

    # SDK 'ms' rounds the sample count per millisecond down to a multiple of 8.
    ms = 44 & ~7
    presets = {
        0x80085B00: [3, 100 * ms,
            0, 54 * ms, 9830, -9830, 0, 0, 0, 0,
            19 * ms, 38 * ms, 3276, -3276, 0x3FFF, 0, 0, 0,
            0, 60 * ms, 5000, 0, 0, 0, 0, 0x5000],
        0x80085B68: [4, 100 * ms,
            0, 66 * ms, 9830, -9830, 0, 0, 0, 0,
            22 * ms, 54 * ms, 3276, -3276, 0x3FFF, 0, 0, 0,
            66 * ms, 91 * ms, 3276, -3276, 0x3FFF, 0, 0, 0,
            0, 94 * ms, 8000, 0, 0, 0, 0, 0x5000],
        0x80085BF0: [1, 200 * ms, 0, 179 * ms, 12000, 0, 0x7FFF, 0, 0, 0],
        0x80085C18: [1, 20 * ms, 0, 5 * ms, 0x4000, 0, 0x7FFF, 7600, 700, 0],
        0x80085C40: [1, 20 * ms, 0, 5 * ms, 0, 0x5FFF, 0x7FFF, 380, 500, 0],
        0x80085C68: [0] * 10,
    }
    for address, expected in presets.items():
        actual = unpack(address, f"{len(expected)}i")
        if actual != tuple(expected):
            raise SystemExit(f"preset mismatch at {address:#x}: {actual}")
    constants = {0x80087D40: 16384.0, 0x80087D48: 173123.404906676,
                 0x80087D50: 4294967296.0}
    for address, expected in constants.items():
        if unpack(address, "d")[0] != expected:
            raise SystemExit(f"constant mismatch at {address:#x}")
    print("MATCH: six SDK effects presets and three constructor doubles")
    table = unpack(0x80087D28, "6I")
    if table != (0x80062F00, 0x80062F0C, 0x80062F24, 0x80062F30, 0x80062F18, 0x80062F3C):
        raise SystemExit("unexpected effects switch destinations")
    start = 0x87D28 + 0xC00
    check_compiled_pool(root, rom[start:start + 48])


if __name__ == "__main__":
    main()
