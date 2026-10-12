#!/usr/bin/env python3
import csv
import os
import shutil
import subprocess
from dataclasses import dataclass
from pathlib import Path


FLAGS = ["-O2", "-mips3", "-mgp32", "-mfp32", "-G", "0"]


@dataclass
class Target:
    name: str
    source: str
    words: list[str]


TARGETS = [
    Target(
        "func_80040E3C",
        """
void *func_80040E3C(void *ptr) {
    return ptr;
}
""",
        ["03E00008", "00801021"],
    ),
    Target(
        "func_80043ED0",
        """
typedef struct {
    char pad0[0x10];
    int active;
    char pad14[0x54];
    int value;
    void *head;
    void *tail;
} TargetStruct;

void func_80043ED0(TargetStruct *self, int value) {
    void *list = (char *)self + 0x4B0;
    self->head = list;
    self->tail = list;
    self->value = value;
    self->active = 1;
}
""",
        ["248204B0", "AC82006C", "AC820070", "24020001", "AC850068", "03E00008", "AC820010"],
    ),
    Target(
        "func_80043EEC",
        """
typedef struct {
    char pad0[4];
    int value;
    char pad8[8];
    int active;
} TargetStruct;

void func_80043EEC(TargetStruct *self, int value) {
    self->value = value;
    self->active = 1;
}
""",
        ["24020001", "AC850004", "03E00008", "AC820010"],
    ),
    Target(
        "func_80044BE0",
        """
typedef struct Node {
    int pad0;
    struct Node *next;
    struct Node *prev;
    int state;
} Node;

void func_80044BE0(Node *head, Node *node) {
    node->next = head->next;
    head->next = node;
    node->state = 0;
}
""",
        ["8C820004", "ACA20004", "AC850004", "03E00008", "ACA0000C"],
    ),
    Target(
        "func_8005728C",
        """
int func_8005728C(void) {
    return 120;
}
""",
        ["03E00008", "24020078"],
    ),
]


def run(cmd, **kwargs):
    return subprocess.run(cmd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs)


def words_from_text(path):
    data = path.read_bytes()
    if len(data) % 4 != 0:
        raise ValueError(f"{path} size is not word-aligned")
    return [data[i : i + 4].hex().upper() for i in range(0, len(data), 4)]


def compile_target(repo, objcopy, objdump, out_dir, target):
    src = out_dir / f"{target.name}.c"
    obj = out_dir / f"{target.name}.o"
    text_bin = out_dir / f"{target.name}.text.bin"
    dump = out_dir / f"{target.name}.objdump"
    log = out_dir / f"{target.name}.log"
    src.write_text(target.source.strip() + "\n")

    gcc_root = repo / "sdk" / "partner106" / "toolroot" / "gcc"
    bin_dir = gcc_root / "mipse" / "bin"
    exew32 = bin_dir / "Exew32.exe"
    gcc_out = bin_dir / "Gcc.out"
    env = os.environ.copy()
    env.update({"WINEDEBUG": "-all", "GCCDIR": str(gcc_root), "GCC_CELF": "on", "N64ALIGN": "on"})

    cmd = ["wine", str(exew32), str(gcc_out), "-c", *FLAGS, str(src.resolve()), "-o", str(obj.resolve())]
    try:
        compiled = run(cmd, cwd=bin_dir, env=env, timeout=45)
        compile_output = compiled.stdout
    except subprocess.TimeoutExpired as exc:
        compile_output = (exc.stdout or "") + "\nTIMEOUT"
        log.write_text(compile_output)
        return {"target": target.name, "status": "compile_timeout", "words": "", "detail": "timeout"}

    log.write_text(compile_output)
    if not obj.exists():
        lower_obj = obj.with_name(obj.name.lower())
        if lower_obj.exists():
            obj = lower_obj
            text_bin = text_bin.with_name(text_bin.name.lower())
            dump = dump.with_name(dump.name.lower())
        else:
            detail = ""
            lines = [line.strip() for line in compile_output.splitlines() if line.strip()]
            if lines:
                detail = lines[-1]
            return {"target": target.name, "status": "compile_failed", "words": "", "detail": detail}

    copied = run([objcopy, "-O", "binary", "--only-section=.text", str(obj), str(text_bin)])
    if copied.returncode != 0:
        return {"target": target.name, "status": "objcopy_failed", "words": "", "detail": copied.stdout.strip()}

    dumped = run([objdump, "-dr", str(obj)])
    dump.write_text(dumped.stdout)

    words = words_from_text(text_bin)
    body_words = list(words)
    while len(body_words) > len(target.words) and body_words[-1] == "00000000":
        body_words.pop()

    status = "exact" if body_words == target.words else "mismatch"
    detail = ""
    for index, expected in enumerate(target.words):
        got = body_words[index] if index < len(body_words) else "<none>"
        if got != expected:
            detail = f"word_{index}: got {got}, expected {expected}"
            break
    if not detail and len(body_words) != len(target.words):
        detail = f"word_count: got {len(body_words)}, expected {len(target.words)}"
    if status == "exact" and len(words) != len(body_words):
        detail = f"trimmed {len(words) - len(body_words)} trailing alignment nop(s)"

    return {"target": target.name, "status": status, "words": " ".join(words), "detail": detail}


def main():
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

    out_dir = repo / "build" / "cmatch" / "kmc-leaf-targets"
    report = repo / "notes" / "cmatch" / "kmc_leaf_targets.tsv"
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True)
    report.parent.mkdir(parents=True, exist_ok=True)

    rows = [compile_target(repo, objcopy, objdump, out_dir, target) for target in TARGETS]

    with report.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["target", "status", "words", "detail"], delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)

    counts = {}
    for row in rows:
        counts[row["status"]] = counts.get(row["status"], 0) + 1
    for status, count in sorted(counts.items()):
        print(f"{status}\t{count}")
    for row in rows:
        print(f"{row['target']}\t{row['status']}\t{row['detail']}")
    print(report)


if __name__ == "__main__":
    main()
