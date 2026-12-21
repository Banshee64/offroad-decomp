#!/usr/bin/env python3
"""Test recovered initialization and allocation without running the ROM."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
STATE = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80030E50.c"
#include "src/c_targets/func_80044450.c"
s32 D_80102210;
u32 D_8006EBD4, D_8006EBDC;
volatile s32 D_8015E5B0;
u32 D_8006EBD0, D_8006EBD8;
s32 D_80096994, D_80101B28, D_80095998, D_800903F4;
s32 D_8015E5D0, D_800D541C, D_800969A0, D_80094970;
s32 D_80097128, D_8009616C, D_80096168[2], D_80105D84;
s32 D_801067D0, D_80096178, D_80097184, D_80105FF8;
s32 D_8012C594, D_80100124, D_8009577C, D_80094A60, D_80092940;
float D_80101B24;
u32 *D_80092950, *D_800D426C;
SceneObject *D_8012C334;
SceneObject *D_8007F834;
u32 D_8007F9BC;
static int calls, sample;
void func_80030FD0(void) {
    assert(calls++ == 0);
    assert(D_80102210 == 6 && D_8006EBD4 == 0 && D_8006EBDC == 0);
}
void func_8002F960(void) { assert(calls++ == 1 && D_8015E5B0 == 1); }
void func_8002F9C8(s32 arg) {
    assert((calls == 2 && arg == 0) || (calls == 3 && arg == 2)); calls++;
}
void func_8002FB10(s32 arg) { assert(calls++ == 4 && arg == 0); }
s32 func_80048388(s32 arg) {
    assert((calls == 5 && arg == 30) || (calls == 6 && arg == 40));
    calls++; return arg == 30 ? sample : 17;
}
void func_80046700(u32 arg) { assert(calls++ == 7 && arg == 0); }
int main(void) {
    s32 *zero[] = {&D_80096994, &D_80101B28, &D_80095998, &D_800903F4,
        &D_8015E5D0, &D_800D541C, &D_800969A0, &D_80094970, &D_80097128,
        &D_80105D84, &D_801067D0, &D_80096178, &D_80105FF8, &D_8012C594};
    s32 *minus[] = {&D_8009616C, &D_80096168[0], &D_80097184, &D_8009577C};
    static u32 objects[2][24];
    u32 template[2] = {0x12345678, 0x87654321};
    int cleared[] = {0,3,1,2,4,6,7,10,11,15,16,17,22,12,13,14};
    u32 expected[24];
    unsigned i;
    for (sample = -3; sample < 31; sample++) {
        calls = 0;
        for (i = 0; i < sizeof(zero)/sizeof(*zero); i++) *zero[i] = 99;
        for (i = 0; i < sizeof(minus)/sizeof(*minus); i++) *minus[i] = 99;
        D_8006EBD0 = 42; D_8006EBD8 = -7;
        func_80030E50();
        assert(calls == 8 && D_8006EBD4 == 42 && (s32)D_8006EBDC == -7);
        assert(D_80100124 == 6 && D_80092940 == 900 && D_80094A60 == 17);
        assert(D_80101B24 == (float)sample * 0.1f);
        for (i = 0; i < sizeof(zero)/sizeof(*zero); i++) assert(*zero[i] == 0);
        for (i = 0; i < sizeof(minus)/sizeof(*minus); i++) assert(*minus[i] == -1);
    }
    /* Non-PIE storage must fit the ROM's 32-bit pointer fields. */
    assert((uintptr_t)objects[1] <= UINT32_MAX);
    memset(objects, 0xA5, sizeof(objects));
    memset(expected, 0xA5, sizeof(expected));
    objects[0][0] = (u32)(uintptr_t)objects[1];
    for (i = 0; i < sizeof(cleared)/sizeof(*cleared); i++) expected[cleared[i]] = 0;
    expected[5] = template[0]; expected[21] = template[1]; expected[23] = 255;
    D_8007F834 = (SceneObject *)objects[0]; D_8007F9BC = 9;
    assert(func_80044460(template) == objects[0]);
    assert((u32 *)D_8007F834 == objects[1] && D_8007F9BC == 9);
    assert(D_80092950 == objects[0] && (u32 *)D_8012C334 == objects[0]);
    assert(D_800D426C == template && memcmp(objects[0], expected, sizeof(expected)) == 0);
    for (i = 0; i < 24; i++) assert(objects[1][i] == 0xA5A5A5A5U);
    D_8007F834 = 0;
    assert(func_80044460(0) == 0 && D_8007F9BC == 10);
    assert(D_80092950 == objects[0] && (u32 *)D_8012C334 == objects[0] && D_800D426C == template);
    D_8007F9BC = UINT32_MAX;
    assert(func_80044460(0) == 0 && D_8007F9BC == 0);
    return 0;
}
'''
STARTUP = r'''
#include <assert.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80041030.c"
volatile s32 D_801001CC;
u8 D_8006D710[1];
s32 D_8006DA10;
void (*D_8006EC14)(void), (*D_8012C350)(void);
static int calls, ticks;
#define STUB(name, index) void name(void) { assert(calls++ == index); }
STUB(func_8004F148, 0)
void func_80041918(void) {}
void func_80032630(void) {}
void func_8004FBC0(void (*callback)(void)) {
    assert(calls++ == 1 && callback == func_80041918); D_801001CC = ticks;
}
void func_8004DFD0(AssetEntry *data, u32 command) {
    assert(calls++ == 2 && (void *)data == (void *)D_8006D710 && command == 41 && D_801001CC == 0);
}
STUB(func_80041004, 3)
STUB(func_80010FB0, 4)
STUB(func_80043C50, 5)
STUB(func_80048350, 6)
STUB(func_80045940, 7)
STUB(func_80046D80, 8)
STUB(func_80046EB0, 9)
STUB(func_80030E50, 10)
void func_80044450(void) { assert(calls++ == 11 && D_8006DA10 == 1); }
STUB(func_800078D4, 12)
s32 func_8004D700(void) { assert(calls++ == 13); return 0; }
void *func_80043E28(void (*callback)(void), u32 flags) {
    assert(calls++ == 14 && callback == func_80032630 && flags == 0xD000);
    return 0;
}
void func_80041118(void) { assert(calls++ == 15 && D_8012C350 == D_8006EC14); }
int main(void) {
    for (ticks = 5; ticks < 8; ticks++) {
        calls = 0; D_8006DA10 = 0; D_8012C350 = 0; D_8006EC14 = func_80041918;
        func_80041030(); assert(calls == 16);
    }
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temporary:
    for name, source in (("state_allocator", STATE), ("startup", STARTUP)):
        harness = Path(temporary) / (name + ".c")
        executable = Path(temporary) / name
        harness.write_text(resolve_includes(source))
        subprocess.run(["gcc", "-std=c99", "-O2", "-Wall", "-Werror", "-no-pie",
                        "-I", str(ROOT), "-I", str(ROOT / "include"), str(harness),
                        "-o", str(executable)], check=True)
        subprocess.run([str(executable)], check=True, timeout=10)
        print("PASS:", name)
