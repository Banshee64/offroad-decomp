#!/usr/bin/env python3
"""Check the recovered deferred libaudio pitch update."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005CF00.c"

HARNESS = r'''#include "FUNC_SOURCE"

static AudioParameter update;
static int set_calls;
AudioParameter *func_8005C88C(void) { return &update; }
s32 set_parameter(AudioFilter *filter, s32 parameter, void *value) {
    (void)filter;
    if (parameter != 3 || value != &update) return -1;
    set_calls++;
    return 0;
}

int main(void) {
    AudioFilter filter = {{0}, set_parameter};
    AudioPhysicalVoice physical = {{0}, &filter, {0}, 20};
    AudioVoice voice = {{0}, &physical};
    AudioSynthTiming synth = {{0}, 400};

    func_8005CF00(&synth, &voice, 1.25f);
    if (set_calls != 1 || update.delta != 420 || update.type != 7) return 1;
    if (update.data != 1.25f) return 2;
    return update.next != 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-syn-set-pitch-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynSetPitch: host semantic harness passed")


if __name__ == "__main__":
    main()
