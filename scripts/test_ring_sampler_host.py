#!/usr/bin/env python3
"""Check sample selection and cursor wrapping for the recovered ring sampler."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_80046738")

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u32 D_80101D6C;
float D_80080720[1024];

int main(void) {
    int i;
    for (i = 0; i != 1024; i++) D_80080720[i] = (float)i + 0.25f;
    D_80101D6C = 17;
    if (func_80046738() != 17.25f || D_80101D6C != 18) return 1;
    D_80101D6C = 1023;
    if (func_80046738() != 1023.25f || D_80101D6C != 0) return 2;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-ring-sampler-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("ring sampler: host semantic harness passed")


if __name__ == "__main__":
    main()
