#!/usr/bin/env python3
"""Check the six-record runtime-slot initializer on a native host."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_80046E3C.c"

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

OffroadRuntimeSlot D_80103380[6];

int main(void) {
    int i;
    for (i = 0; i != 6; i++) {
        D_80103380[i].field00 = 1;
        D_80103380[i].field02 = 1;
        D_80103380[i].field04 = 1;
        D_80103380[i].field06 = 1;
        D_80103380[i].field08 = 1;
        D_80103380[i].value0C = 0.0f;
    }
    func_80046E3C();
    for (i = 0; i != 6; i++) {
        if (D_80103380[i].field00 || D_80103380[i].field04 ||
            D_80103380[i].field06 || D_80103380[i].field08 ||
            D_80103380[i].field02 != -1 || D_80103380[i].value0C != 1.0f) return 1;
    }
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-runtime-slots-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("runtime slots: host semantic harness passed")


if __name__ == "__main__":
    main()
