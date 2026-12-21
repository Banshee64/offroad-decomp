#!/usr/bin/env python3
"""Check the six-record runtime-slot initializer on a native host."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_80046E3C")

HARNESS = r'''#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

volatile SoundSlot D_80103380[6];

int main(void) {
    int i;
    for (i = 0; i != 6; i++) {
        D_80103380[i].volume = 1;
        D_80103380[i].id = 1;
        D_80103380[i].flags = 1;
        D_80103380[i].priority = 1;
        D_80103380[i].unk8 = 1;
        D_80103380[i].priorityScale = 0.0f;
    }
    func_80046E3C();
    for (i = 0; i != 6; i++) {
        if (D_80103380[i].volume || D_80103380[i].flags ||
            D_80103380[i].priority || D_80103380[i].unk8 ||
            D_80103380[i].id != -1 || D_80103380[i].priorityScale != 1.0f) return 1;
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
