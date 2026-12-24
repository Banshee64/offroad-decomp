#!/usr/bin/env python3
"""Validate start-request payloads and no-op paths with instrumented callbacks."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include <string.h>
#include "src/c_targets/func_8005CE00.c"

static ALStartParamAlt record;
static ALSynth synth;
static ALFilter filter;
static int allocations, conversions, callbacks, exhausted;
static ALWaveTable wave;

ALParam *func_8005C88C(void) {
    ++allocations;
    return exhausted ? 0 : (ALParam *)&record;
}
s32 func_8005C9AC(ALSynth *s, s32 usec) {
    assert(s == &synth && usec == 12345);
    ++conversions;
    return 592;
}
static s32 submit(void *f, s32 command, void *payload) {
    ALStartParamAlt *p = payload;
    assert(f == &filter && command == 3 && p == &record);
    assert(p->next == 0 && p->delta == 507 && p->type == 13);
    assert(p->unity == 1 && p->pitch == 1.25f && p->volume == -123);
    assert(p->pan == 201 && p->fxMix == 250);
    assert(p->samples == 592 && p->wave == &wave);
    ++callbacks;
    return 0;
}
int main(void) {
    PVoice physical;
    ALVoice voice;
    ALStartParamAlt before;
    memset(&physical, 0, sizeof(physical));
    memset(&voice, 0, sizeof(voice));
    synth.paramSamples = 500;
    physical.offset = 7;
    physical.channelKnob = &filter;
    filter.setParam = submit;
    voice.unityPitch = 1;
    memset(&record, 0xA5, sizeof(record));
    before = record;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 0 && conversions == 0 && callbacks == 0);
    assert(memcmp(&record, &before, sizeof(record)) == 0);
    voice.pvoice = &physical;
    exhausted = 1;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 1 && conversions == 0 && callbacks == 0);
    assert(memcmp(&record, &before, sizeof(record)) == 0);
    exhausted = 0;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 2 && conversions == 1 && callbacks == 1);
    assert(voice.pvoice == &physical);
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory(prefix="offroad-start-voice-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-I", str(ROOT),
                        "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynStartVoiceParams: payload and both no-op paths passed")

if __name__ == "__main__":
    main()
