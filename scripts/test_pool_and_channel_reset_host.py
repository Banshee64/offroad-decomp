#!/usr/bin/env python3
"""Exercise the recovered pool reset and all twelve channel selections."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
HARNESS = r'''
#include <assert.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044300.c"
#include "src/c_targets/func_80040E84.c"

SceneObject *D_8007F840, *D_8007F848, *D_8007F7A0;
SceneObject **D_8007F850;
u32 D_8007F830, D_80096144;
SceneObject *D_801020B0;
SceneObject *D_8012C270;
/* list sentinels whose head word [1] ObjPoolInit clears */
u32 D_80101F64[2], D_80103ABC[2], D_801067B8[2];
SceneObject *D_800970B4, *D_8015E68C;
float *D_801032F0[16];
u32 D_8010223C[2], D_80095988[2], D_800970C4[2], D_80103AEC;
u32 D_800949B8[16];
float D_8007F8F8, D_8007F8F0, D_8007F82C;
s32 D_8007F824, D_800963E0[12], D_8006EBE0[12];
static s32 command, argument, calls;
s32 func_8004DFE8(u32 value, u32 arg) {
    command = (s32)value; argument = (s32)arg; calls++;
    return 0;
}

int main(void) {
    static SceneObject records[1601];
    SceneObject *head;
    u32 *resets[] = {&D_8007F830, &D_80096144,
        &D_80101F64[1], &D_80103ABC[1], &D_801067B8[1], &D_8010223C[1],
        &D_80095988[1], &D_800970C4[1], &D_80103AEC};
    int groups[12] = {0,1,2,3,0,1,2,3,1,3,2,0};
    int i, channel;
    memset(records, 0xA5, sizeof(records));
    D_8007F840 = records;
    D_8007F850 = &head;
    D_8007F848 = &records[23];
    D_8007F8F8 = -12.75f;
    D_8007F8F0 = 3.5f;
    for (i = 0; i < 9; i++) *resets[i] = 99;
    D_801020B0 = &records[99];
    D_8012C270 = &records[99];
    D_800970B4 = D_8015E68C = &records[99];
    for (i = 0; i < 16; i++) { D_800949B8[i] = 99; D_801032F0[i] = &D_8007F8F0; }
    func_80044300();
    assert(head == records);
    for (i = 0; i < 1600; i++) {
        assert(records[i].next == (i == 1599 ? 0 : &records[i+1]));
        assert(records[i].flags == 0);
        assert(((u8 *)&records[i].listNext)[0] == 0xA5 && records[i].alpha == 0xA5A5A5A5U);
    }
    assert(records[1600].flags == 0xA5A5A5A5U);
    for (i = 0; i < 9; i++) assert(*resets[i] == 0);
    assert(D_801020B0 == 0);
    assert(D_8012C270 == 0);
    assert(D_800970B4 == 0 && D_8015E68C == 0);
    for (i = 0; i < 16; i++) assert(D_800949B8[i] == 0 && D_801032F0[i] == 0);
    assert(D_8007F824 == -12 && D_8007F82C == 3.5f && D_8007F7A0 == D_8007F848);
    for (channel = 0; channel < 12; channel++) {
        for (i = 0; i < 12; i++) {
            D_800963E0[i] = 77;
            D_8006EBE0[i] = 100 + i;
        }
        calls = 0;
        func_80040E84(channel);
        assert(calls == 1 && command == 100 + channel && argument == 0);
        for (i = 0; i < 12; i++)
            assert(D_800963E0[i] == (i == channel ? 1 : groups[i] == groups[channel] ? 0 : 77));
    }
    func_80040FBC();
    assert(command == 15 && argument == 0);
    func_80040FE0();
    assert(command == 14 && argument == 0);
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temporary:
    harness = Path(temporary) / "reset.c"
    executable = Path(temporary) / "reset"
    harness.write_text(resolve_includes(HARNESS))
    subprocess.run(["gcc", "-std=c89", "-Wall", "-Werror", "-I", str(ROOT),
                    "-I", str(ROOT / "include"), str(harness), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print("PASS: 1600-node pool reset, preserved fields, 12 channel groups, command wrappers")
