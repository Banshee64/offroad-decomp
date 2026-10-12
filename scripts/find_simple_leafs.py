#!/usr/bin/env python3
import argparse
import re
from collections import defaultdict
from pathlib import Path


LABEL_RE = re.compile(r"^(func_[0-9A-Fa-f]{8}|D_[0-9A-Fa-f]{8}):$")
WORD_RE = re.compile(r"/\*\s*([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]{8})\s*\*/")


def parse_functions(asm_path: Path):
    functions = []
    current = None

    for line in asm_path.read_text().splitlines():
        stripped = line.strip()
        label = LABEL_RE.match(stripped)
        if label and not stripped.startswith(".L"):
            if current and current["words"]:
                functions.append(current)
            current = {"name": label.group(1), "rom": None, "ram": None, "words": []}
            continue

        if not current:
            continue

        word = WORD_RE.search(line)
        if not word:
            continue
        if current["rom"] is None:
            current["rom"] = int(word.group(1), 16)
            current["ram"] = int(word.group(2), 16)
        current["words"].append(word.group(3).upper())

    if current and current["words"]:
        functions.append(current)

    return functions


def classify(words):
    if "03E00008" not in words:
        return None
    jr_index = words.index("03E00008")
    if jr_index != len(words) - 2:
        return None
    if any(word.startswith("0C") or word.startswith("08") for word in words[:jr_index]):
        return None

    body = words[: jr_index + 2]
    if body == ["03E00008", "00801021"]:
        return "return_a0"
    if body[0] == "03E00008" and body[1].startswith("2402"):
        return f"return_const_{int(body[1][4:], 16)}"
    if len(body) <= 8:
        return f"short_leaf_{len(body) * 4:02X}"
    return None


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("asm", type=Path)
    parser.add_argument("--max-bytes", type=lambda value: int(value, 0), default=0x30)
    args = parser.parse_args()

    groups = defaultdict(list)
    for function in parse_functions(args.asm):
        words = function["words"]
        if len(words) * 4 > args.max_bytes:
            continue
        kind = classify(words)
        if not kind:
            continue
        groups[(kind, " ".join(words))].append(function)

    print("kind\tcount\tname\trom_start\tram_start\tbytes\twords")
    for (kind, words), functions in sorted(groups.items(), key=lambda item: (-len(item[1]), item[0][0], item[0][1])):
        for function in functions:
            print(
                f"{kind}\t"
                f"{len(functions)}\t"
                f"{function['name']}\t"
                f"0x{function['rom']:06X}\t"
                f"0x{function['ram']:08X}\t"
                f"0x{len(function['words']) * 4:X}\t"
                f"{words}"
            )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
