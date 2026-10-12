#!/usr/bin/env python3
"""Compile experimental sources without replacing active C targets."""
import argparse
import csv
import subprocess
import sys
from pathlib import Path

from probe_kmc_targets import first_diff, load_functions, words


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", nargs="+", type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    functions = load_functions(root / "notes/offroad.us.functions.tsv")
    rom = (root / "baseroms/offroad.us.z64").read_bytes()
    args.output.mkdir(parents=True, exist_ok=True)
    rows = []
    for source in args.sources:
        name = source.stem
        row = {"name": name, "status": "error", "first_diff": "", "detail": ""}
        if name not in functions:
            row["detail"] = "missing function metadata"
            rows.append(row)
            continue
        meta = functions[name]
        size = int(meta["rom_size"], 16)
        start = int(meta["rom_start"], 16)
        directory = args.output / name
        directory.mkdir(exist_ok=True)
        # Never accept a stale object left by an earlier failed compiler run.
        for artifact in directory.glob("candidate.*"):
            artifact.unlink()
        (directory / "source.c").write_bytes(source.read_bytes())
        blob = directory / "candidate.bin"
        result = subprocess.run([
            sys.executable, str(root / "scripts/kmc_text_blob.py"), str(source),
            name, hex(size), str(directory / "candidate.wrapper.s"), str(blob)
        ], capture_output=True, text=True)
        (directory / "compile.log").write_text(result.stdout + result.stderr)
        if result.returncode:
            row["status"] = "compile_failed"
            row["detail"] = f"exit {result.returncode}; see compile.log"
        else:
            expected, actual = rom[start:start + size], blob.read_bytes()
            diff = first_diff(expected, actual)
            row["status"] = "exact" if diff is None else "mismatch"
            row["first_diff"] = "" if diff is None else hex(diff)
            row["detail"] = f"{size:#x} bytes" if diff is None else (
                f"ROM {words(expected, diff)}; compiled {words(actual, diff)}")
        rows.append(row)
        print(name, row["status"], row["first_diff"], flush=True)
    with (args.output / "report.tsv").open("w") as stream:
        writer = csv.DictWriter(stream, fieldnames=["name", "status", "first_diff", "detail"],
                                delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)
    return int(any(row["status"] != "exact" for row in rows))


if __name__ == "__main__":
    raise SystemExit(main())
