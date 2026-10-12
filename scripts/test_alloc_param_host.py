#!/usr/bin/env python3
"""Check the recovered synthesizer parameter free-list pop."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005C88C.c"

HARNESS = r'''#include "FUNC_SOURCE"

static AudioSynthParams synth;
AudioSynthParams *alGlobals = &synth;

int main(void) {
    AudioParam first = {0};
    AudioParam second = {0};

    if (func_8005C88C() != 0) return 1;
    first.next = &second;
    synth.param_list = &first;
    if (func_8005C88C() != &first) return 2;
    if (first.next != 0 || synth.param_list != &second) return 3;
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
