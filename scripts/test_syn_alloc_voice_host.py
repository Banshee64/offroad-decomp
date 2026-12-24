#!/usr/bin/env python3
"""Check the recovered non-stolen libaudio voice allocation path."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005CBA0")

HARNESS = r'''#include "FUNC_SOURCE"

static PVoice *available;
ALParam *func_8005C88C(void) { return 0; }
s32 func_8005CCC8(ALSynth *synth, PVoice **voice, s16 priority) {
    (void)synth; (void)priority;
    *voice = available;
    return 0;
}

int main(void) {
    PVoice physical = {0};
    ALVoice voice = {{0}, (void *)1, (void *)1, 0, 1, 2, 3, 4};
    ALVoiceConfig config = {9, 6, 1};
    ALSynth synth = {0};

    physical.offset = 77;
    synth.paramSamples = 500;

    available = &physical;
    if (func_8005CBA0(&synth, &voice, &config) != 1) return 1;
    if (voice.pvoice != &physical || physical.vvoice != &voice) return 2;
    if (physical.offset != 0 || voice.priority != 9 || voice.fxBus != 6) return 3;
    if (voice.state != 0 || voice.table != 0 || voice.unityPitch != 1) return 4;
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
