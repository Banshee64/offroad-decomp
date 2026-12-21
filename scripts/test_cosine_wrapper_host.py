#!/usr/bin/env python3
"""Host regression test for the phase-shifted cosine lookup wrapper."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8004212C")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static u32 received_angle;

float func_80042150(s32 angle) {
    received_angle = (u32)angle;
    return 12.5f;
}

static int check(u32 input, u32 expected) {
    received_angle = 0;
    if (func_8004212C(input) != 12.5f) return 1;
    return received_angle != expected;
}

int main(void) {
    if (check(0, 0x40000000U)) return 1;
    if (check(0x40000000U, 0x80000000U)) return 2;
    if (check(0xC0000000U, 0)) return 3;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "cosine_wrapper.c"
    executable = temp_dir / "cosine_wrapper"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
