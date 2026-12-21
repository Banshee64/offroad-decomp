#!/usr/bin/env python3
"""Check sample selection and wrapping for the second recovered ring sampler."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_80046888")

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u32 D_80102238;
float D_80080720[1024];

int main(void) {
    int i;
    for (i = 0; i != 1024; i++) D_80080720[i] = (float)i + 0.5f;
    D_80102238 = 37;
    if (func_80046888() != 37.5f || D_80102238 != 38) return 1;
    D_80102238 = 1023;
    if (func_80046888() != 1023.5f || D_80102238 != 0) return 2;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-ring-sampler-second-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("second ring sampler: host semantic harness passed")


if __name__ == "__main__":
    main()
