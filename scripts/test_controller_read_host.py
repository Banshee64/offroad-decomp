#!/usr/bin/env python3
"""Host regression test for controller PIF response decoding."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E5B0")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_800970E4;
OSPifRam D_80094B00;

int main(void) {
    __OSContReadFormat *input = (__OSContReadFormat *)&D_80094B00;
    OSContPad output[2];

    D_800970E4 = 2;
    input[0].rxsize = 0;
    input[0].button = 0x1234;
    input[0].stick_x = -3;
    input[0].stick_y = 4;
    input[1].rxsize = 0xc0;
    input[1].button = 0xabcd;
    input[1].stick_x = 7;
    input[1].stick_y = -8;
    output[0].button = 0;
    output[0].stick_x = 0;
    output[0].stick_y = 0;
    output[0].errno = 0xff;
    output[1].button = 0x5678;
    output[1].stick_x = 9;
    output[1].stick_y = 10;
    output[1].errno = 0xff;
    func_8005E5B0(output);
    if (output[0].errno != 0 || output[0].button != 0x1234) return 1;
    if (output[0].stick_x != -3 || output[0].stick_y != 4) return 2;
    if (output[1].errno != 12) return 3;
    if (output[1].button != 0x5678 || output[1].stick_x != 9 ||
        output[1].stick_y != 10) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_read.c"
    executable = temp_dir / "controller_read"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
