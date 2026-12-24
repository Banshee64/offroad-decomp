#!/usr/bin/env python3
"""Host regression test for controller-read SI DMA sequencing."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E500")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_80102110;
OSPifRam D_80094B00;
static int access_calls;
static int pack_calls;
static int release_calls;
static int message_calls;
static int dma_calls;
static int directions[2];

void func_800665A4(void) { access_calls++; }
void func_8005E64C(void) { pack_calls++; }
s32 func_80066490(s32 direction, void *buffer) {
    int index;
    if (buffer != &D_80094B00) return -1;
    directions[dma_calls++] = direction;
    if (direction == 0) {
        if (D_80094B00.pifstatus != 0) return -2;
        for (index = 0; index < 15; index++) {
            if (D_80094B00.ramarray[index] != 0xff) return -3;
        }
        return 0x42;
    }
    return 0x24;
}
s32 func_800623F0(OSMesgQueue *queue, OSMesg *message, s32 flags) {
    if (queue != (OSMesgQueue *)0x1234 || message != 0 || flags != 1) message_calls = -100;
    else message_calls++;
    return 0;
}
void func_80066610(void) { release_calls++; }

int main(void) {
    D_80102110 = 0;
    if (func_8005E500((void *)0x1234) != 0x42) return 1;
    if (access_calls != 1 || pack_calls != 1 || release_calls != 1 ||
        message_calls != 1 || dma_calls != 2 || directions[0] != 1 ||
        directions[1] != 0 || D_80102110 != 1) return 2;

    if (func_8005E500((void *)0x1234) != 0x42) return 3;
    if (access_calls != 2 || pack_calls != 1 || release_calls != 2 ||
        message_calls != 1 || dma_calls != 3 || directions[2] != 0) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_start_read.c"
    executable = temp_dir / "controller_start_read"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
