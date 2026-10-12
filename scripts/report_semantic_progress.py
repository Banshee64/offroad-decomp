"""Report indexed source coverage, separately from whole-ROM byte equality."""
import csv
import hashlib
import json
import re
from pathlib import Path


def source_kind(source):
    kind = "mnemonic" if "OFFROAD_GAS_EXACT" in source else "semantic"
    # A directive starts an assembly string/line; C fields such as .word28 do not.
    if "__asm__" in source and re.search(r'(?:"|\\n)(?:[ \t]|\\t)*\.word(?:[ \t]|\\t)+', source):
        return "raw"
    return kind


def main():
    repo = Path(__file__).resolve().parent.parent
    counts = {kind: {"ranges": 0, "bytes": 0} for kind in ("semantic", "mnemonic", "raw")}
    with (repo / "configs/offroad.c_replacements.tsv").open() as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            source = (repo / "src/c_targets" / (row["name"] + ".c")).read_text()
            kind = source_kind(source)
            counts[kind]["ranges"] += 1
            counts[kind]["bytes"] += int(row["byte_count"], 0)
    totals = {field: sum(item[field] for item in counts.values()) for field in ("ranges", "bytes")}
    for item in counts.values():
        for field in totals:
            item[field + "_percent"] = round(100 * item[field] / totals[field], 3)
    base = (repo / "baseroms/offroad.us.z64").read_bytes()
    built_path = repo / "split/offroad.us/offroad.us.c.z64"
    built = built_path.read_bytes() if built_path.exists() else None
    print(json.dumps({
        "scope": "Indexed code ranges, including SDK code and alignment padding; not whole-game completion.",
        "semantic_definition": "Sources without raw-word or OFFROAD_GAS_EXACT scaffolds; may contain small inline assembly helpers, constraints, or padding.",
        "totals": totals, "coverage": counts,
        "existing_rom_matches": built == base,
        "base_sha256": hashlib.sha256(base).hexdigest(),
        "note": "ROM comparison checks the existing artifact; run make c-verify to rebuild current sources.",
    }, indent=2))


if __name__ == "__main__":
    main()
