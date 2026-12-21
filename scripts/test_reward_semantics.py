#!/usr/bin/env python3
"""Validate ROM reward dispatch evidence and exercise recovered C with sanitizers."""
import os
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent


def main():
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    handlers = struct.unpack_from(">4I", rom, 0x80C28)
    assert handlers == (0x80046600, 0x80046654, 0x80046624, 0x800466D8)
    pointers = struct.unpack_from(">4I", rom, 0x80C38)
    labels = [b" NITRO", b"0K CASH", b" SUPERNITRO", b" ANTI-CRUSH HELMET"]
    for pointer, label in zip(pointers, labels):
        offset = pointer - 0x80000000 + 0xC00
        assert rom[offset:offset + len(label) + 1] == label + b"\0"
    names = ["800462F8", "800464AC", "80046600", "80046624", "80046654", "800466D8"]
    sources = [function_source(f"func_{name}") for name in names]
    for source in sources:
        assert "OFFROAD_GAS_EXACT" not in source.read_text(), source
    with tempfile.TemporaryDirectory(prefix="offroad-rewards-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-m32", "-O2", "-g", "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            "-I", str(ROOT / "include"), str(ROOT / "tests/reward_semantics.c"),
            *map(str, sources), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("ROM reward dispatch and labels: verified")


if __name__ == "__main__":
    main()
