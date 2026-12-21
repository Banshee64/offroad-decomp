#!/usr/bin/env python3
"""Exercise matched startup, selection, object-list, and level initialization C."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
STARTUP = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004F148.c"
GfxListSlot D_80105EB0[2];
Framebuffer D_800971A8[2];
volatile s32 D_801001E8, D_80096998, D_800963A8, D_8012C220;
s32 D_800970A8, D_80000300;
volatile s32 D_801067CC, D_8012C518;
OSMesgQueue D_801039A0; /* gVideoQueue */
OSMesg D_800D42B0[32]; /* gVideoMesgs */
OSThread D_8008A018; /* gVideoThread */
/* Thread 4's stack (D_8008A1D0, 0x1000 bytes) is followed by thread 8's
   storage (D_8008B1D0), as in retail. */
static u8 thread_area[0x1000 + 512] __attribute__((used, aligned(16)));
__asm__(".globl D_8008A1D0\n.set D_8008A1D0, thread_area\n"
        ".globl D_8008B1D0\n.set D_8008B1D0, thread_area + 0x1000");
OSMesgQueue D_800CF5F0; /* gPalTimerQueue */
OSMesg D_800971E0[2]; /* gPalTimerMesgs */
OSTimer D_80103A88; /* gPalTimer */
u8 D_8008B500[8];
u8 D_803B5000[0x4B000];
TickCount D_80085AB0;
static int step;
void func_8004FFA4(void) { assert(step++ == 0); }
void func_8004F3E0(s32 mode) {
    int i, j;
    assert(step++ == 1 && mode == 9);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++)
            assert(((u32 *)&D_80105EB0[i])[j] == (j == 3 ? 1U : 0xA5A5A5A5U));
        assert(D_800971A8[i].address == (u32)(uintptr_t)(D_803B5000 + i * 0x25800));
        assert(D_800971A8[i].free == 1);
    }
    assert(D_801001E8 == -1 && D_80096998 == -1 && D_800963A8 == -1);
    assert(D_8012C220 == -1 && D_800970A8 == -1 && D_801067CC == -1 && D_8012C518 == -1);
}
void func_8004D5F0(void) { assert(step++ == 2); }
void func_80061EF0(OSMesgQueue *queue, OSMesg *messages, s32 count) {
    if (step == 3) assert(queue == &D_801039A0 && messages == D_800D42B0 && count == 32);
    else assert(step == 10 && queue == &D_800CF5F0 && messages == D_800971E0 && count == 2);
    step++;
}
void func_800626A0(OSEvent event, OSMesgQueue *queue, OSMesg message) {
    assert(queue == &D_801039A0);
    assert((step == 4 && event == 14 && message == (OSMesg)5) ||
           (step == 5 && event == 4 && message == (OSMesg)1) ||
           (step == 6 && event == 9 && message == (OSMesg)2));
    step++;
}
void func_8005DEA0(OSMesgQueue *queue, OSMesg message, u32 count) {
    assert(step++ == 7 && queue == &D_801039A0 && message == (OSMesg)3 && count == 1);
}
void func_8004F6F4(void *arg) { (void)arg; }
void func_8004F7A4(void *arg) { (void)arg; }
void func_80061F20(OSThread *thread, OSId id, void (*entry)(void *), void *arg, void *stack, OSPri priority) {
    assert(arg == 0);
    if (step == 8) {
        assert(thread == &D_8008A018 && id == 4 && entry == func_8004F6F4);
        assert(stack == (void *)&D_8008B1D0 && priority == 90);
    } else {
        assert(step == 12 && thread == &D_8008B1D0 && id == 8 && entry == func_8004F7A4);
        assert(stack == D_8008B500 && priority == 85);
    }
    step++;
}
void func_800628B0(OSThread *thread) {
    assert((step == 9 && thread == &D_8008A018) || (step == 13 && thread == &D_8008B1D0));
    step++;
}
s32 func_80062810(OSTimer *timer, OSTime initial, OSTime interval, OSMesgQueue *queue, OSMesg message) {
    TickCount product = (TickCount)((__uint128_t)D_80085AB0 * 16666);
    assert(step++ == 11 && timer == &D_80103A88 && initial == 0);
    assert(interval == product / 1000000 && queue == &D_800CF5F0 && message == 0);
    if (D_80085AB0 == 46875000) assert(interval == 781218);
    return 0;
}
int main(void) {
    TickCount clocks[] = {0, 1, 46875000, 1ULL << 60, ~0ULL};
    int region;
    unsigned c;
    assert((uintptr_t)D_803B5000 <= UINT32_MAX);
    for (region = -1; region <= 1; region++) for (c = 0; c < 5; c++) {
        memset(D_80105EB0, 0xA5, sizeof(D_80105EB0));
        memset(D_800971A8, 0xA5, sizeof(D_800971A8));
        D_801001E8 = D_80096998 = D_800963A8 = D_8012C220 = 77;
        D_800970A8 = D_801067CC = D_8012C518 = 77;
        D_80000300 = region; D_80085AB0 = clocks[c]; step = 0;
        func_8004F148();
        assert(step == (region == 0 ? 14 : 10));
    }
    return 0;
}
'''
STATE = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_800419B8.c"
#include "src/c_targets/func_800447C0.c"
#include "src/c_targets/func_80046D80.c"
s32 D_80102210, D_8015E5B4, D_8006EC20, D_80102278;
volatile u32 D_800903BC[2];
ObjTemplateEntry D_8007F9C0[3];
SceneObject *D_8012C334;
SceneObject *D_8012C270;
u32 D_8007F970, D_8007F95C;
s32 D_8008183C, D_80081844, D_80103AF4;
volatile s32 D_800D530C;
s32 D_800D5924, D_80096A40, D_800971DC;
static int calls, expectedIndex;
static u32 *allocation;
void func_8004DB7C(s32 input) { assert(calls++ == input); }
void func_80053AC4(s32 a, s32 b) { assert(calls++ == 2 && a == 1 && b == 3); }
void *func_80044510(u32 *template) {
    assert((uintptr_t)template == (u32)(D_8007F9C0[expectedIndex].base + D_8007F9C0[expectedIndex].offset));
    calls++; return (void *)allocation;
}
AnimState *func_800041AC(SceneObject *object, s32 *script) {
    assert((u32)(uintptr_t)script == 0x12345678);
    calls++; ((volatile u32 *)object)[5] = 0x80; return (AnimState *)(uintptr_t)0xABCDEF;
}
void func_80046E3C(void) { assert(calls++ == 0); }
void func_80053040(signed char volume) {
    assert(calls++ == 1 && volume == 127 && D_800D530C == 0 && D_80103AF4 == 0);
    assert(D_800D5924 == (s32)((float)D_8008183C * 250.0f / 10.0f));
    assert(D_80096A40 == (s32)((float)D_8008183C * 255.0f / 10.0f));
    assert(D_800971DC == (s32)((float)D_80081844 * 255.0f / 10.0f));
}
void func_8005328C(signed char volume) { assert(calls++ == 2 && volume == 127); }
int main(void) {
    int mode, disable, allow, mask, expected, i, success, prepare;
    static u32 object[24], previous[24];
    for (mode = 0; mode < 5; mode++) for (disable = 0; disable < 2; disable++)
    for (allow = 0; allow < 2; allow++) for (mask = 0; mask < 4; mask++) {
        D_80102210 = mode; D_8015E5B4 = disable;
        D_800903BC[0] = mask & 1 ? 4 : 0; D_800903BC[1] = mask & 2 ? 4 : 0;
        D_8006EC20 = 7; D_80102278 = 99; calls = 0;
        expected = mode != 3 || disable ? 0 : mask & 1 ? 1 : allow && (mask & 2) ? 2 : 7;
        assert(func_800419B8(allow) == expected);
        assert(calls == (expected == 1 || expected == 2 ? 3 : 0));
        assert(D_8006EC20 == (calls ? expected : 7));
        assert(D_80102278 == (calls ? 0 : 99));
    }
    for (i = 0; i < 3; i++) {
        D_8007F9C0[i].base = 0x80001000 + i * 16;
        D_8007F9C0[i].offset = 4 + i;
        for (success = 0; success < 2; success++) {
            memset(object, 0xA5, sizeof(object));
            allocation = success ? object : 0; expectedIndex = i; calls = 0;
            D_8012C334 = (SceneObject *)previous;
            assert((u32 *)func_800447C0(i) == allocation && (u32 *)D_8012C334 == allocation && calls == 1);
            assert(object[5] == (success ? 0x10000U : 0xA5A5A5A5U));
        }
    }
    for (prepare = 0; prepare < 2; prepare++) {
        memset(object, 0xA5, sizeof(object)); calls = 0;
        object[5] = prepare ? 4 : 0; object[21] = 0x12345678;
        D_8007F970 = 4; D_8007F95C = 0x20;
        D_8012C270 = (SceneObject *)previous;
        func_80044818(object);
        assert(calls == prepare && object[5] == (prepare ? 0xA0U : 0x20U));
        assert(object[22] == (prepare ? 0xABCDEFU : 0xA5A5A5A5U));
        assert(object[0] == (u32)(uintptr_t)previous && object[3] == object[0]);
        assert((u32 *)D_8012C270 == object);
        for (i = 0; i < 24; i++) if (i != 0 && i != 3 && i != 5 && i != 21 && i != 22)
            assert(object[i] == 0xA5A5A5A5U);
    }
    for (i = -10; i <= 20; i++) for (mask = -10; mask <= 20; mask++) {
        D_8008183C = i; D_80081844 = mask;
        D_800D530C = D_80103AF4 = 77; calls = 0;
        func_80046D80(); assert(calls == 3);
    }
    return 0;
}
'''

with tempfile.TemporaryDirectory() as temporary:
    for name, source in (("runtime_startup", STARTUP), ("selection_object_levels", STATE)):
        harness = Path(temporary) / (name + ".c")
        executable = Path(temporary) / name
        harness.write_text(resolve_includes(source))
        # The object half uses the shared SceneObject over u32 words
        # (32-bit layout), so it is built with -m32. ObjAddActive stores the
        # list head (a SceneObject *) through a u32 word as retail does, so
        # strict aliasing is off, as in the other harnesses.
        subprocess.run(["gcc", *(["-m32"] if name == "selection_object_levels" else []),
                        "-std=c99", "-O2", "-Wall", "-Werror", "-no-pie", "-fno-strict-aliasing",
                        "-I", str(ROOT), "-I", str(ROOT / "include"), str(harness),
                        "-o", str(executable)], check=True)
        subprocess.run([str(executable)], check=True, timeout=10)
        print("PASS:", name)
