#!/usr/bin/env python3
"""Host regression test for the osContGetQuery wrapper (local pattern byte)."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SOURCE = function_source("func_8005E4E0")

HARNESS = r"""
#define OFFROAD_HOST_TEST
#include "FUNC_SOURCE"

static OSContStatus input_value[4];
static int calls;
static void *received_input;
static u8 *received_output;
static u8 written_back;

/* __osContGetInitData stores one pattern byte through its first argument. */
void func_8005E8E0(u8 *output, OSContStatus *input) {
    calls++;
    received_output = output;
    received_input = input;
    received_output[0] = 0x5a;
    written_back = received_output[0];
}

int main(void) {
    func_8005E4E0(input_value);
    if (calls != 1 || received_input != input_value) return 1;
    if (received_output == 0) return 2;
    if (written_back != 0x5a) return 3;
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
