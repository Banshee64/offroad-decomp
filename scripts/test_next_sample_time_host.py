#!/usr/bin/env python3
"""Check the recovered libaudio pending-player selection traversal."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005C9F8")

HARNESS = r'''#include "FUNC_SOURCE"

u8 synthesizer_rodata_0020;
u8 synthesizer_rodata_0024;
void func_80062DC0(char *expression, char *file, s32 line) {
    (void)file; (void)expression; (void)line;
}

int main(void) {
    ALPlayer first = {0};
    ALPlayer second = {0};
    ALPlayer third = {0};
    ALSynth synth = {0};
    ALPlayer *selected = 0;

    first.samplesLeft = 500;
    second.samplesLeft = 300;
    third.samplesLeft = 400;
    synth.head = &first;
    synth.curSamples = 100;

    first.next = &second;
    second.next = &third;
    if (func_8005C9F8(&synth, &selected) != 300) return 1;
    if (selected != &second) return 2;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-next-sample-time-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("__nextSampleTime: host semantic harness passed")


if __name__ == "__main__":
    main()
