#!/usr/bin/env python3
"""Host regression test for stereo-pan update construction."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005D050.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static OffroadAudioParam update;
static OffroadAudioParam *allocation_result;
static int allocation_calls;
static int filter_calls;
static OffroadFilter *received_filter;
static s32 received_operation;
static OffroadAudioParam *received_update;

OffroadAudioParam *func_8005C88C(void) {
    allocation_calls++;
    return allocation_result;
}

static void set_param(OffroadFilter *filter, s32 operation,
                      OffroadAudioParam *input) {
    filter_calls++;
    received_filter = filter;
    received_operation = operation;
    received_update = input;
}

int main(void) {
    OffroadSynth synth;
    OffroadVoice voice;
    OffroadPhysicalVoice physical_voice;
    OffroadFilter filter;

    synth.param_samples = 0x40;
    filter.set_param = set_param;
    physical_voice.filter = &filter;
    physical_voice.offset = 0x12;
    voice.physical_voice = &physical_voice;
    allocation_result = &update;
    update.next = &update;
    func_8005D050(&synth, &voice, 0x1ab);
    if (allocation_calls != 1 || filter_calls != 1) return 1;
    if (update.next != 0 || update.type != 12) return 2;
    if (update.value != 0xab || update.delta != 0x52) return 3;
    if (received_filter != &filter || received_operation != 3 ||
        received_update != &update) return 4;

    voice.physical_voice = 0;
    func_8005D050(&synth, &voice, 0x55);
    if (allocation_calls != 1 || filter_calls != 1) return 5;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "audio_pan.c"
    executable = temp_dir / "audio_pan"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
