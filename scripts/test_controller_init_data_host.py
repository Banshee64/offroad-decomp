#!/usr/bin/env python3
"""Host regression test for PIF controller-status response decoding."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E8E0")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_800970E4;
OSPifRam D_80094B00;

int main(void) {
    __OSContRequesFormat *input = (__OSContRequesFormat *)&D_80094B00;
    OSContStatus output[2];
    u8 pattern;

    D_800970E4 = 2;
    input[0].rxsize = 0;
    input[0].typeh = 0x05;
    input[0].typel = 0x40;
    input[0].status = 0x12;
    input[1].rxsize = 0x80;
    input[1].typeh = 0xaa;
    input[1].typel = 0xbb;
    input[1].status = 0xcc;
    output[0].type = 0;
    output[0].status = 0;
    output[0].errno = 0xff;
    output[1].type = 0x1234;
    output[1].status = 0x56;
    output[1].errno = 0xff;

    func_8005E8E0(&pattern, output);
    if (pattern != 1) return 1;
    if (output[0].type != 0x4005 || output[0].status != 0x12 ||
        output[0].errno != 0) return 2;
    if (output[1].errno != 8 || output[1].type != 0x1234 ||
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
