#!/usr/bin/env python3
"""Host regression test for PIF controller-status response decoding."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005E8E0.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_800970E4;
u8 D_80094B00[64];

int main(void) {
    OffroadContRequestFormat *input = (OffroadContRequestFormat *)D_80094B00;
    OffroadContStatus output[2];
    u8 pattern;

    D_800970E4 = 2;
    input[0].rx_size = 0;
    input[0].type_h = 0x05;
    input[0].type_l = 0x40;
    input[0].status = 0x12;
    input[1].rx_size = 0x80;
    input[1].type_h = 0xaa;
    input[1].type_l = 0xbb;
    input[1].status = 0xcc;
    output[0].type = 0;
    output[0].status = 0;
    output[0].error = 0xff;
    output[1].type = 0x1234;
    output[1].status = 0x56;
    output[1].error = 0xff;

    func_8005E8E0(&pattern, output);
    if (pattern != 1) return 1;
    if (output[0].type != 0x4005 || output[0].status != 0x12 ||
        output[0].error != 0) return 2;
    if (output[1].error != 8 || output[1].type != 0x1234 ||
        output[1].status != 0x56) return 3;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_init_data.c"
    executable = temp_dir / "controller_init_data"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
