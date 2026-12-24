#!/usr/bin/env python3
"""Check the recovered deferred and immediate libaudio voice-release paths."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005CB00")

HARNESS = r'''#include "FUNC_SOURCE"

static ALFreeParam update;
static ALFreeParam *available;
static PVoice *freed;
static int set_calls;

ALParam *func_8005C88C(void) { return (ALParam *)available; }
void func_8005C924(ALSynth *synth, PVoice *voice) {
    (void)synth;
    freed = voice;
}
s32 set_parameter(void *filter, s32 parameter, void *value) {
    (void)filter;
    if (parameter != 3 || value != &update) return -1;
    set_calls++;
    return 0;
}

int main(void) {
    ALFilter filter = {0, 0, set_parameter};
    PVoice physical = {{0}};
    ALVoice voice = {{0}};
    ALSynth synth = {0};

    physical.channelKnob = &filter;
    physical.offset = 25;
    voice.pvoice = &physical;
    synth.paramSamples = 100;

    available = &update;
    func_8005CB00(&synth, &voice);
    if (voice.pvoice != 0 || set_calls != 1 || freed != 0) return 1;
    if (update.delta != 125 || update.type != 0 || update.pvoice != &physical) return 2;

    physical.offset = 0;
    voice.pvoice = &physical;
    func_8005CB00(&synth, &voice);
    if (voice.pvoice != 0 || freed != &physical) return 3;

    physical.offset = 7;
    voice.pvoice = &physical;
    available = 0;
    func_8005CB00(&synth, &voice);
    return voice.pvoice != &physical;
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
