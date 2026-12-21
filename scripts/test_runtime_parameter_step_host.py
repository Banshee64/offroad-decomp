#!/usr/bin/env python3
"""Host regression test for the bounded runtime-parameter update."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_80047104")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

s32 D_80090428;
s32 D_8012C2D0;
s32 D_8015E5B8;
static int update_calls;

void func_80046ED0(s32 value) {
    update_calls++;
    D_80090428 = value;
}

int main(void) {
    D_80090428 = 20;
    D_8012C2D0 = 7;
    D_8015E5B8 = -1;
    func_80047104();
    if (update_calls != 1 || D_8012C2D0 != 0 || D_8015E5B8 != 28 ||
        D_80090428 != 28) return 1;

    D_80090428 = 250;
    D_8012C2D0 = 9;
    func_80047104();
    if (update_calls != 2 || D_8012C2D0 != 0 || D_8015E5B8 != 255 ||
        D_80090428 != 255) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_parameter_step.c"
    executable = temp_dir / "runtime_parameter_step"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
