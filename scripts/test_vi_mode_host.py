#!/usr/bin/env python3
"""Host regression test for the VI mode registration wrapper."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005DF00.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static OffroadViManager manager;
OffroadViManager *D_80085E14 = &manager;
static int disable_calls;
static int restore_calls;
static u32 restored_mask;

u32 func_80061D00(void) {
    disable_calls++;
    return 0x1234abcdU;
}

void func_80061D20(u32 mask) {
    restore_calls++;
    restored_mask = mask;
}

int main(void) {
    OffroadViModeCommon mode;

    mode.reserved = 0;
    mode.control = 0x00c0ffeeU;
    manager.state = 0;
    manager.mode = 0;
    manager.control = 0;
    func_8005DF00(&mode);
    if (disable_calls != 1 || restore_calls != 1) return 1;
    if (restored_mask != 0x1234abcdU) return 2;
    if (manager.mode != &mode) return 3;
    if (manager.state != 1) return 4;
    if (manager.control != mode.control) return 5;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "vi_mode.c"
    executable = temp_dir / "vi_mode"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
