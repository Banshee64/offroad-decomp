#!/usr/bin/env python3
import csv
import itertools
import argparse
import os
import shutil
import subprocess
from pathlib import Path


TARGET_WORDS = [
    "C4840000",
    "C4A00000",
    "46002102",
    "C4A20008",
    "C4800008",
    "46020002",
    "03E00008",
    "46002000",
]

VARIANTS = {
    "direct": """
float func_80000450(float *a, float *b) {
    return a[0] * b[0] + a[2] * b[2];
}
""",
    "target_order_locals": """
float func_80000450(float *a, float *b) {
    float a0 = a[0];
    float b0 = b[0];
    float left = a0 * b0;
    float b2 = b[2];
    float a2 = a[2];
    return left + a2 * b2;
}
""",
    "explicit_first_product": """
float func_80000450(float *a, float *b) {
    float left;
    left = a[0] * b[0];
    return left + a[2] * b[2];
}
""",
    "commute_second": """
float func_80000450(float *a, float *b) {
    return a[0] * b[0] + b[2] * a[2];
}
""",
    "reverse_terms": """
float func_80000450(float *a, float *b) {
    return a[2] * b[2] + a[0] * b[0];
}
""",
    "index_bytes": """
float func_80000450(float *a, float *b) {
    char *ap = (char *)a;
    char *bp = (char *)b;
    return *(float *)(ap + 0) * *(float *)(bp + 0) + *(float *)(ap + 8) * *(float *)(bp + 8);
}
""",
}

FLAG_SETS = [
    ["-O", "-mips2", "-mgp32", "-mfp32", "-G", "0"],
    ["-O2", "-mips2", "-mgp32", "-mfp32", "-G", "0"],
    ["-O3", "-mips2", "-mgp32", "-mfp32", "-G", "0"],
    ["-O", "-mips3", "-mgp32", "-mfp32", "-G", "0"],
    ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0"],
    ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0", "-funsigned-char"],
]

QUICK_VARIANTS = {
    "direct": VARIANTS["direct"],
    "target_order_locals": VARIANTS["target_order_locals"],
}

QUICK_FLAG_SETS = [
    ["-O2", "-mips2", "-mgp32", "-mfp32", "-G", "0"],
    ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0"],
]


def run(cmd, **kwargs):
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs)


def words_from_text(path):
    data = path.read_bytes()
    if len(data) % 4 != 0:
        raise ValueError(f"{path} size is not word-aligned")
    return [data[i : i + 4].hex().upper() for i in range(0, len(data), 4)]


def detail_from_output(output):
    lines = [line.strip() for line in output.splitlines() if line.strip()]
    if not lines:
        return ""
    interesting = [line for line in lines if "error" in line.lower() or "cannot" in line.lower() or "failed" in line.lower()]
    return (interesting or lines)[-1]


def compile_variant(repo, objcopy, objdump, out_dir, variant_name, source, flags, index):
    stem = f"{index:03d}_{variant_name}"
    src = out_dir / f"{stem}.c"
    obj = out_dir / f"{stem}.o"
    text_bin = out_dir / f"{stem}.text.bin"
    dump = out_dir / f"{stem}.objdump"
    log = out_dir / f"{stem}.log"
    src.write_text(source.strip() + "\n")

    gcc_root = repo / "sdk" / "partner106" / "toolroot" / "gcc"
    bin_dir = gcc_root / "mipse" / "bin"
    exew32 = bin_dir / "Exew32.exe"
    gcc_out = bin_dir / "Gcc.out"
    env = os.environ.copy()
    env.update({"WINEDEBUG": "-all", "GCCDIR": str(gcc_root), "GCC_CELF": "on", "N64ALIGN": "on"})

    cmd = ["wine", str(exew32), str(gcc_out), "-c", *flags, str(src.resolve()), "-o", str(obj.resolve())]
    try:
        compiled = run(cmd, cwd=bin_dir, env=env, timeout=45)
        compile_output = compiled.stdout
    except subprocess.TimeoutExpired as exc:
        compile_output = (exc.stdout or "") + "\nTIMEOUT"
        log.write_text(compile_output)
        return {"variant": variant_name, "flags": " ".join(flags), "status": "compile_timeout", "words": "", "detail": detail_from_output(compile_output)}

    log.write_text(compile_output)
    if not obj.exists():
        return {"variant": variant_name, "flags": " ".join(flags), "status": "compile_failed", "words": "", "detail": detail_from_output(compile_output)}

    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj), str(text_bin)])
    if copied.returncode != 0:
        return {"variant": variant_name, "flags": " ".join(flags), "status": "objcopy_failed", "words": "", "detail": detail_from_output(copied.stdout)}

    dumped = run([objdump, "-dr", str(obj)])
    dump.write_text(dumped.stdout)
    words = words_from_text(text_bin)
    target_len = len(TARGET_WORDS)
    status = "exact" if words[:target_len] == TARGET_WORDS else "mismatch"
    if status == "exact" and len(words) != target_len:
        status = "exact_prefix_extra_text"

    first_diff = ""
    for pos, (got, expected) in enumerate(itertools.zip_longest(words, TARGET_WORDS, fillvalue="")):
        if got != expected:
            first_diff = f"word_{pos}: got {got or '<none>'}, expected {expected or '<none>'}"
            break

    return {"variant": variant_name, "flags": " ".join(flags), "status": status, "words": " ".join(words), "detail": first_diff}


def main():
    parser = argparse.ArgumentParser(description="Probe KMC exeGCC variants for func_80000450.")
    parser.add_argument("--full", action="store_true", help="run the slower full source/flag matrix")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    gcc_root = repo / "sdk" / "partner106" / "toolroot" / "gcc"
    exew32 = gcc_root / "mipse" / "bin" / "Exew32.exe"
    gcc_out = gcc_root / "mipse" / "bin" / "Gcc.out"
    objcopy = shutil.which("mips64-elf-objcopy")
    objdump = shutil.which("mips64-elf-objdump")
    missing = []
    if not exew32.exists() or not gcc_out.exists():
        missing.append("sdk/partner106/toolroot/gcc/mipse/bin/{Exew32.exe,Gcc.out}")
    if not objcopy:
        missing.append("mips64-elf-objcopy")
    if not objdump:
        missing.append("mips64-elf-objdump")
    if missing:
        raise SystemExit(f"missing tools: {', '.join(missing)}")

    out_dir = repo / "build" / "cmatch" / "func_80000450-kmc106"
    report = repo / "notes" / "cmatch" / "func_80000450_kmc106_probe.tsv"
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True)
    report.parent.mkdir(parents=True, exist_ok=True)

    rows = []
    index = 0
    variants = VARIANTS if args.full else QUICK_VARIANTS
    flag_sets = FLAG_SETS if args.full else QUICK_FLAG_SETS
    for variant_name, source in variants.items():
        for flags in flag_sets:
            rows.append(compile_variant(repo, objcopy, objdump, out_dir, variant_name, source, flags, index))
            index += 1

    with report.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["variant", "flags", "status", "words", "detail"], delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)

    counts = {}
    for row in rows:
        counts[row["status"]] = counts.get(row["status"], 0) + 1
    for status, count in sorted(counts.items()):
        print(f"{status}\t{count}")
    exact = [row for row in rows if row["status"].startswith("exact")]
    if exact:
        print("matching candidates:")
        for row in exact:
            print(f"{row['variant']}\t{row['flags']}")
    else:
        print("no exact candidates")
    print(report)


if __name__ == "__main__":
    main()
