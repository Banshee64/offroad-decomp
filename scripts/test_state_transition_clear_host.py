#!/usr/bin/env python3
"""Host regression test for the state-transition request clear helper."""

import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_800573A4")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

s32 D_80084B24;

int main(void) {
    D_80084B24 = 1;
    func_800573A4();
    return D_80084B24 != 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "state_transition_clear.c"
    executable = temp_dir / "state_transition_clear"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
