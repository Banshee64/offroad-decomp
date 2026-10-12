#!/usr/bin/env python3
import argparse
import csv
import subprocess
import sys
from pathlib import Path

from promote_raw_to_mnemonic import load_tsv, parse_disasm, source_for


MARKER = "/* OFFROAD_GAS_EXACT */"


def candidates(source_dir: Path) -> list[Path]:
    result = []
    for path in sorted(source_dir.glob("func_*.c")):
        text = path.read_text(errors="ignore")
        if "__asm__" not in text or ".word" in text or MARKER in text:
            continue
        result.append(path)
    return result


def probe(repo: Path, names: list[str]) -> tuple[str, dict[str, str]]:
    result = subprocess.run(
        [sys.executable, str(repo / "scripts" / "probe_kmc_targets.py"), *names],
        cwd=repo,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    statuses = {}
    for row in csv.DictReader(result.stdout.splitlines(), delimiter="\t"):
        if row.get("name"):
            statuses[row["name"]] = row.get("status", "error")
    return result.stdout, statuses


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Prove existing mnemonic wrappers with GAS and mark exact sources."
    )
    parser.add_argument("--result", required=True)
    parser.add_argument("--limit", type=int)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument(
        "--normalize-mismatches",
        action="store_true",
        help="regenerate GAS mismatches from the indexed disassembly and retry",
    )
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    paths = candidates(repo / "src" / "c_targets")
    if args.limit is not None:
        paths = paths[: args.limit]
    print(f"candidates\t{len(paths)}")

    if args.dry_run or not paths:
        return 0

    originals = {path.stem: path.read_text() for path in paths}
    for path in paths:
        path.write_text(f"{MARKER}\n{originals[path.stem]}")

    names = [path.stem for path in paths]
    output, statuses = probe(repo, names)

    eligible = {name for name in names if statuses.get(name) == "exact"}
    if args.normalize_mismatches:
        functions = {
            row["name"]: row
            for row in load_tsv(repo / "notes" / "offroad.us.functions.tsv")
        }
        disasm, _labels = parse_disasm(repo / "notes" / "offroad.us.main.disasm.s")
        for path in paths:
            name = path.stem
            if name in eligible:
                continue
            row = functions[name]
            generated = source_for(
                name,
                disasm.get(name, []),
                int(row["ram_start"], 16),
                int(row["ram_end"], 16),
            )
            if generated is not None:
                path.write_text(generated)
                eligible.add(name)
            else:
                path.write_text(originals[name])

        if eligible:
            output, statuses = probe(repo, names)

    result_path = repo / args.result
    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(output)

    exact = []
    restored = []
    for path in paths:
        name = path.stem
        if name in eligible and statuses.get(name) == "exact":
            exact.append(name)
        else:
            path.write_text(originals[name])
            restored.append((name, statuses.get(name, "missing_result")))

    print(f"promoted\t{len(exact)}")
    print(f"restored\t{len(restored)}")
    for name, status in restored:
        print(f"restore\t{name}\t{status}")
    print(f"result\t{result_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
