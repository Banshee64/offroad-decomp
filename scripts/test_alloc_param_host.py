#!/usr/bin/env python3
"""Check the recovered synthesizer parameter free-list pop."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005C88C")

HARNESS = r'''#include "FUNC_SOURCE"

static ALGlobals synth;
ALGlobals *alGlobals = &synth;

int main(void) {
    ALParam first = {0};
    ALParam second = {0};

    if (func_8005C88C() != 0) return 1;
    first.next = &second;
    synth.drvr.paramList = &first;
    if (func_8005C88C() != &first) return 2;
    if (first.next != 0 || synth.drvr.paramList != &second) return 3;
    return func_8005C88C() != &second;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-alloc-param-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("__allocParam: host semantic harness passed")


if __name__ == "__main__":
    main()
