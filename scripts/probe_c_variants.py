#!/usr/bin/env python3
import csv
import itertools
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
    "reversed_first_mul": """
float func_80000450(float *a, float *b) {
    return b[0] * a[0] + a[2] * b[2];
}
""",
    "locals_expr_order": """
float func_80000450(float *a, float *b) {
    float a0 = a[0];
    float b0 = b[0];
    float b2 = b[2];
    float a2 = a[2];
    return (a0 * b0) + (a2 * b2);
}
""",
    "locals_target_load_order": """
float func_80000450(float *a, float *b) {
    float a0 = a[0];
    float b0 = b[0];
    float left = a0 * b0;
    float b2 = b[2];
    float a2 = a[2];
    return left + (a2 * b2);
}
""",
    "temp_products": """
float func_80000450(float *a, float *b) {
    float left = a[0] * b[0];
    float right = a[2] * b[2];
    return left + right;
}
""",
    "indexed_ints": """
float func_80000450(float *a, float *b) {
    int x = 0;
    int z = 2;
    return a[x] * b[x] + a[z] * b[z];
}
""",
}

OPT_FLAGS = [
    ["-O2"],
    ["-O1"],
    ["-Os"],
    ["-O2", "-fno-schedule-insns", "-fno-schedule-insns2"],
    ["-O2", "-fno-tree-reassoc"],
    ["-O2", "-ffloat-store"],
]

ARCH_FLAGS = [
    ["-march=vr4300", "-mtune=vr4300"],
    ["-mips3"],
    ["-mips2"],
]

COMMON_FLAGS = ["-Wall", "-G", "0", "-mno-abicalls", "-fno-pic"]


def run(cmd, **kwargs):
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs)


def words_from_text(path):
    data = path.read_bytes()
    if len(data) % 4 != 0:
        raise ValueError(f"{path} size is not word-aligned")
    return [data[i : i + 4].hex().upper() for i in range(0, len(data), 4)]


def compile_variant(cc, objcopy, objdump, out_dir, variant_name, source, flags, index):
    stem = f"{index:03d}_{variant_name}"
    src = out_dir / f"{stem}.c"
    obj = out_dir / f"{stem}.o"
    text_bin = out_dir / f"{stem}.text.bin"
    dump = out_dir / f"{stem}.objdump"
    src.write_text(source.strip() + "\n")

    cmd = [cc, *COMMON_FLAGS, *flags, "-c", str(src), "-o", str(obj)]
    compiled = run(cmd)
    if compiled.returncode != 0:
        return {
            "variant": variant_name,
            "flags": " ".join(flags),
            "status": "compile_failed",
            "words": "",
            "detail": compiled.stdout.strip().splitlines()[-1] if compiled.stdout.strip() else "",
        }

    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj), str(text_bin)])
    if copied.returncode != 0:
        return {
            "variant": variant_name,
            "flags": " ".join(flags),
            "status": "objcopy_failed",
            "words": "",
            "detail": copied.stdout.strip().splitlines()[-1] if copied.stdout.strip() else "",
        }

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

    return {
        "variant": variant_name,
        "flags": " ".join(flags),
        "status": status,
        "words": " ".join(words),
        "detail": first_diff,
    }


def main():
    repo = Path(__file__).resolve().parent.parent
    out_dir = repo / "build" / "cmatch" / "func_80000450"
    report = repo / "notes" / "cmatch" / "func_80000450_probe.tsv"
    cc = shutil.which("mips64-elf-gcc")
    objcopy = shutil.which("mips64-elf-objcopy")
    objdump = shutil.which("mips64-elf-objdump")
    missing = [name for name, value in (("mips64-elf-gcc", cc), ("mips64-elf-objcopy", objcopy), ("mips64-elf-objdump", objdump)) if not value]
    if missing:
        raise SystemExit(f"missing tools: {', '.join(missing)}")

    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True)
    report.parent.mkdir(parents=True, exist_ok=True)

    rows = []
    index = 0
    for variant_name, source in VARIANTS.items():
        for opt_flags in OPT_FLAGS:
            for arch_flags in ARCH_FLAGS:
                flags = [*arch_flags, *opt_flags]
                rows.append(compile_variant(cc, objcopy, objdump, out_dir, variant_name, source, flags, index))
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
