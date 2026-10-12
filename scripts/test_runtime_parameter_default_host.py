#!/usr/bin/env python3
"""Host regression test for the runtime-parameter default initializer."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_80046EB0.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static int calls;
static s32 received;

void func_80046ED0(s32 value) {
    calls++;
    received = value;
}

int main(void) {
    func_80046EB0();
    return calls != 1 || received != 0x20;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_parameter_default.c"
    executable = temp_dir / "runtime_parameter_default"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
