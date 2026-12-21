#!/usr/bin/env python3
"""Host regression test for the lower-bounded runtime-parameter update."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8004714C")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

s32 D_80081834;
s32 D_80090428;
s32 D_8012C2D0;
s32 D_8015E5B8;
static int update_calls;
static s32 last_value;

void func_80046ED0(s32 value) {
    update_calls++;
    last_value = value;
}

int main(void) {
    D_80081834 = 12;
    D_80090428 = 40;
    D_8012C2D0 = 7;
    D_8015E5B8 = -1;
    func_8004714C();
    if (update_calls != 1 || last_value != 32 || D_8012C2D0 != 0 ||
        D_8015E5B8 != 32) return 1;

    D_80090428 = 16;
    D_8012C2D0 = 9;
    func_8004714C();
    if (update_calls != 2 || last_value != 12 || D_8012C2D0 != 0 ||
        D_8015E5B8 != 12) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_parameter_decrement.c"
    executable = temp_dir / "runtime_parameter_decrement"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
