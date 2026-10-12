#!/usr/bin/env python3
"""Exercise recovered asset/save helpers with independent host-side oracles."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    root = Path(__file__).resolve().parent.parent
    names = ("80040DC0", "80040DE8", "80040E60", "80041004", "8004E858", "8004E890")
    sources = [root / f"src/c_targets/func_{name}.c" for name in names]
    for source in sources:
        if "OFFROAD_GAS_EXACT" in source.read_text():
            raise SystemExit(f"not a recovered semantic source: {source}")
    with tempfile.TemporaryDirectory(prefix="offroad-asset-test-") as tmp:
        binary = Path(tmp) / "asset-test"
        command = shlex.split(os.environ.get("CC", "cc")) + [
            "-O2", "-g", "-Wall", "-Wextra", "-Werror", "-fno-strict-aliasing",
            "-fsanitize=address,undefined", "-DOFFROAD_HOST_TEST",
            "-I", str(root / "include"), str(root / "tests/asset_state_semantics.c"),
            *map(str, sources), "-o", str(binary)]
        subprocess.run(command, check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
