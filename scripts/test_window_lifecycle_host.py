#!/usr/bin/env python3
"""Independent boundary checks for matched window marking and lifecycle C."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
WINDOWS = r'''
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048A50.c"
#include "src/c_targets/func_80048B88.c"
#include "src/c_targets/func_80048C14.c"
u8 D_80105DA8[256];
u32 D_800CF60C[4];
s32 D_8012C368[4], D_8010389C[4];
s32 D_801001BC[4], D_801001AC[4];
TrackSection *D_8009713C[4], *D_80103AD8[4];
TrackSection *D_80103AFC;
static TrackSection records[256];
static unsigned next_call, calls;
static int activation;
void func_800493CC(TrackSectionData *payload, u32 id) {
    while ((next_call & 3) != 2) next_call++;
    assert(activation && next_call < 256);
    assert(payload == records[next_call].data && (s32)id == records[next_call].id);
    assert(D_80105DA8[next_call] == next_call);
    D_80105DA8[next_call] |= 1;
    next_call++; calls++;
}
void func_8004C7E4(u32 id, u32 mask) {
    while ((next_call & 3) != 1) next_call++;
    assert(!activation && next_call < 256);
    assert(id == (u32)((records[next_call].id << 16) | 0x8000));
    assert(mask == 0x00ff8000 && D_80105DA8[next_call] == next_call);
    next_call++; calls++;
}
int main(void) {
    int mode, forward, backward, fs, bs, i, hi, lo, slot;
    unsigned cases = 0;
    u8 expected[256];
    assert(sizeof(TrackSection) == 16 && offsetof(TrackSection, backward) == 8);
    assert(offsetof(TrackSection, forward) == 10);
    for (mode = -1; mode <= 2; mode++)
    for (forward = 0; forward <= 4; forward++)
    for (backward = -2; backward <= 4; backward++)
    for (fs = 0; fs <= 5; fs++) for (bs = 0; bs <= 5; bs++) {
        for (i = 0; i < 256; i++) {
            records[i].flags = 0;
            records[i].id = (i * 37) & 255;
            records[i].data = (TrackSectionData *)(0x12340000U + i);
            records[i].forward = 0;
            records[i].backward = 0;
            D_80105DA8[i] = expected[i] = (u8)(i * 13);
        }
        records[128].forward = forward;
        records[128].backward = backward;
        records[128 + fs].flags |= (s32)0x80000000U;
        records[128 - bs].flags |= 1;
        hi = mode == 1 ? forward : 1;
        if (fs < hi) hi = fs;
        lo = mode == 1 ? 1 : backward;
        if (bs < lo) lo = bs;
        for (i = 0; i <= hi; i++) expected[records[128 + i].id] |= 2;
        for (i = 0; i <= lo; i++) expected[records[128 - i].id] |= 2;
        slot = cases % 4;
        for (i = 0; i < 4; i++) {
            D_800CF60C[i] = D_8012C368[i] = D_8010389C[i] = 0xdeadbeef;
            D_801001BC[i] = D_801001AC[i] = -99;
            D_8009713C[i] = D_80103AD8[i] = 0;
        }
        func_80048A50(&records[128], slot, mode);
        assert(memcmp(D_80105DA8, expected, 256) == 0);
        assert(D_800CF60C[slot] == (u32)records[128].id);
        assert(D_801001BC[slot] == hi && D_801001AC[slot] == lo);
        assert(D_8009713C[slot] == &records[128 + hi]);
        assert(D_80103AD8[slot] == &records[128 - lo]);
        assert(D_8012C368[slot] == records[128 + hi].id);
        assert(D_8010389C[slot] == records[128 - lo].id);
        for (i = 0; i < 4; i++) if (i != slot) {
            assert(D_800CF60C[i] == 0xdeadbeef && (u32)D_8012C368[i] == 0xdeadbeef);
            assert((u32)D_8010389C[i] == 0xdeadbeef);
            assert(D_801001BC[i] == -99 && D_801001AC[i] == -99);
            assert(!D_8009713C[i] && !D_80103AD8[i]);
        }
        cases++;
    }
    D_80103AFC = records;
    for (activation = 0; activation <= 1; activation++) {
        for (i = 0; i < 256; i++) D_80105DA8[i] = i;
        next_call = calls = 0;
        if (activation) func_80048C14(); else func_80048B88();
        assert(calls == 64);
        for (i = 0; i < 256; i++) {
            u8 wanted = activation ? ((i & 2) ? 1 : i) : ((i & 3) == 1 ? 0 : i);
            assert(D_80105DA8[i] == wanted);
        }
    }
    printf("window bounds: %u cases; lifecycle: all 256 flag values passed\n", cases);
    return 0;
}
'''

HELPERS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048388.c"
#include "src/c_targets/func_80048768.c"
#include "src/c_targets/func_800489CC.c"
#include "src/c_targets/func_80049568.c"
#include "src/c_targets/func_800495D0.c"
s32 D_8008273C, D_80082740, D_80082744, D_80082748;
Camera *D_80100100;
float D_8012C210[4], D_80106798[1];
u32 D_80096338;
s32 D_8006DA10;
TrackSection *D_80096A48[8]; /* gPlayerSection */
s32 D_80105978[8];
u32 D_801001D8, D_8012C200, D_80090430;
s32 D_80100200[65536]; /* gPropKnockedAngle */
u32 D_80101F90[2048];
static u32 object[24], original[24], view[20], alternate_view[20];
static unsigned step, slot_calls, final_calls;
static int dynamic_limit;
static float projection;
void func_80044300(void) { assert(step++ == 0); }
void func_800489A8(void) { assert(step++ == 1); }
void func_80042BD8(s32 *a, float *b, MtxF34 *c) {
    assert(step++ == 2 && (u8 *)a == (u8 *)view && (u8 *)b == (u8 *)view + 60 && (u8 *)c == (u8 *)view + 12);
    D_80100100 = (Camera *)alternate_view;
}
float func_800421A8(s32 input, float *output) {
    assert(step++ == 3 && (u32)input == alternate_view[1] && (void *)output == (void *)D_8012C210);
    return projection;
}
void func_80049210(u32 *input) {
    assert(step++ == 4 && (u32)(uintptr_t)input == D_80096338 && D_80106798[0] == projection);
}
void func_80048A50(TrackSection *address, s32 index, s32 mode) {
    assert(index == (s32)slot_calls++ && address == D_80096A48[index]);
    assert(mode == D_80105978[index]);
    if (dynamic_limit && index == 0) D_8006DA10 = 3;
}
void func_80048C14(void) { final_calls++; }
s32 func_80045020(s32 axis) {
    assert(step++ == 5 && axis == 0 && final_calls == 1);
    return (s32)0x80001234;
}
void func_80044C14(s32 value, s32 axis) {
    assert(step++ == 6 && (u32)value == 0x80001234 && axis == 0);
}
void func_80045124(s32 axis) { assert(step++ == 7 && axis == 0); }
void *func_80044510(u32 *description) {
    assert(description == view);
    D_801001D8 = 0x80112233;
    D_8012C200 = 0x80223344;
    D_80090430 = 0x80334455;
    return (void *)object;
}
int main(void) {
    int selector, count, j;
    unsigned i, mask, index;
    u32 before;
    s32 extremes[] = {INT32_MIN, INT32_MAX};
    D_8008273C = 0x123; D_80082740 = 0x456;
    D_80082744 = 0x789; D_80082748 = 0xabc;
    for (selector = -100; selector <= 100; selector++) {
        s32 expected = selector == 30 ? 0x123 : selector == 40 ? 0x456 :
                       selector == 31 ? 0x789 : selector == 32 ? 0xabc : 0;
        assert(func_80048388(selector) == expected);
    }
    for (i = 0; i < 2; i++) assert(func_80048388(extremes[i]) == 0);
    for (i = 0; i < 8; i++) { D_80096A48[i] = (TrackSection *)(uintptr_t)(i * 16); D_80105978[i] = i % 3; }
    alternate_view[1] = 0xdeadbeef;
    for (count = -2; count <= 7; count++) for (j = -2; j <= 2; j++) {
        D_8006DA10 = count; D_80100100 = (Camera *)view;
        step = slot_calls = final_calls = 0; projection = j * 1.25f;
        func_80048768();
        assert(step == 8 && final_calls == 1 && slot_calls == (unsigned)(count > 0 ? count : 0));
    }
    dynamic_limit = 1; D_8006DA10 = 1;
    slot_calls = final_calls = 0;
    func_800489CC();
    assert(slot_calls == 3 && final_calls == 1);
    for (mask = 0; mask < 256; mask++) {
        for (i = 0; i < 24; i++) object[i] = original[i] = 0xface0000 + i;
        original[5] = object[5] = (mask << 24) | 0x00abcdef;
        assert(func_80049568((TrackItem *)view) == (SceneObject *)object);
        for (i = 0; i < 24; i++) {
            u32 expected = i == 5 ? (original[i] & 0xdcffffff) :
                           i == 18 ? 0x80223344 : i == 19 ? 0x80334455 :
                           i == 20 ? 0x80112233 : original[i];
            assert(object[i] == expected);
        }
    }
    for (index = 0; index < 65536; index++) {
        before = D_80101F90[index / 32];
        func_800495D0((index << 16) | (index ^ 0x5555), index ^ 0x87654321);
        assert((u32)D_80100200[index] == (index ^ 0x87654321));
        assert(D_80101F90[index / 32] == (before | (1U << (index % 32))));
    }
    for (i = 0; i < 2048; i++) assert(D_80101F90[i] == UINT32_MAX);
    func_800495D0(0x001f0000, 123);
    assert(D_80100200[31] == 123 && D_80101F90[0] == UINT32_MAX);
    puts("selector, reset, dynamic slot bound, object context, all 65536 state indices passed");
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-window-") as temp:
        for name, content in [("windows", WINDOWS), ("helpers", HELPERS)]:
            source = Path(temp) / (name + ".c")
            executable = Path(temp) / name
            source.write_text(resolve_includes(content))
            subprocess.run([
                # -m32: TrackSection holds a pointer, and the window helpers
                # read the 16-byte records as u32 words, as on the N64.
                "cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
        # func_800495D0 keeps retail's unused 8-byte frame array.
        "-Wno-unused-variable",
                "-fno-strict-aliasing", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                "-I", str(ROOT), "-I", str(ROOT / "include"),
                str(source), "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
