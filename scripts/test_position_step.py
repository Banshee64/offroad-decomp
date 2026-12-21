#!/usr/bin/env python3
"""Check position stepping with a host oracle and sanitizers."""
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
    parser.add_argument("--source", type=Path,
                        default=function_source("func_80010A7C"))
    args = parser.parse_args()
    assert "OFFROAD_GAS_EXACT" not in args.source.read_text()
    with tempfile.TemporaryDirectory(prefix="offroad-position-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-ffp-contract=off", "-fsanitize=address,undefined",
            "-DOFFROAD_HOST_TEST", f'-DPOSITION_SOURCE="{args.source.resolve()}"',
            "-I", str(root / "include"), str(root / "tests/position_step.c"),
            "-lm", "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
