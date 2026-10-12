#!/usr/bin/env python3
"""Sanitized host oracle for the table-driven signed input helper."""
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
                        default=root / "src/nonmatching/input/func_80011748.c")
    args = parser.parse_args()
    assert "OFFROAD_GAS_EXACT" not in args.source.read_text()
    with tempfile.TemporaryDirectory(prefix="offroad-input-helper-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            f'-DINPUT_SOURCE="{args.source.resolve()}"', "-I", str(root / "include"),
            str(root / "tests/input_helper.c"), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
