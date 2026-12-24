#!/usr/bin/env python3
"""Check the recovered deferred libaudio voice-stop request."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_8005CD80")

HARNESS = r'''#include "FUNC_SOURCE"

static ALParam update;
static int set_calls;
ALParam *func_8005C88C(void) { return &update; }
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
    physical.offset = 23;
    voice.pvoice = &physical;
    synth.paramSamples = 400;

    func_8005CD80(&synth, &voice);
    if (set_calls != 1 || update.delta != 423 || update.type != 15) return 1;
    return update.next != 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-syn-stop-voice-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynStopVoice: host semantic harness passed")


if __name__ == "__main__":
    main()
