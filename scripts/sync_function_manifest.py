#!/usr/bin/env python3
"""Synchronize the C replacement manifest after refining function boundaries."""

import argparse
import csv
from pathlib import Path

from promote_raw_to_mnemonic import parse_global_disasm, source_for


def read_tsv(path: Path) -> list[dict[str, str]]:
    with path.open() as f:
        return list(csv.DictReader(f, delimiter="\t"))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--report", required=True, type=Path)
    parser.add_argument("--prune-absorbed-mnemonic", action="store_true")
    parser.add_argument("--refresh-mnemonic", action="append", default=[], metavar="NAME")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    functions = [
        row
        for row in read_tsv(repo / "notes" / "offroad.us.functions.tsv")
        if int(row["rom_size"], 16) != 0
    ]
    old_rows = read_tsv(repo / "configs" / "offroad.c_replacements.tsv")
    old_by_name = {row["name"]: row for row in old_rows}
    new_names = {row["name"] for row in functions}
    missing = sorted(set(old_by_name) - new_names)
    refresh_names = set(args.refresh_mnemonic)
    unknown_refresh = sorted(refresh_names - new_names)
    if unknown_refresh:
        raise SystemExit(f"cannot refresh unindexed functions: {', '.join(unknown_refresh)}")

    source_dir = repo / "src" / "c_targets"
    if missing:
        if not args.prune_absorbed_mnemonic:
            raise SystemExit(f"indexed functions disappeared: {', '.join(missing)}")
        for name in missing:
            source_path = source_dir / f"{name}.c"
            source_text = source_path.read_text() if source_path.exists() else ""
            if "OFFROAD_GAS_EXACT" not in source_text:
                raise SystemExit(f"refusing to prune non-mnemonic source: {source_path}")

    disasm = parse_global_disasm(repo / "notes" / "offroad.us.main.disasm.s")
    manifest_rows = []
    report_rows = []

    for name in missing:
        report_rows.append(
            {
                "name": name,
                "ram_start": "",
                "byte_count": old_by_name[name]["byte_count"],
                "status": "pruned_absorbed_mnemonic",
                "next_label": old_by_name[name]["next_label"],
            }
        )

    for index, row in enumerate(functions):
        name = row["name"]
        next_label = functions[index + 1]["name"] if index + 1 < len(functions) else "D_80069C60"
        byte_count = f"0x{int(row['rom_size'], 16):X}"
        source_path = source_dir / f"{name}.c"
        status = "unchanged"

        if name not in old_by_name:
            source = source_for(
                name,
                disasm,
                int(row["ram_start"], 16),
                int(row["ram_end"], 16),
                allow_external_local_refs=True,
            )
            if source is None:
                raise SystemExit(f"cannot generate mnemonic source for {name}")
            source_path.write_text(source)
            status = "added"
        else:
            old = old_by_name[name]
            if old["next_label"] != next_label or int(old["byte_count"], 16) != int(byte_count, 16):
                status = "resized"
            if not source_path.exists() and name not in refresh_names:
                raise SystemExit(f"missing existing source: {source_path}")
            if name in refresh_names:
                if source_path.exists():
                    source_text = source_path.read_text()
                    if "OFFROAD_GAS_EXACT" not in source_text:
                        raise SystemExit(f"refusing to refresh non-mnemonic source: {source_path}")
                source = source_for(
                    name,
                    disasm,
                    int(row["ram_start"], 16),
                    int(row["ram_end"], 16),
                    allow_external_local_refs=True,
                )
                if source is None:
                    raise SystemExit(f"cannot refresh mnemonic source for {name}")
                source_path.write_text(source)
                status = "refreshed_mnemonic"

        manifest_rows.append(
            {"name": name, "next_label": next_label, "byte_count": byte_count}
        )
        if status != "unchanged":
            report_rows.append(
                {
                    "name": name,
                    "ram_start": row["ram_start"],
                    "byte_count": byte_count,
                    "status": status,
                    "next_label": next_label,
                }
            )

    manifest_path = repo / "configs" / "offroad.c_replacements.tsv"
    with manifest_path.open("w", newline="") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=["name", "next_label", "byte_count"],
            delimiter="\t",
        )
        writer.writeheader()
        writer.writerows(manifest_rows)

    for name in missing:
        (source_dir / f"{name}.c").unlink()

    report = args.report if args.report.is_absolute() else repo / args.report
    report.parent.mkdir(parents=True, exist_ok=True)
    with report.open("w", newline="") as f:
        writer = csv.DictWriter(
            f,
            fieldnames=["name", "ram_start", "byte_count", "status", "next_label"],
            delimiter="\t",
        )
        writer.writeheader()
        writer.writerows(report_rows)

    counts = {
        status: sum(row["status"] == status for row in report_rows)
        for status in ("added", "resized", "refreshed_mnemonic", "pruned_absorbed_mnemonic")
    }
    print(f"functions\t{len(functions)}")
    print(f"added\t{counts['added']}")
    print(f"resized\t{counts['resized']}")
    print(f"refreshed\t{counts['refreshed_mnemonic']}")
    print(f"pruned\t{counts['pruned_absorbed_mnemonic']}")
    print(f"report\t{report}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
