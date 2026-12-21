#!/usr/bin/env python3
"""Test reward geometry C; candidate mode never implies a matching promotion."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--caller", type=Path, default=root / "src/nonmatching/geometry/func_80010330.c")
    parser.add_argument("--reciprocal", type=Path, default=function_source("func_80042A30"))
    args = parser.parse_args()
    for source in (args.caller, args.reciprocal):
        assert "OFFROAD_GAS_EXACT" not in source.read_text(), source
    with tempfile.TemporaryDirectory(prefix="offroad-geometry-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-ffp-contract=off", "-fno-strict-aliasing",
            "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            f'-DGEOMETRY_SOURCE="{args.caller.resolve()}"',
            f'-DRECIPROCAL_SOURCE="{args.reciprocal.resolve()}"',
            "-I", str(root / "include"), str(root / "tests/reward_geometry.c"),
            "-lm", "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print(f"Caller under test: {args.caller} (matching status is checked separately)")


if __name__ == "__main__":
    main()
