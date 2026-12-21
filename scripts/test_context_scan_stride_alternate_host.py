#!/usr/bin/env python3
"""Host regression test for the alternate context scan-stride wrapper."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_80040498")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

u32 D_8009714C;
static SceneModel *received_context;

s32 func_800404C4(SceneModel *model) {
    received_context = model;
    return 7;
}

int main(void) {
    SceneModel context;
    s32 found;
    D_8009714C = 0;
    received_context = 0;
    found = func_80040498(&context);
    return D_8009714C != 0x18 || received_context != &context || found != 7;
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
