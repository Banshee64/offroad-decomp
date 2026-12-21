#!/usr/bin/env python3
"""Host regression test for mode-aware six-entry dispatch."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_80047410")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static u32 table[6] = {11, 12, 13, 14, 15, 16};
u32 *D_8008182C = table;
s32 D_800D5924;
static int calls;
static u32 received_id;
static u8 received_mode;

s32 func_80047A08(u32 id, u8 mode) {
    calls++;
    received_id = id;
    received_mode = mode;
    return 0;
}

int main(void) {
    D_800D5924 = 3;
    func_80047410(4);
    if (calls != 1 || received_id != 15 || received_mode != 3) return 1;

    D_800D5924 = 9;
    func_80047410(10);
    if (calls != 2 || received_id != 15 || received_mode != 9) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_mode_dispatch.c"
    executable = temp_dir / "runtime_mode_dispatch"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
