#!/usr/bin/env python3
"""Check the recovered deferred and immediate libaudio voice-release paths."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005CB00.c"

HARNESS = r'''#include "FUNC_SOURCE"

static AudioFreeParameter update;
static AudioFreeParameter *available;
static AudioPhysicalVoice *freed;
static int set_calls;

AudioFreeParameter *func_8005C88C(void) { return available; }
void func_8005C924(AudioSynthTiming *synth, AudioPhysicalVoice *voice) {
    (void)synth;
    freed = voice;
}
s32 set_parameter(AudioFilter *filter, s32 parameter, void *value) {
    (void)filter;
    if (parameter != 3 || value != &update) return -1;
    set_calls++;
    return 0;
}

int main(void) {
    AudioFilter filter = {{0}, set_parameter};
    AudioPhysicalVoice physical = {{0}, &filter, {0}, 25};
    AudioVoice voice = {{0}, &physical};
    AudioSynthTiming synth = {{0}, 100};

    available = &update;
    func_8005CB00(&synth, &voice);
    if (voice.physical_voice != 0 || set_calls != 1 || freed != 0) return 1;
    if (update.delta != 125 || update.type != 0 || update.physical_voice != &physical) return 2;

    physical.offset = 0;
    voice.physical_voice = &physical;
    func_8005CB00(&synth, &voice);
    if (voice.physical_voice != 0 || freed != &physical) return 3;

    physical.offset = 7;
    voice.physical_voice = &physical;
    available = 0;
    func_8005CB00(&synth, &voice);
    return voice.physical_voice != &physical;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-syn-free-voice-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynFreeVoice: host semantic harness passed")


if __name__ == "__main__":
    main()
