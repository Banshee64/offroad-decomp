#!/usr/bin/env python3
"""Sanitized host tests for the entry table initializer and scheduler dispatcher."""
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
    parser.add_argument("--initializer", type=Path,
                        default=function_source("func_80010FB0"))
    parser.add_argument("--dispatcher", type=Path,
                        default=function_source("func_800110B0"))
    args = parser.parse_args()
    initializer = args.initializer
    dispatcher = args.dispatcher
    for source in (initializer, dispatcher):
        assert "OFFROAD_GAS_EXACT" not in source.read_text()
    with tempfile.TemporaryDirectory(prefix="offroad-entry-dispatch-") as tmp:
        binary = Path(tmp) / "test"
        subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            f'-DINIT_SOURCE="{initializer.resolve()}"',
            f'-DDISPATCH_SOURCE="{dispatcher.resolve()}"',
            "-I", str(root / "include"), str(root / "tests/entry_dispatch.c"),
            str(root / "tests/entry_dispatch_init.c"),
            "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
