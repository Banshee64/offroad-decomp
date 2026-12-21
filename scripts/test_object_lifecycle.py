#!/usr/bin/env python3
"""Exercise recovered object lists with sanitized host C and callback doubles."""
import argparse
import os
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import row_source  # functions merged into modules


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, default=root / "src/c_targets")
    args = parser.parse_args()
    rom = (root / "baseroms/offroad.us.z64").read_bytes()
    for address, expected in [(0x8007F95C, 0x80000000),
                              (0x8007F96C, 0x08000000),
                              (0x8007F970, 0x04000000)]:
        assert struct.unpack_from(">I", rom, address - 0x80000000 + 0xC00)[0] == expected
    names = ["8004C468", "8004C4AC", "8004C524", "8004C658", "8004C7BC"]
    sources = [row_source(args.sources, f"func_{name}") for name in names]
    for source in sources:
        assert "OFFROAD_GAS_EXACT" not in source.read_text(), source
    with tempfile.TemporaryDirectory(prefix="offroad-lifecycle-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            "-I", str(root / "include"), str(root / "tests/object_lifecycle.c"),
            *map(str, sources), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("ROM list-selection and cleanup masks: verified")


if __name__ == "__main__":
    main()
