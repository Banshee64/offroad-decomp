#!/usr/bin/env python3
"""Check the matched elapsed dispatcher and input-repeat branch boundaries."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
HARNESS = r'''
#include <assert.h>
#include <limits.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044C14.c"
#include "src/c_targets/func_80047030.c"

SceneObject *D_8012C270;
s32 D_8012C368[3], D_8010389C[3], D_80102058;
u32 D_8015E688[2], D_8010223C[2], D_800970B0[2], D_801067B8[2]; /* list sentinels */
s32 D_8012C2D0, D_800969AC;
volatile u32 D_800903BC[2], D_801021FC[2];
static int calls, expectedIndex, action;
static s32 expectedElapsed;
static s32 expectedCount;

void func_80044CE0(SceneObject *list, s32 searchCount, s32 elapsed, s32 index) {
    assert(searchCount == expectedCount && index == expectedIndex && elapsed == expectedElapsed);
    assert((calls == 0 && (void *)list == D_8015E688) || (calls == 2 && (void *)list == D_801067B8));
    /* Later dispatches must retain the pre-callback index and elapsed value. */
    D_8012C368[index] = 999;
    D_8010389C[index] = -777;
    D_80102058 = 1;
    calls++;
}
void func_80044DE0(SceneObject *a, SceneObject *b, s32 searchCount, s32 elapsed) {
    assert(calls++ == 1 && (void *)a == D_8010223C && (void *)b == D_800970B0);
    assert(searchCount == expectedCount && elapsed == expectedElapsed);
}
void func_80047104(void) {
    assert(calls++ == 0 && D_8012C2D0 == expectedElapsed); action = 1;
}
void func_8004719C(void) {
    assert(calls++ == 0 && D_8012C2D0 == expectedElapsed); action = 2;
}

int main(void) {
    s32 cases[][4] = {
        {20, 7, 100, 13}, {7, 20, 100, 87}, {20, 20, 100, 0},
        {7, 120, 100, -13}, {INT_MIN, 1, 100, INT_MAX},
        {INT_MAX, -1, 100, INT_MIN + 100}, {0, 1, INT_MIN, INT_MAX}
    };
    s32 ticks[][2] = {
        {0, 0}, {0, 14}, {0, 15}, {14, 1}, {15, 1}, {-1, 0},
        {INT_MAX, 1}, {INT_MIN, -1}
    };
    SceneObject listHead;
    s32 counts[] = {-1, 1, 8};
    unsigned c, t, count;
    int index, bits, held, expectedAction;
    u32 input, expectedInput;
    D_8012C270 = 0; calls = 0;
    func_80044C14(0, -1);
    assert(calls == 0);
    D_8012C270 = &listHead; listHead.next = 0;
    func_80044C14(8, -1);
    assert(calls == 0);
    listHead.next = &listHead;
    for (count = 0; count < 3; count++) for (index = 0; index < 3; index++)
    for (c = 0; c < sizeof(cases)/sizeof(*cases); c++) {
        D_8012C368[index] = cases[c][0]; D_8010389C[index] = cases[c][1];
        D_80102058 = cases[c][2]; expectedElapsed = cases[c][3];
        expectedIndex = index; calls = 0;
        expectedCount = counts[count];
        func_80044C14(expectedCount, index);
        assert(calls == 3);
    }
    for (t = 0; t < sizeof(ticks)/sizeof(*ticks); t++)
    for (bits = 0; bits < 4; bits++) for (held = 0; held < 2; held++) {
        D_8012C2D0 = ticks[t][0]; D_800969AC = ticks[t][1];
        expectedElapsed = (s32)((u32)ticks[t][0] + (u32)ticks[t][1]);
        input = 0x40000004U | ((u32)bits << 8);
        D_800903BC[0] = input; D_800903BC[1] = 0x12345678;
        D_801021FC[0] = 0x40 | (held ? 0x200 : 0);
        D_801021FC[1] = 0x87654321;
        expectedInput = input;
        if (input & 0x200) {
            expectedAction = 1; expectedInput &= ~0x200U;
        } else if (held && expectedElapsed >= 15) expectedAction = 1;
        else if (!(input & 0x100)) expectedAction = 2;
        else { expectedAction = 0; expectedInput &= ~0x100U; }
        calls = action = 0;
        func_80047030();
        assert(action == expectedAction && calls == (expectedAction != 0));
        assert(D_8012C2D0 == expectedElapsed && D_800903BC[0] == expectedInput);
        assert(D_800903BC[1] == 0x12345678 && D_801021FC[1] == 0x87654321);
        assert(D_801021FC[0] == (u32)(0x40 | (held ? 0x200 : 0)));
    }
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temporary:
    harness = Path(temporary) / "elapsed.c"
    executable = Path(temporary) / "elapsed"
    harness.write_text(resolve_includes(HARNESS))
    subprocess.run(["gcc", "-std=c99", "-O2", "-Wall", "-Werror",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    "-I", str(ROOT), "-I", str(ROOT / "include"), str(harness),
                    "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True, timeout=10)
print("PASS: dispatcher guards, 63 elapsed/count cases, 64 input-repeat cases, UBSan")
