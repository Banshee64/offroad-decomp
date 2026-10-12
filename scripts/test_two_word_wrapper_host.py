#!/usr/bin/env python3
"""Host regression test for the two-word output wrapper."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/c_targets/func_8005E4E0.c"

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static int input_value;
static int calls;
static void *received_input;
static u32 *received_output;

void func_8005E8E0(void *output, void *input) {
    calls++;
    received_output = output;
    received_input = input;
    received_output[0] = 0x12345678U;
    received_output[1] = 0x9abcdef0U;
}

int main(void) {
    func_8005E4E0(&input_value);
    if (calls != 1 || received_input != &input_value) return 1;
    if (received_output == 0) return 2;
    if (received_output[0] != 0x12345678U ||
        received_output[1] != 0x9abcdef0U) return 3;
    return 0;
}
"""

with tempfile.TemporaryDirectory() as temp:
    temp_dir = Path(temp)
    harness = temp_dir / "two_word_wrapper.c"
    executable = temp_dir / "two_word_wrapper"
    harness.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
    subprocess.run(
        ["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT / "include"),
         str(harness), "-o", str(executable)],
        check=True,
    )
    subprocess.run([str(executable)], check=True)
