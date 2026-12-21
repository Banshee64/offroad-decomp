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


def body_uses_asm(source, name, other_names=()):
    """True when the definition of name (or one of its aliases) in a module
    uses inline asm, directly or through a macro defined with __asm__."""
    asm_macros = set(re.findall(r"#define\s+(\w+)\([^)]*\)[^\n]*(?:\\\n[^\n]*)*__asm__", source))
    for candidate in (name, *other_names):
        match = re.search(r"^[^\n;#]*\b" + re.escape(candidate) + r"\s*\([^;{]*\)\s*\{", source, re.M)
        if not match:
            continue
        depth, at = 0, match.end() - 1
        for at in range(match.end() - 1, len(source)):
            depth += {"{": 1, "}": -1}.get(source[at], 0)
            if depth == 0:
                break
        body = source[match.end():at]
        return uses_asm(body) or any(re.search(r"\b" + m + r"\s*\(", body) for m in asm_macros)
    return True


def handwritten_names(path):
    """Names listed in the hand-written assembly config (retail asm, not compiler output)."""
    if not path.exists():
        return set()
    return {line.split("\t", 1)[0] for line in path.read_text().splitlines()
            if line.startswith("func_")}


sys.path.insert(0, str(Path(__file__).resolve().parent))
from c_modules import aliases, source_path  # noqa: E402


def main():
    repo = Path(__file__).resolve().parent.parent
    counts = {kind: {"ranges": 0, "bytes": 0} for kind in ("semantic", "mnemonic", "raw")}
    assisted = {"ranges": 0, "bytes": 0}
    inherent = {"ranges": 0, "bytes": 0}
    handwritten = handwritten_names(repo / "configs/offroad.us.handwritten_asm.tsv")
    inherent_names = handwritten_names(repo / "configs/offroad.us.inherent_asm.tsv")
    retail_asm = {"ranges": 0, "bytes": 0}
    names_of = {}
    for alias, target in aliases(repo).items():
        names_of.setdefault(target, []).append(alias)
    with (repo / "configs/offroad.c_replacements.tsv").open() as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            path = source_path(row["name"], repo)
            source = path.read_text()
            # An assembly module (.s) is written as mnemonics, like the old
            # OFFROAD_GAS_EXACT wrappers it replaced.
            kind = "mnemonic" if path.suffix == ".s" else source_kind(source)
            counts[kind]["ranges"] += 1
            counts[kind]["bytes"] += int(row["byte_count"], 0)
            if row["name"] in handwritten:
                retail_asm["ranges"] += 1
                retail_asm["bytes"] += int(row["byte_count"], 0)
            # In a module, judge inline asm by the function's own body.
            if kind == "semantic" and uses_asm(source) and (
                    path.parent.name == "c_targets"
                    or body_uses_asm(source, row["name"], names_of.get(row["name"], ()))):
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
        "semantic_definition": "C sources without raw-word or OFFROAD_GAS_EXACT scaffolds; may contain small inline assembly helpers, constraints, or padding. Assembly modules (.s) count as mnemonic.",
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
