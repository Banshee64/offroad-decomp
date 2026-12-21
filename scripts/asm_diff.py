#!/usr/bin/env python3
"""Compile one C candidate and save asm-differ reports without changing the ROM build."""
import argparse
import csv
import fcntl
import hashlib
import html
import json
from datetime import datetime, timezone
from pathlib import Path
import re
import shutil
import subprocess
import sys

from kmc_text_blob import read_function_symbol

ROOT = Path(__file__).resolve().parent.parent


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def ends_module(name):
    """True when name is the last row of a module: the build keeps the zero
    padding after a module's code, so its last row may end in padding."""
    sys.path.insert(0, str(ROOT / "scripts"))
    import c_modules
    found = c_modules.module_for(name, ROOT)
    if not found:
        return False
    rows = [r for r, _n in c_modules.manifest_rows(ROOT) if found[1] <= c_modules.address(r) < found[2]]
    return rows[-1] == name


def choose_source(name, explicit=None):
    if explicit:
        source = explicit.resolve()
    else:
        drafts = sorted((ROOT / "src/nonmatching").rglob(name + ".c"))
        if len(drafts) > 1:
            raise ValueError("Multiple drafts; select one with --source")
        if drafts:
            source = drafts[0]
        else:
            # A function in a module gets a one-function view of it.
            sys.path.insert(0, str(ROOT / "scripts"))
            from c_modules import function_source
            source = function_source(name, ROOT)
    text = source.read_text()
    if "OFFROAD_GAS_EXACT" in text or re.search(r"\.word\s+0x", text):
        raise ValueError("Select semantic C, not an exact-assembly scaffold")
    return source


def comparison(reference, compiled, symbol_size):
    # Ignore only a short zero alignment tail outside the ELF function symbol.
    # KMC return-tail macros can place a real delay-slot nop outside that symbol.
    last_word = int.from_bytes(compiled[len(reference)-4:len(reference)], "big") if len(reference) >= 4 else 0
    opcode = last_word >> 26
    needs_delay_slot = (opcode in (1, 2, 3, 4, 5, 6, 7, 20, 21, 22, 23) or
                        (opcode == 0 and (last_word & 63) in (8, 9)) or
                        (opcode in (16, 17, 18) and ((last_word >> 21) & 31) == 8))
    extra = compiled[len(reference):]
    ignored = (len(extra) if symbol_size <= len(reference) and
               not needs_delay_slot and 0 < len(extra) <= 15 and not any(extra) else 0)
    current = compiled[:-ignored] if ignored else compiled
    first = next((i for i, (a, b) in enumerate(zip(reference, current)) if a != b), None)
    if first is None and len(reference) != len(current):
        first = min(len(reference), len(current))
    return current, {"indexed_bytes_match": current == reference,
                     "first_difference": None if first is None else hex(first),
                     "ignored_zero_alignment_bytes": ignored}


def reference_extent(functions, name, end_function=None, end_address=None):
    meta = functions[name]
    size, start, ram = (int(meta[key], 16) for key in ("rom_size", "rom_start", "ram_start"))
    if end_function and end_address is not None:
        raise ValueError("Choose only one end boundary")
    if end_function:
        end = functions[end_function]
        length = int(end["rom_start"], 16) - start
        if length < size or int(end["ram_start"], 16) - ram != length:
            raise ValueError("End function must follow the start in the same ROM/RAM mapping")
        size = length
    if end_address is not None:
        if end_address % 4 or end_address <= ram:
            raise ValueError("End address must be word-aligned and follow the start")
        # A discovered return can sit inside an indexed scaffold. Require every
        # byte of the requested extent to belong to the same ROM/RAM mapping.
        cursor = ram
        for row in sorted(functions.values(), key=lambda row: int(row["ram_start"], 16)):
            at = int(row["ram_start"], 16)
            if at < ram or at >= end_address:
                continue
            if at != cursor or int(row["rom_start"], 16) - start != at - ram:
                raise ValueError("End address crosses an index gap or ROM/RAM mapping change")
            cursor = at + int(row["rom_size"], 16)
        if cursor < end_address:
            raise ValueError("End address exceeds the indexed extent")
        size = end_address - ram
    return size, start, ram


def html_report(table, metadata):
    title = html.escape(metadata["function"])
    source = html.escape(metadata["source"])
    status = "MATCH" if metadata["indexed_bytes_match"] else "NONMATCHING"
    return f"""<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} assembly comparison</title>
<style>
body {{font:14px monospace;margin:24px;color:#202124;background:#fff;letter-spacing:0}}
h1 {{font-size:20px}} .scroll {{overflow:auto}} table {{border-collapse:collapse}}
td,th {{white-space:pre;padding:2px 18px 2px 8px;text-align:left;border-right:1px solid #ddd}}
th {{background:#eee}} .diff-add {{color:#137333}} .diff-remove {{color:#b3261e}}
.diff-change,.immediate {{color:#8a5500}} .stack {{color:#006b76}}
.register,.register-category {{color:#9a287d}} .delay-slot {{color:#666}}
.rotation-0,.rotation-5 {{color:#8a5500}} .rotation-1,.rotation-6 {{color:#9a287d}}
.rotation-2,.rotation-7 {{color:#006b76}} .rotation-3,.rotation-8 {{color:#137333}}
.rotation-4 {{color:#b3261e}}
</style>
<h1>{title}: {status}</h1><p>{source}</p>
<p>ROM: {metadata['reference_bytes']} bytes. Candidate: {metadata['displayed_candidate_bytes']} bytes.</p>
<div class="scroll">{table}</div></html>
"""


def run(args):
    name = args.function
    if not re.fullmatch(r"func_[0-9A-Fa-f]{8}", name):
        raise ValueError("Expected an indexed function name such as func_80011748")
    with (ROOT / "notes/offroad.us.functions.tsv").open() as stream:
        functions = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
    end_function = getattr(args, "end_function", None)
    end_address = getattr(args, "end_address", None)
    size, start, ram = reference_extent(functions, name, end_function, end_address)
    if not size:
        raise ValueError("Cannot compare an empty indexed range")
    executable = ROOT / "tools/venv-asm-differ/bin/asm-differ"
    if not executable.exists():
        raise ValueError("Install tools/venv-asm-differ first; see docs/asm-differ.md")
    directory = ROOT / "build/asm-differ" / name
    reports = ROOT / "notes/asm-differ" / name
    directory.mkdir(parents=True, exist_ok=True)
    reports.mkdir(parents=True, exist_ok=True)
    # Never display a stale success or stale compiler artifact after a failed run.
    for filename in ("diff.txt", "diff.html", "diff.json", "metadata.json"):
        (reports / filename).unlink(missing_ok=True)
    for path in directory.glob("candidate.*"):
        path.unlink()
    for filename in ("metadata.json", "reference.bin", "current.bin"):
        (directory / filename).unlink(missing_ok=True)
    source = choose_source(name, args.source)
    original_source = source.read_bytes()
    (directory / "source.c").write_bytes(original_source)
    # Request zero extraction bytes so undersized drafts still reach the viewer.
    # The shared helper still compiles and resolves all supported relocations.
    result = subprocess.run([
        sys.executable, str(ROOT / "scripts/kmc_text_blob.py"), str(source), name, "0",
        str(directory / "candidate.wrapper.s"), str(directory / "candidate.bin")
    ], cwd=ROOT, capture_output=True, text=True)
    (directory / "compile.log").write_text(result.stdout + result.stderr)
    if result.returncode:
        raise ValueError(f"Compilation/relocation failed; see {directory / 'compile.log'}")
    if source.read_bytes() != original_source:
        raise ValueError("Source changed during compilation; rerun")
    offset, symbol_size = read_function_symbol(
        shutil.which("mips64-elf-readelf"), directory / "candidate.kmc.o", name)
    compiled = (directory / "candidate.full.bin").read_bytes()[offset:]
    if not compiled or not symbol_size:
        raise ValueError("Compiler produced no function instructions")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    reference = rom[start:start + size]
    if len(reference) != size:
        raise ValueError("Indexed range exceeds reference ROM")
    missing = len(reference) - len(compiled)
    if (0 < missing <= 12 and reference[-missing:] == b"\0" * missing and
            (b"OFFROAD_TRAILING_ZERO_PADDING" in original_source or ends_module(name))):
        compiled += b"\0" * missing
    current, status = comparison(reference, compiled, symbol_size)
    (directory / "reference.bin").write_bytes(reference)
    (directory / "current.bin").write_bytes(current)
    revision = subprocess.check_output(
        ["git", "-C", str(ROOT / "third_party/asm-differ"), "rev-parse", "HEAD"], text=True).strip()
    metadata = {"function": name, "generated_utc": datetime.now(timezone.utc).isoformat(),
                "source": str(source.relative_to(ROOT)) if source.is_relative_to(ROOT) else str(source),
                "ram_start": hex(ram), "rom_start": hex(start), "reference_bytes": size,
                "compiled_available_bytes": len(compiled), "elf_function_bytes": symbol_size,
                "displayed_candidate_bytes": len(current), **status,
                "source_sha256": sha256(original_source), "rom_sha256": sha256(rom),
                "reference_sha256": sha256(reference), "candidate_sha256": sha256(current),
                "asm_differ_revision": revision,
                "end_function": end_function,
                "end_address": hex(end_address) if end_address is not None else None,
                "scope": "Explicit contiguous span" if end_function or end_address is not None else "Single indexed span"}
    metadata["scope"] += "; diagnostic output, not promotion or whole-ROM verification."
    serialized = json.dumps(metadata, indent=2) + "\n"
    (directory / "metadata.json").write_text(serialized)
    command = [str(executable), "--offroad-target", name, hex(ram),
               hex(ram + max(size, len(current))), "--no-pager"]
    rendered = {}
    for format_name, filename in (("plain", "diff.txt"), ("html", "diff.html"), ("json", "diff.json")):
        result = subprocess.run(command + ["--format", format_name], cwd=ROOT,
                                capture_output=True, text=True)
        if result.returncode:
            raise ValueError(f"asm-differ failed: {result.stderr or result.stdout}")
        rendered[filename] = html_report(result.stdout, metadata) if format_name == "html" else result.stdout
    for filename, content in rendered.items():
        (reports / filename).write_text(content)
    (reports / "metadata.json").write_text(serialized)
    print(f"{name}: {'MATCH' if status['indexed_bytes_match'] else 'NONMATCHING'}; "
          f"ROM {size} bytes, candidate {len(current)} bytes")
    print(f"Source: {source}")
    print(f"Reports: {reports}")
    if args.show:
        print((reports / "diff.txt").read_text())
    return 1 if args.check and not status["indexed_bytes_match"] else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("function")
    parser.add_argument("--source", type=Path, help="Override automatic draft/active-source selection")
    boundary = parser.add_mutually_exclusive_group()
    boundary.add_argument("--end-function", help="Exclusive indexed boundary for a routine split across ranges")
    boundary.add_argument("--end-address", type=lambda value: int(value, 0),
                          help="Exclusive RAM boundary for a return inside an indexed scaffold")
    parser.add_argument("--show", action="store_true", help="Also print the plain-text diff")
    parser.add_argument("--check", action="store_true", help="Exit 1 for a byte mismatch; default reports successfully")
    args = parser.parse_args()
    (ROOT / "build/asm-differ").mkdir(parents=True, exist_ok=True)
    # KMC uses shared temporary files. Serialize this command's compiler calls.
    with (ROOT / "build/asm-differ/.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            return run(args)
        except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
            print(f"asm-diff: {error}", file=sys.stderr)
            return 2


if __name__ == "__main__":
    raise SystemExit(main())
