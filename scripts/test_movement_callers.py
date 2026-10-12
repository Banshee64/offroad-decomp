#!/usr/bin/env python3
"""Host oracle for movement context, callback order, damping and position commits."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, default=root / "src/nonmatching/movement")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="offroad-movement-") as tmp:
        for name, count in (("func_80010C1C", 6), ("func_80010E04", 2)):
            source = args.sources / (name + ".c")
            assert "OFFROAD_GAS_EXACT" not in source.read_text()
            binary = Path(tmp) / name
            subprocess.run(shlex.split(os.environ.get("CC", "cc")) + [
                "-O2", "-g", "-ffp-contract=off", "-fsanitize=address,undefined",
                "-DOFFROAD_HOST_TEST", f'-DMOVEMENT_SOURCE="{source.resolve()}"',
                f"-DMOVEMENT_FUNCTION={name}", f"-DCHECK_COUNT={count}",
                "-I", str(root / "include"), str(root / "tests/movement_callers.c"),
                "-lm", "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
