#!/usr/bin/env python3
import argparse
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
    "target_order_locals": """
float func_80000450(float *a, float *b) {
    float a0 = a[0];
    float b0 = b[0];
    float left = a0 * b0;
    float b2 = b[2];
    float a2 = a[2];
    float right = a2 * b2;
    return left + right;
}
""",
    "ordered_volatile_ptrs": """
float func_80000450(volatile float *a, volatile float *b) {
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
    ["-O", "-mips2", "-G", "0", "-non_shared"],
    ["-O2", "-mips2", "-G", "0", "-non_shared"],
    ["-O3", "-mips2", "-G", "0", "-non_shared"],
    ["-O", "-mips3", "-G", "0", "-non_shared"],
    ["-O2", "-mips3", "-G", "0", "-non_shared"],
    ["-O", "-mips2", "-G", "0", "-non_shared", "-Xcpluscomm"],
    ["-O2", "-mips2", "-G", "0", "-non_shared", "-Xcpluscomm"],
]


def run(cmd, **kwargs):
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs)


def words_from_text(path):
    data = path.read_bytes()
    return [data[i : i + 4].hex().upper() for i in range(0, len(data), 4)]


def compile_variant(cc, objcopy, out_dir, variant_name, source, flags, index):
    stem = f"{index:03d}_{variant_name}"
    src = out_dir / f"{stem}.c"
    obj = out_dir / f"{stem}.o"
    text_bin = out_dir / f"{stem}.text.bin"
    log = out_dir / f"{stem}.log"
    src.write_text(source.strip() + "\n")

    cmd = [str(cc), "-c", *flags, str(src), "-o", str(obj)]
    compiled = run(cmd)
    log.write_text(compiled.stdout)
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
    parser = argparse.ArgumentParser(description="Probe IDO C variants for func_80000450.")
    parser.add_argument("--version", choices=["5.3", "7.1"], default="7.1")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    cc = repo / "third_party" / "ido-static-recomp" / "build" / args.version / "out" / "cc"
    objcopy = shutil.which("mips64-elf-objcopy")
    if not cc.exists():
        raise SystemExit(f"missing IDO {args.version} cc; run `make -C third_party/ido-static-recomp VERSION={args.version}`")
    if not objcopy:
        raise SystemExit("missing mips64-elf-objcopy")

    version_tag = args.version.replace(".", "")
    out_dir = repo / "build" / "cmatch" / f"func_80000450-ido{version_tag}"
    report = repo / "notes" / "cmatch" / f"func_80000450_ido{version_tag}_probe.tsv"
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True)
    report.parent.mkdir(parents=True, exist_ok=True)

    rows = []
    index = 0
    for variant_name, source in VARIANTS.items():
        for flags in FLAG_SETS:
            rows.append(compile_variant(cc, objcopy, out_dir, variant_name, source, flags, index))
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
