#!/usr/bin/env python3
"""Compare KMC scheduling options for the four-corner projection draft."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import kmc_text_blob as kmc

ROOT = Path(__file__).resolve().parent.parent
OPTIONS = {
    "baseline": [],
    "no-sched1": ["-fno-schedule-insns"],
    "no-sched2": ["-fno-schedule-insns2"],
    "no-delayed-branch": ["-fno-delayed-branch"],
    "o1": ["-O1"],
    "o3": ["-O3"],
    "mips2": ["-mips2"],
}


def main():
    source = ROOT / "src/nonmatching/func_80043784.c"
    start, end = 0x80043784, 0x80043BF8
    reference = (ROOT / "baseroms/offroad.us.z64").read_bytes()[
        start - 0x80000000 + 0xC00:end - 0x80000000 + 0xC00]
    root = ROOT / "sdk/partner106/toolroot/gcc"
    bin_dir = root / "mipse/bin"
    readelf, objcopy = shutil.which("mips64-elf-readelf"), shutil.which("mips64-elf-objcopy")
    if not readelf or not objcopy:
        raise SystemExit("missing MIPS binutils")
    env = {**os.environ, "WINEDEBUG": "-all", "WINEDLLOVERRIDES": "winedbg.exe=d",
           "GCCDIR": str(root), "GCC_CELF": "on", "N64ALIGN": "on"}
    output = ROOT / "build/four-corner-compiler"
    output.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="probe-", dir=output))
    original = source.read_bytes()
    rows = []
    for name, extra in OPTIONS.items():
        flags = list(kmc.KMC_FLAGS)
        if name == "mips2":
            flags[flags.index("-mips3")] = "-mips2"
        elif name in ("o1", "o3"):
            flags[flags.index("-O2")] = extra[0]
        else:
            flags.extend(extra)
        obj, blob = work / f"{name}.o", work / f"{name}.bin"
        command = ["timeout", "-k", "2s", "20s", "wine", str(bin_dir / "Exew32.exe"),
                   str(bin_dir / "Gcc.out"), "-c", *flags, "-I", str(ROOT / "include"),
                   str(source), "-o", str(obj)]
        result = subprocess.run(command, cwd=bin_dir, env=env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=25)
        (work / f"{name}.log").write_text(result.stdout)
        row = {"name": name, "flags": flags, "driver_exit": result.returncode}
        rows.append(row)
        if not obj.exists():
            row["status"] = "no_object"
            continue
        subprocess.run([objcopy, "-O", "binary", "--only-section=.text", str(obj), str(blob)], check=True)
        offset, size = kmc.read_function_symbol(readelf, obj, "func_80043784")
        kmc.patch_known_relocations(ROOT, readelf, obj, blob, start - offset)
        body = blob.read_bytes()[offset:]
        same = sum(body[i:i + 4] == reference[i:i + 4] for i in range(0, min(len(body), len(reference)), 4))
        row.update(status="exact" if body[:len(reference)] == reference and not any(body[len(reference):]) else "nonmatching",
                   elf_bytes=size, bytes=len(body), positional_words=same,
                   reference_words=len(reference) // 4, sha256=hashlib.sha256(body).hexdigest())
        print(name, row["status"], f"{same}/{len(reference)//4}", flush=True)
    assert source.read_bytes() == original, "probe changed source"
    report = {"source_sha256": hashlib.sha256(original).hexdigest(), "results": rows,
              "scope": "Isolated compiler flag comparison; no active build flags changed."}
    (work / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    (output / "latest.json").write_text(json.dumps(report, indent=2) + "\n")
    print(output / "latest.json")


if __name__ == "__main__":
    main()
