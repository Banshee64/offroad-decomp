#!/usr/bin/env python3
"""Host regression test for the queued VI framebuffer wrapper."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E0C0")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static __OSViContext manager;
__OSViContext *D_80085E14 = &manager;
static int disable_calls;
static int restore_calls;
static u32 restored_mask;

u32 func_80061D00(void) {
    disable_calls++;
    return 0x2468ace0U;
}

void func_80061D20(u32 mask) {
    restore_calls++;
    restored_mask = mask;
}

int main(void) {
    int framebuffer;

    manager.state = 0x8201;
    manager.framep = 0;
    func_8005E0C0(&framebuffer);
    if (disable_calls != 1 || restore_calls != 1) return 1;
    if (restored_mask != 0x2468ace0U) return 2;
    if (manager.framep != &framebuffer) return 3;
    if (manager.state != 0x8211) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "vi_swap_buffer.c"
    executable = temp_dir / "vi_swap_buffer"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
