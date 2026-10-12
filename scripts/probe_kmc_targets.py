#!/usr/bin/env python3
import csv
import subprocess
import sys
import tempfile
from pathlib import Path


def load_functions(path: Path) -> dict[str, dict[str, str]]:
    with path.open() as f:
        return {row["name"]: row for row in csv.DictReader(f, delimiter="\t")}


def first_diff(a: bytes, b: bytes) -> int | None:
    for i, (left, right) in enumerate(zip(a, b)):
        if left != right:
            return i
    if len(a) != len(b):
        return min(len(a), len(b))
    return None


def words(data: bytes, offset: int, count: int = 4) -> str:
    aligned = offset & ~3
    start = max(0, aligned - 8)
    end = min(len(data), offset + count * 4)
    chunks = [data[i : i + 4].hex().upper() for i in range(start, end, 4)]
    return " ".join(chunks)


def main() -> int:
    repo = Path(__file__).resolve().parent.parent
    functions = load_functions(repo / "notes" / "offroad.us.functions.tsv")
    baserom = (repo / "baseroms" / "offroad.us.z64").read_bytes()

    names = sys.argv[1:]
    if not names:
        names = sorted(path.stem for path in (repo / "src" / "c_targets").glob("func_*.c"))

    print("name\tstatus\tfirst_diff\trom_words\tcompiled_words\tdetail")
    status_code = 0
    with tempfile.TemporaryDirectory(prefix="offroad-kmc-probe-") as tmp:
        tmpdir = Path(tmp)
        for spec in names:
            if "=" in spec:
                name, byte_count_text = spec.split("=", 1)
                byte_count_override = int(byte_count_text, 0)
            else:
                name = spec
                byte_count_override = None
            source = repo / "src" / "c_targets" / f"{name}.c"
            row = functions.get(name)
            if row is None:
                print(f"{name}\terror\t\t\t\tmissing function metadata")
                status_code = 1
                continue
            if not source.exists():
                print(f"{name}\terror\t\t\t\tmissing source")
                status_code = 1
                continue

            byte_count = byte_count_override if byte_count_override is not None else int(row["rom_size"], 16)
            rom_start = int(row["rom_start"], 16)
            expected = baserom[rom_start : rom_start + byte_count]
            wrapper = tmpdir / f"{name}.wrapper.s"
            compiled_bin = tmpdir / f"{name}.text.bin"
            result = subprocess.run(
                [
                    str(repo / "scripts" / "kmc_text_blob.py"),
                    str(source),
                    name,
                    f"{byte_count:#x}",
                    str(wrapper),
                    str(compiled_bin),
                ],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            if result.returncode != 0:
                lines = result.stdout.strip().splitlines()
                detail = " | ".join(lines[-8:]) if lines else "compile failed"
                print(f"{name}\tcompile_failed\t\t\t\t{detail}")
                status_code = 1
                continue

            actual = compiled_bin.read_bytes()
            diff = first_diff(expected, actual)
            if diff is None:
                print(f"{name}\texact\t\t\t\t{byte_count:#x} bytes")
                continue

            status_code = 1
            print(
                f"{name}\tmismatch\t{diff:#x}\t"
                f"{words(expected, diff)}\t{words(actual, diff)}\t"
                f"{byte_count:#x} bytes"
            )

    return status_code


if __name__ == "__main__":
    raise SystemExit(main())
