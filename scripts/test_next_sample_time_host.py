#!/usr/bin/env python3
"""Check the recovered libaudio pending-player selection traversal."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005C9F8.c"

HARNESS = r'''#include "FUNC_SOURCE"

u8 synthesizer_rodata_0020;
u8 synthesizer_rodata_0024;
void func_80062DC0(void *file, void *expression, int line) {
    (void)file; (void)expression; (void)line;
}

int main(void) {
    AudioPlayer first = {0, {0}, 500};
    AudioPlayer second = {0, {0}, 300};
    AudioPlayer third = {0, {0}, 400};
    AudioSynth synth = {&first, {0}, 100};
    AudioPlayer *selected = 0;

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
