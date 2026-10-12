#!/usr/bin/env python3
"""Host regression test for the scalar square-root leaf."""

import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#define OFFROAD_HOST_TEST
#include <math.h>
#include "src/c_targets/func_8005D190.c"

int main(void) {
    static const float values[] = {0.0f, 1.0f, 2.0f, 4.0f, 144.0f, 65536.0f};
    unsigned i;
    for (i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        float actual = func_8005D190(values[i]);
        float expected = (float)sqrt((double)values[i]);
        float error = actual - expected;
        if (error < 0.0f) error = -error;
        if (error > 0.00001f) return (int)i + 1;
    }
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "sqrtf.c"
    binary = Path(temp) / "sqrtf"
    source.write_text(HARNESS)
    subprocess.run(["gcc", "-std=c89", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT), "-I", str(ROOT / "include"),
                    str(source), "-lm", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: scalar square-root values")
