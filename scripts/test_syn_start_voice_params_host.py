#!/usr/bin/env python3
"""Validate start-request payloads and no-op paths with instrumented callbacks."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include <string.h>
#include "src/c_targets/func_8005CE00.c"

static AudioStartParameter record;
static AudioSynthTiming synth;
static AudioFilter filter;
static int allocations, conversions, callbacks, exhausted;
static int wave;

AudioStartParameter *func_8005C88C(void) {
    ++allocations;
    return exhausted ? 0 : &record;
}
s32 func_8005C9AC(AudioSynthTiming *s, s32 usec) {
    assert(s == &synth && usec == 12345);
    ++conversions;
    return 592;
}
static s32 submit(AudioFilter *f, s32 command, void *payload) {
    AudioStartParameter *p = payload;
    assert(f == &filter && command == 3 && p == &record);
    assert(p->next == 0 && p->delta == 507 && p->type == 13);
    assert(p->unity == 1 && p->pitch == 1.25f && p->volume == -123);
    assert(p->pan == 201 && p->effects_mix == 250);
    assert(p->samples == 592 && p->wave == &wave);
    ++callbacks;
    return 0;
}
int main(void) {
    AudioPhysicalVoice physical = {0};
    AudioVoice voice = {0};
    AudioStartParameter before;
    synth.parameter_samples = 500;
    physical.offset = 7;
    physical.channel_knob = &filter;
    filter.set_parameter = submit;
    voice.unity_pitch = 1;
    memset(&record, 0xA5, sizeof(record));
    before = record;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 0 && conversions == 0 && callbacks == 0);
    assert(memcmp(&record, &before, sizeof(record)) == 0);
    voice.physical_voice = &physical;
    exhausted = 1;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 1 && conversions == 0 && callbacks == 0);
    assert(memcmp(&record, &before, sizeof(record)) == 0);
    exhausted = 0;
    func_8005CE00(&synth, &voice, &wave, 1.25f, -123, 201, 250, 12345);
    assert(allocations == 2 && conversions == 1 && callbacks == 1);
    assert(voice.physical_voice == &physical);
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory(prefix="offroad-start-voice-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(HARNESS)
        subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-I", str(ROOT),
                        "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("alSynStartVoiceParams: payload and both no-op paths passed")

if __name__ == "__main__":
    main()
