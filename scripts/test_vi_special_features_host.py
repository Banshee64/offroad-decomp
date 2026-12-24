#!/usr/bin/env python3
"""Host regression test for VI control feature updates."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005DF50")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static __OSViContext context;
static OSViMode mode;
__OSViContext *D_80085E14 = &context;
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
    mode.comRegs.ctrl = 0x300;
    context.modep = &mode;
    context.state = 0x20;
    context.control = 0x318;
    func_8005DF50(0x02 | 0x04 | 0x20 | 0x40);
    if (context.control != 0x10004U) return 1;
    if (context.state != 0x28) return 2;
    if (disable_calls != 1 || restore_calls != 1 ||
        restored_mask != 0x2468ace0U) return 3;

    context.control = 0x1031c;
    context.state = 0;
    func_8005DF50(0x01 | 0x08 | 0x10 | 0x80);
    if (context.control != 0x318) return 4;
    if (context.state != 0x08) return 5;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "vi_special_features.c"
    executable = temp_dir / "vi_special_features"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
