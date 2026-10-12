#!/usr/bin/env python3
"""Isolate KMC compare/branch hazard padding without modifying game candidates."""

import json
import os
from pathlib import Path
import shutil
import subprocess


ROOT = Path(__file__).resolve().parents[1]


def main():
    out = ROOT / "build/projection-compare-probe"
    out.mkdir(parents=True, exist_ok=True)
    report = out / "report.json"
    report.unlink(missing_ok=True)
    gcc_root = ROOT / "sdk/partner106/toolroot/gcc"
    bin_dir = gcc_root / "mipse/bin"
    objcopy = shutil.which("mips64-elf-objcopy")
    if objcopy is None:
        raise SystemExit("missing mips64-elf-objcopy")
    env = dict(os.environ, WINEDEBUG="-all", WINEDLLOVERRIDES="winedbg.exe=d",
               GCCDIR=str(gcc_root), GCC_CELF="on", N64ALIGN="on")
    variants = {
        "control": ("", ""),
        "explicit_nop": ("", "nop\n"),
        "mips1": (".set mips1\n", ""),
        "mips2": (".set mips2\n", ""),
        "volatile": (".set volatile\n", ""),
        "noreorder_region": (".set noreorder\n", ""),
        "noreorder_explicit_nop": (".set noreorder\n", "nop\n"),
    }
    results = {}
    for name, (before, gap) in variants.items():
        source = out / (name + ".s")
        obj = out / (name + ".o")
        binary = out / (name + ".bin")
        obj.unlink(missing_ok=True)
        binary.unlink(missing_ok=True)
        source.write_text(
            ".text\n.globl probe\nprobe:\n" + before
            + "c.lt.s $f6,$f20\n" + gap + "li $2,1\n"
            + ".set noreorder\n.set nomacro\nbc1t done\n"
            + "add.s $f8,$f0,$f16\n.set macro\n.set reorder\n"
            + "move $2,$0\ndone:\n"
            + ".set noreorder\njr $31\nnop\n"
        )
        command = ["timeout", "-k", "2s", "20s", "wine",
                   str(bin_dir / "Exew32.exe"), str(bin_dir / "Gcc.out"),
                   "-c", "-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0",
                   str(source), "-o", str(obj)]
        compiled = subprocess.run(command, cwd=bin_dir, env=env, timeout=25,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  text=True)
        (out / (name + ".log")).write_text(compiled.stdout)
        # KMC can fault during Wine teardown after emitting a valid fresh object.
        if not obj.exists():
            raise SystemExit(f"{name}: no fresh object; see {name}.log")
        subprocess.run([objcopy, "-O", "binary", "--only-section=.text",
                        str(obj), str(binary)], check=True)
        blob = binary.read_bytes()
        words = [blob[i:i + 4].hex() for i in range(0, len(blob), 4)]
        results[name] = {"compiler_exit": compiled.returncode, "command": command,
                         "words": words}
        print(name, " ".join(words), flush=True)
    control = ["4614303c", "24020001", "00000000", "45010002",
               "46100200", "00001021", "03e00008", "00000000"]
    explicit = [control[0], control[2], control[1], *control[3:]]
    unpadded = [control[0], control[1], *control[3:], "00000000"]
    expected = {name: control for name in variants}
    expected.update(explicit_nop=explicit, noreorder_explicit_nop=explicit,
                    noreorder_region=unpadded)
    failures = [name for name in variants if results[name]["words"] != expected[name]]
    report.write_text(json.dumps({"scope": "Assembler diagnostic only; not matching C",
                                  "failed_checks": failures,
                                  "variants": results}, indent=2) + "\n")
    print(report)
    if failures:
        raise SystemExit("unexpected assembler behavior: " + ", ".join(failures))


if __name__ == "__main__":
    main()
