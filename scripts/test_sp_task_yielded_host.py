#!/usr/bin/env python3
"""Host regression test for SP task yield-status handling."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005DAE0")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static u32 status_value;

u32 func_80066120(void) {
    return status_value;
}

int main(void) {
    OSTask task;

    task.t.flags = 0x00000002U;
    status_value = 0x00000180U;
    if (func_8005DAE0(&task) != 1) return 1;
    if (task.t.flags != 0x00000001U) return 2;

    task.t.flags = 0x00000006U;
    status_value = 0x00000000U;
    if (func_8005DAE0(&task) != 0) return 3;
    if (task.t.flags != 0x00000006U) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "sp_task_yielded.c"
    executable = temp_dir / "sp_task_yielded"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
