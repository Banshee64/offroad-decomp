#!/usr/bin/env python3
"""Host regression test for six-entry runtime dispatch selection."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_800473C4")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static u32 table[6] = {11, 12, 13, 14, 15, 16};
u32 *D_8008182C = table;
s32 D_801038A4;
static int calls;
static u32 received;

s32 func_80047458(u32 id) {
    calls++;
    received = id;
    return 0;
}

int main(void) {
    func_800473C4(2);
    if (calls != 1 || D_801038A4 != 2 || received != 13) return 1;

    func_800473C4(8);
    if (calls != 2 || D_801038A4 != 2 || received != 13) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_dispatch.c"
    executable = temp_dir / "runtime_dispatch"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
