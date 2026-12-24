#!/usr/bin/env python3
"""Host regression test for controller channel-count configuration."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005EA50")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u8 D_800970E4;
u8 D_80102110;
static int acquire_count;
static int release_count;

void func_800665A4(void) { acquire_count++; }
void func_80066610(void) { release_count++; }

static int check(u8 input, u8 expected) {
    D_800970E4 = 0xff;
    D_80102110 = 0;
    if (func_8005EA50(input) != 0) return 1;
    if (D_800970E4 != expected || D_80102110 != 0xfe) return 2;
    return 0;
}

int main(void) {
    if (check(0, 0) || check(4, 4) || check(5, 4) || check(0xff, 4)) return 1;
    if (acquire_count != 4 || release_count != 4) return 2;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "controller_set_channels.c"
    executable = temp_dir / "controller_set_channels"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
