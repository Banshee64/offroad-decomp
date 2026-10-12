#!/usr/bin/env python3
"""Host regression test for allocation-header finalization."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005C3A0.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

int main(void) {
    int base_storage;
    int end_storage;
    OffroadAllocation allocation;

    allocation.base = &base_storage;
    allocation.cursor = 0;
    allocation.end = 0;
    allocation.flags = 0xffffffffU;
    func_8005C3A0(&allocation, 99, &end_storage);

    if (allocation.base != &base_storage) return 1;
    if (allocation.cursor != &base_storage) return 2;
    if (allocation.end != &end_storage) return 3;
    if (allocation.flags != 0) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "allocation_finalizer.c"
    executable = temp_dir / "allocation_finalizer"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
