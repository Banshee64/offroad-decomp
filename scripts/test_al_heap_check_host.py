#!/usr/bin/env python3
"""Check that the recovered release alHeapCheck stub remains a no-op."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_800571DC")

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

int main(void) {
    if (func_800571DC(0) != 0) return 1;
    if (func_800571DC(0x1234) != 0) return 2;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-al-heap-check-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alHeapCheck: host semantic harness passed")


if __name__ == "__main__":
    main()
