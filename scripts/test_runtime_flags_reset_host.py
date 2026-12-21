#!/usr/bin/env python3
"""Check the recovered shared runtime-flag reset leaf on the host."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_80046D4C")

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

s32 D_801001CC = 1;
s32 D_80105EDC = 2;
s32 D_800969AC = 3;
volatile s32 D_8012C1F0 = 4;
s32 D_8015E5B4 = 5;

int main(void) {
    if (func_80046D4C() != 0) return 1;
    return D_801001CC || D_80105EDC || D_800969AC || D_8012C1F0 || D_8015E5B4;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-runtime-flags-reset-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("runtime flags reset: host semantic harness passed")


if __name__ == "__main__":
    main()
