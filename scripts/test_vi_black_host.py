#!/usr/bin/env python3
"""Check osViBlack flag preservation and interrupt-protected context selection."""

import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <assert.h>
#include "src/c_targets/func_8005E400.c"

static __OSViContext old_context, next_context;
__OSViContext *D_80085E14;
static u16 expected;
static u32 saved_mask;
static int phase;

u32 func_80061D00(void) {
    assert(phase == 0);
    phase = 1;
    D_80085E14 = &next_context;
    return saved_mask;
}

void func_80061D20(u32 mask) {
    assert(phase == 1);
    assert(mask == saved_mask);
    assert(next_context.state == expected);
    phase = 2;
}

int main(void) {
    unsigned state, active;
    for (state = 0; state <= 0xffffU; state++) {
        for (active = 0; active < 3; active++) {
            u8 input = active == 2 ? 255 : active;
            old_context.state = 0xa55a;
            next_context.state = (u16)state;
            D_80085E14 = &old_context;
            saved_mask = state ^ 0xa5a50000U;
            expected = (u16)((state & 0xffdfU) | (input ? 0x20U : 0));
            phase = 0;
            func_8005E400(input);
            assert(phase == 2);
            assert(old_context.state == 0xa55a);
        }
    }
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "vi_black.c"
    binary = Path(temp) / "vi_black"
    source.write_text(resolve_includes(HARNESS))
    subprocess.run(["gcc", "-std=c89", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT), "-I", str(ROOT / "include"),
                    str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: 196608 VI state/active combinations and interrupt ordering")
