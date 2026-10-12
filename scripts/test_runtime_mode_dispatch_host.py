#!/usr/bin/env python3
"""Host regression test for mode-aware six-entry dispatch."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_80047410.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static int handler_a;
static int handler_b;
static int handler_c;
static int handler_d;
static int handler_e;
static int handler_f;
static void *table[6] = {
    &handler_a, &handler_b, &handler_c,
    &handler_d, &handler_e, &handler_f
};
void **D_8008182C = table;
u8 D_800D5927;
static int calls;
static void *received_handler;
static u8 received_mode;

void func_80047A08(void *handler, u8 mode) {
    calls++;
    received_handler = handler;
    received_mode = mode;
}

int main(void) {
    D_800D5927 = 3;
    func_80047410(4);
    if (calls != 1 || received_handler != &handler_e || received_mode != 3) return 1;

    D_800D5927 = 9;
    func_80047410(10);
    if (calls != 2 || received_handler != &handler_e || received_mode != 9) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_mode_dispatch.c"
    executable = temp_dir / "runtime_mode_dispatch"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
