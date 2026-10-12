#!/usr/bin/env python3
import os
import subprocess
import sys
from pathlib import Path


KMC_FLAGS = ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0"]


def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit("usage: scripts/kmc_compile.py input.c output.o")

    repo = Path(__file__).resolve().parent.parent
    source = Path(sys.argv[1]).resolve()
    output = Path(sys.argv[2]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)

    gcc_root = repo / "sdk" / "partner106" / "toolroot" / "gcc"
    bin_dir = gcc_root / "mipse" / "bin"
    exew32 = bin_dir / "Exew32.exe"
    gcc_out = bin_dir / "Gcc.out"
    missing = [str(path) for path in (exew32, gcc_out) if not path.exists()]
    if missing:
        raise SystemExit(f"missing KMC toolchain files: {', '.join(missing)}")

    env = os.environ.copy()
    env.update(
        {
            "WINEDEBUG": "-all",
            "GCCDIR": str(gcc_root),
            "GCC_CELF": "on",
            "N64ALIGN": "on",
        }
    )

    cmd = [
        "wine",
        str(exew32),
        str(gcc_out),
        "-c",
        *KMC_FLAGS,
        str(source),
        "-o",
        str(output),
    ]
    completed = subprocess.run(
        cmd,
        cwd=bin_dir,
        env=env,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        timeout=60,
    )

    if completed.stdout:
        print(completed.stdout, end="")

    # KMC can crash while Wine tears the process down after a valid object is
    # emitted. Treat the object as authoritative, and normalize its name if KMC
    # lowercased a mixed-case output basename.
    if output.exists():
        return

    lower_output = output.with_name(output.name.lower())
    if lower_output.exists():
        lower_output.replace(output)
        return

    raise SystemExit(completed.returncode or 1)


if __name__ == "__main__":
    main()
