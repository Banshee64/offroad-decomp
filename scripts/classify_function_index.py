#!/usr/bin/env python3
import csv
import re
from dataclasses import dataclass
from pathlib import Path


LABEL_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*):$")
INSN_RE = re.compile(r"/\* ([0-9A-F]{6}) ([0-9A-F]{8}) ([0-9A-F]{8}) \*/\s+([a-z0-9.]+)\s*(.*)$")
TARGET_RE = re.compile(r"\b((?:func|D)_800[0-9A-Fa-f]{5})\b")


@dataclass(frozen=True)
class Function:
    name: str
    rom_start: int
    ram_start: int
    size: int


def read_functions(path: Path) -> list[Function]:
    with path.open() as f:
        rows = csv.DictReader(f, delimiter="\t")
        return [
            Function(
                name=row["name"],
                rom_start=int(row["rom_start"], 16),
                ram_start=int(row["ram_start"], 16),
                size=int(row["rom_size"], 16),
            )
            for row in rows
        ]


def normalize_target(name: str) -> str:
    if name.startswith("D_"):
        return "func_" + name.removeprefix("D_")
    return name


def collect_references(disasm: Path) -> tuple[dict[str, dict[str, int]], dict[str, set[str]]]:
    refs: dict[str, dict[str, int]] = {}
    callers: dict[str, set[str]] = {}
    current = "<entry>"

    for line in disasm.read_text().splitlines():
        label_match = LABEL_RE.match(line.strip())
        if label_match:
            current = label_match.group(1)
            continue

        insn_match = INSN_RE.search(line)
        if not insn_match:
            continue
        mnemonic = insn_match.group(4)
        operands = insn_match.group(5)
        target_match = TARGET_RE.search(operands)
        if not target_match:
            continue

        target = normalize_target(target_match.group(1))
        bucket = refs.setdefault(target, {"jal": 0, "j": 0, "branch": 0, "other": 0})
        if mnemonic == "jal":
            bucket["jal"] += 1
        elif mnemonic == "j":
            bucket["j"] += 1
        elif mnemonic.startswith("b"):
            bucket["branch"] += 1
        else:
            bucket["other"] += 1
        callers.setdefault(target, set()).add(current)

    return refs, callers


def word_at(rom: bytes, start: int, offset: int) -> int | None:
    if start + offset + 4 > len(rom):
        return None
    return int.from_bytes(rom[start + offset : start + offset + 4], "big")


def classify_shape(rom: bytes, func: Function) -> dict[str, str]:
    words = [word_at(rom, func.rom_start, i) for i in range(0, min(func.size, 0x20), 4)]
    words = [word for word in words if word is not None]
    first = words[0] if words else None
    second = words[1] if len(words) > 1 else None
    last_pair = words[-2:] if len(words) >= 2 else words

    addiu_sp_neg = first is not None and (first & 0xFFFF0000) == 0x27BD0000 and (first & 0x8000) != 0
    addiu_sp_pos = first is not None and (first & 0xFFFF0000) == 0x27BD0000 and (first & 0x8000) == 0
    saves_ra_early = any(word is not None and (word & 0xFFFF0000) == 0xAFBF0000 for word in words[:6])
    starts_return = first == 0x03E00008
    starts_nop = first == 0
    starts_restore = first is not None and (
        (first & 0xFFFF0000) == 0x8FBF0000
        or (first & 0xFFFF0000) == 0x8FB00000
        or first == 0x27BD0008
    )
    ends_return = 0x03E00008 in last_pair

    shape = "unknown"
    if func.size == 0:
        shape = "zero_size"
    elif addiu_sp_neg:
        shape = "prologue"
    elif starts_return:
        shape = "starts_return"
    elif starts_restore or addiu_sp_pos:
        shape = "starts_epilogue"
    elif starts_nop:
        shape = "starts_nop"
    elif ends_return:
        shape = "leaf_no_stack"

    return {
        "first_word": "" if first is None else f"0x{first:08X}",
        "second_word": "" if second is None else f"0x{second:08X}",
        "shape": shape,
        "has_stack_prologue": "1" if addiu_sp_neg else "0",
        "saves_ra_early": "1" if saves_ra_early else "0",
        "ends_return": "1" if ends_return else "0",
    }


def classify_function(func: Function, ref: dict[str, int], shape: str) -> str:
    if func.size == 0:
        return "zero_size_boundary"
    if ref["jal"] > 0:
        return "callable_jal_target"
    if shape == "prologue":
        return "probable_callable_unreferenced"
    if ref["j"] > 0 and shape in {"starts_epilogue", "starts_nop", "unknown"}:
        return "internal_jump_target"
    if ref["branch"] > 0:
        return "internal_branch_target"
    if shape in {"starts_return", "leaf_no_stack"}:
        return "leaf_or_tail_target"
    return "uncertain"


def main() -> int:
    repo = Path(__file__).resolve().parent.parent
    funcs = read_functions(repo / "notes" / "offroad.us.functions.tsv")
    rom = (repo / "baseroms" / "offroad.us.z64").read_bytes()
    refs, callers = collect_references(repo / "notes" / "offroad.us.main.disasm.s")
    source_dir = repo / "src" / "c_targets"
    out_path = repo / "notes" / "offroad.us.function_classification.tsv"

    rows = []
    counts: dict[str, int] = {}
    for func in funcs:
        ref = refs.get(func.name, {"jal": 0, "j": 0, "branch": 0, "other": 0})
        shape = classify_shape(rom, func)
        classification = classify_function(func, ref, shape["shape"])
        source = source_dir / f"{func.name}.c"
        source_kind = "missing"
        if source.exists():
            source_text = source.read_text()
            if ".word" in source_text:
                source_kind = "raw_word"
            elif "OFFROAD_GAS_EXACT" in source_text:
                source_kind = "mnemonic_asm"
            else:
                source_kind = "semantic"
        counts[classification] = counts.get(classification, 0) + 1
        rows.append(
            {
                "name": func.name,
                "ram_start": f"0x{func.ram_start:08X}",
                "rom_start": f"0x{func.rom_start:06X}",
                "byte_count": f"0x{func.size:X}",
                "classification": classification,
                "shape": shape["shape"],
                "jal_refs": str(ref["jal"]),
                "j_refs": str(ref["j"]),
                "branch_refs": str(ref["branch"]),
                "other_refs": str(ref["other"]),
                "caller_count": str(len(callers.get(func.name, set()))),
                "source_kind": source_kind,
                **shape,
            }
        )

    with out_path.open("w", newline="") as f:
        fieldnames = [
            "name",
            "ram_start",
            "rom_start",
            "byte_count",
            "classification",
            "shape",
            "jal_refs",
            "j_refs",
            "branch_refs",
            "other_refs",
            "caller_count",
            "source_kind",
            "first_word",
            "second_word",
            "has_stack_prologue",
            "saves_ra_early",
            "ends_return",
        ]
        writer = csv.DictWriter(f, fieldnames=fieldnames, delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)

    print(out_path)
    for name, count in sorted(counts.items()):
        print(f"{name}={count}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
