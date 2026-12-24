#!/usr/bin/env python3
"""Host regression test for stereo-pan update construction."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005D050")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static ALParam update;
static ALParam *allocation_result;
static int allocation_calls;
static int filter_calls;
static void *received_filter;
static s32 received_operation;
static void *received_update;

ALParam *func_8005C88C(void) {
    allocation_calls++;
    return allocation_result;
}

static s32 set_param(void *filter, s32 operation, void *input) {
    filter_calls++;
    received_filter = filter;
    received_operation = operation;
    received_update = input;
    return 0;
}

int main(void) {
    ALSynth synth;
    ALVoice voice;
    PVoice physical_voice;
    ALFilter filter;

    synth.paramSamples = 0x40;
    filter.setParam = set_param;
    physical_voice.channelKnob = &filter;
    physical_voice.offset = 0x12;
    voice.pvoice = &physical_voice;
    allocation_result = &update;
    update.next = &update;
    func_8005D050(&synth, &voice, 0x1ab);
    if (allocation_calls != 1 || filter_calls != 1) return 1;
    if (update.next != 0 || update.type != 12) return 2;
    if (update.data.i != 0xab || update.delta != 0x52) return 3;
    if (received_filter != &filter || received_operation != 3 ||
        received_update != &update) return 4;

    voice.pvoice = 0;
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
