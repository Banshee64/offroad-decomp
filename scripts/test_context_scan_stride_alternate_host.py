#!/usr/bin/env python3
"""Host regression test for the alternate context scan-stride wrapper."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_80040498.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

s32 D_8009714C;
static void *received_context;

void func_800404C4(void *context) {
    received_context = context;
}

int main(void) {
    int context;
    D_8009714C = 0;
    received_context = 0;
    func_80040498(&context);
    return D_8009714C != 0x18 || received_context != &context;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "context_scan_stride_alternate.c"
    executable = temp_dir / "context_scan_stride_alternate"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
