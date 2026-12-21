#!/usr/bin/env python3
"""Sanitized tests for the game's controller/peripheral SDK wrappers."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import row_source  # functions merged into modules

NAMES = ("8004D5C0", "8004D5F0", "8004D65C", "8004D700", "8004D75C",
         "8004D85C", "8004D88C", "8004D8BC", "8004D8DC", "8004DB48", "8004D7CC", "8004DB7C")


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, default=root / "src/c_targets")
    parser.add_argument("--drafts", type=Path, default=root / "src/nonmatching/io")
    args = parser.parse_args()
    sources = []
    for name in NAMES:
        source = row_source(args.sources, f"func_{name}")
        if not source.exists() or "OFFROAD_GAS_EXACT" in source.read_text():
            source = args.drafts / source.name
        sources.append(source)
    for source in sources:
        assert "OFFROAD_GAS_EXACT" not in source.read_text()
    with tempfile.TemporaryDirectory(prefix="offroad-io-") as tmp:
        binary = Path(tmp) / "test"
        # gnu17: PadHasNoPak is declared without a prototype (as in retail),
        # which C23 would read as (void). -m32: gRumbleFs is OSPfs[], 0x68
        # bytes per port as in the u8[4][104] stub only on a 32-bit build.
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-m32", "-std=gnu17", "-O2", "-g", "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            "-I", str(root / "include"), str(root / "tests/io_wrappers.c"),
            *map(str, sources), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
