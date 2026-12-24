#!/usr/bin/env python3
"""Exercise the recovered __osViSwapContext state and register protocol."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ABI_CHECK = r'''
#include <stddef.h>
#include "src/c_targets/func_8005E110.c"
_Static_assert(sizeof(OSViFieldRegs) == 0x14, "VI field size");
_Static_assert(offsetof(OSViMode, comRegs.xScale) == 0x20, "VI x scale");
_Static_assert(offsetof(OSViMode, fldRegs) == 0x28, "VI fields");
_Static_assert(sizeof(OSViMode) == 0x50, "VI mode size");
_Static_assert(sizeof(__OSViContext) == 0x30, "VI context size");
_Static_assert(offsetof(__OSViContext, x) == 0x18, "VI x state");
_Static_assert(offsetof(__OSViContext, y) == 0x24, "VI y state");
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8005E110.c"

__OSViContext *D_80085E10;
__OSViContext *D_80085E14;
volatile u32 test_vi_current, test_vi_origin, test_vi_width, test_vi_burst;
volatile u32 test_vi_v_sync, test_vi_h_sync, test_vi_leap, test_vi_h_start;
volatile u32 test_vi_v_start, test_vi_v_burst, test_vi_intr, test_vi_x_scale;
volatile u32 test_vi_y_scale, test_vi_control;
static int translate_calls;

u32 func_80062D10(void *address) {
    ++translate_calls;
    return (u32)(uintptr_t)address & 0x1fffffff;
}

static OSViMode mode;
static __OSViContext pending, previous;

static void prepare(void) {
    memset(&mode, 0, sizeof(mode));
    memset(&pending, 0, sizeof(pending));
    memset(&previous, 0, sizeof(previous));
    mode.comRegs.ctrl = 0x102;
    mode.comRegs.width = 320;
    mode.comRegs.burst = 0x03040000;
    mode.comRegs.vSync = 525;
    mode.comRegs.hSync = 0x0c150c15;
    mode.comRegs.leap = 0x0c150c15;
    mode.comRegs.hStart = 0x006c02ec;
    mode.comRegs.xScale = 0x00000400;
    mode.fldRegs[0].origin = 0x100;
    mode.fldRegs[0].yScale = 0x00000400;
    mode.fldRegs[0].vStart = 0x002501ff;
    mode.fldRegs[0].vBurst = 0x000e0204;
    mode.fldRegs[0].vIntr = 2;
    mode.fldRegs[1].origin = 0x200;
    mode.fldRegs[1].yScale = 0x00000800;
    mode.fldRegs[1].vStart = 0x002701ff;
    mode.fldRegs[1].vBurst = 0x000f0204;
    mode.fldRegs[1].vIntr = 3;
    pending.framep = (void *)(uintptr_t)0x80001000;
    pending.modep = &mode;
    pending.control = 0x321;
    pending.x.scale = 0x111;
    pending.y.factor = 1.5f;
    pending.y.scale = 0x222;
    D_80085E10 = &previous;
    D_80085E14 = &pending;
    test_vi_current = 1;
    translate_calls = 0;
}

static void test_default_field_one(void) {
    prepare();
    func_8005E110();
    assert(translate_calls == 1);
    assert(test_vi_origin == 0x1200 && test_vi_width == 320);
    assert(test_vi_burst == mode.comRegs.burst && test_vi_v_sync == mode.comRegs.vSync);
    assert(test_vi_h_sync == mode.comRegs.hSync && test_vi_leap == mode.comRegs.leap);
    assert(test_vi_h_start == mode.comRegs.hStart);
    assert(test_vi_v_start == mode.fldRegs[1].vStart);
    assert(test_vi_v_burst == mode.fldRegs[1].vBurst && test_vi_intr == mode.fldRegs[1].vIntr);
    assert(test_vi_x_scale == mode.comRegs.xScale && test_vi_y_scale == mode.fldRegs[1].yScale);
    assert(test_vi_control == pending.control);
    assert(D_80085E10 == &pending && D_80085E14 == &previous);
    assert(memcmp(&previous, &pending, sizeof(pending)) == 0);
}

static void test_state_overrides(void) {
    prepare();
    test_vi_current = 0;
    pending.state = 2 | 4 | 0x20 | 0x40 | 0x80;
    pending.x.scale = 0x123;
    pending.y.offset = 0x12;
    mode.comRegs.xScale = 0xabcd0456;
    mode.fldRegs[0].yScale = 0x12340100;
    func_8005E110();
    assert(translate_calls == 3);
    assert(test_vi_origin == 0x1000 && test_vi_h_start == 0);
    assert(test_vi_x_scale == 0xabcd0123);
    assert(test_vi_y_scale == 0x00120000);
    assert(test_vi_v_start == mode.fldRegs[0].vStart);
    assert(D_80085E10 == &pending && D_80085E14 == &previous);
    assert(memcmp(&previous, &pending, sizeof(pending)) == 0);
}

int main(void) {
    test_default_field_one();
    test_state_overrides();
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-vi-swap-") as directory:
        directory = Path(directory)
        abi = directory / "abi.c"
        source = directory / "test.c"
        binary = directory / "test"
        abi.write_text(resolve_includes(ABI_CHECK))
        subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                        "-fsyntax-only", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(abi)], check=True)
        source.write_text(resolve_includes(HARNESS))
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), "-Wno-pointer-to-int-cast",
                            "-Wno-int-to-pointer-cast", str(source), "-o", str(binary)],
                           check=True)
            subprocess.run([str(binary)], check=True)
    print("VI context swap: MIPS ABI plus O0/O2 UBSan state/register cases passed")


if __name__ == "__main__":
    main()
