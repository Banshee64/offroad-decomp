#!/usr/bin/env python3
"""Host regression test for controller-status query submission."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E460")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_80102110;
OSPifRam D_80094B00;
static char calls[16];
static int call_count;
static s32 result_value;
static void *submitted_queue;

void func_800665A4(void) { calls[call_count++] = 'L'; }
void func_8005E994(u8 value) {
    if (value != 0) call_count = -100;
    calls[call_count++] = 'P';
}
s32 func_80066490(s32 direction, void *buffer) {
    if (buffer != &D_80094B00) call_count = -100;
    calls[call_count++] = direction ? 'W' : 'R';
    return result_value;
}
s32 func_800623F0(OSMesgQueue *queue, OSMesg *message, s32 flags) {
    if (message != 0 || flags != 1) call_count = -100;
    submitted_queue = queue;
    calls[call_count++] = 'S';
    return 0;
}
void func_80066610(void) { calls[call_count++] = 'U'; }

int main(void) {
    OSMesgQueue queue;

    result_value = 17;
    D_80102110 = 1;
    call_count = 0;
    if (func_8005E460(&queue) != 17) return 1;
    if (call_count != 6 || calls[0] != 'L' || calls[1] != 'P' ||
        calls[2] != 'W' || calls[3] != 'S' || calls[4] != 'R' ||
        calls[5] != 'U') return 2;
    if (submitted_queue != &queue || D_80102110 != 0) return 3;

    result_value = -2;
    D_80102110 = 0;
    call_count = 0;
    if (func_8005E460(&queue) != -2) return 4;
    if (call_count != 3 || calls[0] != 'L' || calls[1] != 'R' ||
        calls[2] != 'U') return 5;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_query.c"
    executable = temp_dir / "controller_query"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
