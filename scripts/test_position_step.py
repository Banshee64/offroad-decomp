#!/usr/bin/env python3
"""Check position stepping with a host oracle and sanitizers."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path,
                        default=root / "src/c_targets/func_80010A7C.c")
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
