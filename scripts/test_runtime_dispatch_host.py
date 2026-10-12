#!/usr/bin/env python3
"""Host regression test for six-entry runtime dispatch selection."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_800473C4.c"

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
s32 D_801038A4;
static int calls;
static void *received;

void func_80047458(void *handler) {
    calls++;
    received = handler;
}

int main(void) {
    func_800473C4(2);
    if (calls != 1 || D_801038A4 != 2 || received != &handler_c) return 1;

    func_800473C4(8);
    if (calls != 2 || D_801038A4 != 2 || received != &handler_c) return 2;

    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "runtime_dispatch.c"
    executable = temp_dir / "runtime_dispatch"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
