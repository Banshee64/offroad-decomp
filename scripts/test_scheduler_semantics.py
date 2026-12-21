#!/usr/bin/env python3
"""Run recovered scheduler C on the host; context switches are test doubles."""
import argparse
import os
import shlex
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import row_source  # functions merged into modules


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, default=root / "src/c_targets")
    parser.add_argument("--candidates", type=Path, help="Test experimental overrides without promotion")
    args = parser.parse_args()
    names = ["80043CF0", "80043FBC", "80043FF0", "8004407C", "800440E8",
             "80044158", "800441A8", "80044278", "80043EFC", "80043C50",
             "80043D68", "80043DBC", "80043E28", "80043E6C", "80043EBC",
             "80043ED0", "80043EEC", "8004424C"]
    sources = [row_source(args.sources, f"func_{name}") for name in names]
    if args.candidates:
        sources = [args.candidates / source.name if (args.candidates / source.name).exists()
                   else source for source in sources]
    for source in sources:
        if "OFFROAD_GAS_EXACT" in source.read_text():
            raise SystemExit(f"not a semantic source: {source}")
    with tempfile.TemporaryDirectory(prefix="offroad-scheduler-test-") as tmp:
        binary = Path(tmp) / "scheduler-test"
        command = shlex.split(os.environ.get("CC", "cc")) + [
            # -no-pie: TaskSetNext takes the callback as a 32-bit word.
            "-O2", "-g", "-no-pie", "-fno-strict-aliasing", "-fsanitize=address,undefined",
            "-DOFFROAD_HOST_TEST", "-DTEST_SCHEDULER_TICK", "-I", str(root / "include"),
            str(root / "tests/scheduler_semantics.c"), *map(str, sources), "-o", str(binary)]
        subprocess.run(command, check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
