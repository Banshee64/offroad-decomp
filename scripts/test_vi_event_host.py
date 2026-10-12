#!/usr/bin/env python3
"""Host regression test for the VI retrace-event registration wrapper."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005DEA0.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static OffroadViManager manager;
OffroadViManager *D_80085E14 = &manager;
static int disable_calls;
static int restore_calls;
static u32 restored_mask;

u32 func_80061D00(void) {
    disable_calls++;
    return 0xa5a5a5a5U;
}

void func_80061D20(u32 mask) {
    restore_calls++;
    restored_mask = mask;
}

int main(void) {
    int queue;
    int message;

    manager.retrace_count = 0;
    manager.retrace_queue = 0;
    manager.retrace_message = 0;
    func_8005DEA0(&queue, &message, 37);
    if (disable_calls != 1 || restore_calls != 1) return 1;
    if (restored_mask != 0xa5a5a5a5U) return 2;
    if (manager.retrace_queue != &queue || manager.retrace_message != &message) return 3;
    if (manager.retrace_count != 37) return 4;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "vi_event.c"
    executable = temp_dir / "vi_event"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
