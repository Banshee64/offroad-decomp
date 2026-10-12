#!/usr/bin/env python3
"""Check the recovered non-stolen libaudio voice allocation path."""
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/c_targets/func_8005CBA0.c"

HARNESS = r'''#include "FUNC_SOURCE"

static AudioPhysicalVoice *available;
AudioParameter *func_8005C88C(void) { return 0; }
s32 func_8005CCC8(AudioSynthTiming *synth, AudioPhysicalVoice **voice, s16 priority) {
    (void)synth; (void)priority;
    *voice = available;
    return 0;
}

int main(void) {
    AudioPhysicalVoice physical = {{0}, 0, 0, {0}, 77};
    AudioVoice voice = {{0}, (void *)1, (void *)1, {0}, 1, 2, 3, 4};
    AudioVoiceConfig config = {9, 6, 1};
    AudioSynthTiming synth = {{0}, 500};

    available = &physical;
    if (func_8005CBA0(&synth, &voice, &config) != 1) return 1;
    if (voice.physical_voice != &physical || physical.virtual_voice != &voice) return 2;
    if (physical.offset != 0 || voice.priority != 9 || voice.effects_bus != 6) return 3;
    if (voice.state != 0 || voice.table != 0 || voice.unity_pitch != 1) return 4;
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-syn-alloc-voice-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynAllocVoice: host semantic harness passed")


if __name__ == "__main__":
    main()
