#!/usr/bin/env python3
"""Host regression test for PIF controller-status request packing."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E994")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_800970E4;
OSPifRam D_80094B00;

int main(void) {
    u8 *bytes = (u8 *)&D_80094B00;
    __OSContRequesFormat *requests = (__OSContRequesFormat *)bytes;
    int index;

    for (index = 0; index < 64; index++) bytes[index] = 0xa5;
    D_800970E4 = 2;
    func_8005E994(0x77);
    if (D_80094B00.pifstatus != 1) return 1;
    for (index = 17; index < 60; index++) {
        if (bytes[index] != 0) return 2;
    }
    for (index = 0; index < 2; index++) {
        if (requests[index].dummy != 0xff || requests[index].txsize != 1 ||
            requests[index].rxsize != 3 || requests[index].cmd != 0x77 ||
            requests[index].typeh != 0xff || requests[index].typel != 0xff ||
            requests[index].status != 0xff || requests[index].dummy1 != 0xff)
            return 3;
    }
    if (bytes[16] != 0xfe) return 4;

    D_800970E4 = 0;
    func_8005E994(0x00);
    if (bytes[0] != 0xfe || D_80094B00.pifstatus != 1) return 5;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_request_pack.c"
    executable = temp_dir / "controller_request_pack"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
