"""Report indexed source coverage, separately from whole-ROM byte equality."""
import csv
import sys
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


ASM_MACRO_RE = re.compile(
    r"\b(?:DMA_LOCAL|DMA_KEEP|DMA_NOP|SCHEDULER_RESULT|SCHEDULER_RETURN_BARRIER|"
    r"SCHEDULER_VOID_RETURN_BARRIER|SCHEDULER_RETURN_TAIL)\s*\(")


def uses_asm(source):
    """True when a semantic source still leans on inline asm or asm macros."""
    code = re.sub(r"/\*.*?\*/", "", source, flags=re.S)
    return "__asm__" in code or bool(ASM_MACRO_RE.search(code))


def handwritten_names(path):
    """Names listed in the hand-written assembly config (retail asm, not compiler output)."""
    if not path.exists():
        return set()
    return {line.split("\t", 1)[0] for line in path.read_text().splitlines()
            if line.startswith("func_")}


sys.path.insert(0, str(Path(__file__).resolve().parent))
from c_modules import source_path  # noqa: E402


def main():
    repo = Path(__file__).resolve().parent.parent
    counts = {kind: {"ranges": 0, "bytes": 0} for kind in ("semantic", "mnemonic", "raw")}
    assisted = {"ranges": 0, "bytes": 0}
    inherent = {"ranges": 0, "bytes": 0}
    handwritten = handwritten_names(repo / "configs/offroad.us.handwritten_asm.tsv")
    inherent_names = handwritten_names(repo / "configs/offroad.us.inherent_asm.tsv")
    retail_asm = {"ranges": 0, "bytes": 0}
    with (repo / "configs/offroad.c_replacements.tsv").open() as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            source = source_path(row["name"], repo).read_text()
            kind = source_kind(source)
            counts[kind]["ranges"] += 1
            counts[kind]["bytes"] += int(row["byte_count"], 0)
            if row["name"] in handwritten:
                retail_asm["ranges"] += 1
                retail_asm["bytes"] += int(row["byte_count"], 0)
            if kind == "semantic" and uses_asm(source):
                bucket = inherent if row["name"] in inherent_names else assisted
                bucket["ranges"] += 1
                bucket["bytes"] += int(row["byte_count"], 0)
    totals = {field: sum(item[field] for item in counts.values()) for field in ("ranges", "bytes")}
    for item in counts.values():
        for field in totals:
            item[field + "_percent"] = round(100 * item[field] / totals[field], 3)
    clean = {field: counts["semantic"][field] - assisted[field] - inherent[field] for field in totals}
    compiled = {field: totals[field] - retail_asm[field] for field in totals}
    for item in (assisted, inherent, clean, retail_asm):
        for field in totals:
            item[field + "_percent"] = round(100 * item[field] / totals[field], 3)
    base = (repo / "baseroms/offroad.us.z64").read_bytes()
    built_path = repo / "split/offroad.us/offroad.us.c.z64"
    built = built_path.read_bytes() if built_path.exists() else None
    print(json.dumps({
        "scope": "Indexed code ranges, including SDK code and alignment padding; not whole-game completion.",
        "semantic_definition": "Sources without raw-word or OFFROAD_GAS_EXACT scaffolds; may contain small inline assembly helpers, constraints, or padding.",
        "totals": totals, "coverage": counts,
        "semantic_breakdown": {
            "clean": clean,
            "asm_assisted": assisted,
            "inherent_asm": inherent,
            "definition": "asm_assisted sources still contain inline asm (register pins, barriers, padding nops) or the DMA_*/SCHEDULER_* asm macros. inherent_asm sources (configs/offroad.us.inherent_asm.tsv) contain inline asm the original must also have had, for operations C cannot express (switching $sp to another stack); they are not counted as clean C.",
        },
        "handwritten_asm": dict(retail_asm, definition="Ranges listed in configs/offroad.us.handwritten_asm.tsv: hand-written assembly in the retail build (libultra .s files, the KMC long-long runtime, the game's context switch). They stay assembly and are not compiler output."),
        "compiled_code": {
            "ranges": compiled["ranges"],
            "bytes": compiled["bytes"],
            "clean_c_bytes": clean["bytes"],
            "clean_c_bytes_percent": round(100 * clean["bytes"] / compiled["bytes"], 3),
            "definition": "Indexed ranges minus hand-written assembly; clean C as a share of compiler-generated code.",
        },
        "existing_rom_matches": built == base,
        "base_sha256": hashlib.sha256(base).hexdigest(),
        "note": "ROM comparison checks the existing artifact; run make c-verify to rebuild current sources.",
    }, indent=2))


if __name__ == "__main__":
    main()
