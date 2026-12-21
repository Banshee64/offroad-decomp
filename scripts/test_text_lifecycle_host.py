#!/usr/bin/env python3
"""Exercise the matched text state, list transfer, task setup and callback blocks."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
TEXT = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8002F960.c"
#include "src/c_targets/func_8002F9C8.c"
#include "src/c_targets/func_8002FB10.c"
#include "src/c_targets/func_8002FCD4.c"
s32 D_8006D9A0, D_8006D9A4, D_800D52E0;
u32 D_80100130;
s32 D_801033E0, D_8010220C, D_80096410, D_80096340[8];
u32 D_800907C0, D_80096A2C[8], D_800920B8[8];
FontDesc D_801A9E00[3];
u32 D_80102114, D_8012C228, D_8009617C;
s32 D_80105FA0;
s32 D_8012C48C;
s32 D_80096A90;
TextGlyph *D_801037B8;
float D_8006D9A8;
u8 D_801A9DC0[16];
static SheetDesc descriptors[4];
static int phase, mutate;
u32 func_80040E44(u32 value) {
    assert(phase++ == 0 && value == 0x1234);
    if (mutate) {
        D_8006D9A0 = 2;
        D_801A9E00[1].sheet = &descriptors[3];
    }
    return value;
}
u32 func_80040E4C(u32 value, u32 size) {
    assert(phase++ == 1);
    assert(value == (mutate ? 0x9999 : 0x5678));
    assert(size == (mutate ? 0xAAAA : 0x8765));
    if (mutate) D_8006D9A0 = 4;
    return value;
}
int main(int argc, char **argv) {
    int i, j, supplied, change;
    u32 random = 0xA532F877;
    unsigned char out[13];
    char expected[11];
    (void)argv;
    if (argc > 1) { D_8006D9A0 = 0; func_8002FB10(0); return 1; }
    D_800907C0 = 0xFFFFFFFF;
    D_8006D9A0 = D_8006D9A4 = D_800D52E0 = D_80100130 = 99;
    D_801033E0 = D_8010220C = D_80096410 = 99; D_8006D9A8 = -12;
    func_8002F960();
    assert(D_800907C0 == 0x10800 && D_8006D9A8 == 1.0f);
    assert(!D_8006D9A0 && !D_8006D9A4 && !D_800D52E0 && D_80100130 == 1);
    assert(!D_801033E0 && !D_8010220C && !D_80096410);
    for (i = 0; i < 3; i++) {
        descriptors[i].paletteAddr = 0x1234; descriptors[i].imageMeta = 0x8765;
        descriptors[i].imageAddr = 0x5678;
        D_801A9E00[i].unk04 = i * 100 + 1; D_801A9E00[i].glyphHeight = i * 100 + 2;
        D_801A9E00[i].cellWidth = i * 100 + 3; D_801A9E00[i].lineHeight = i * 100 + 4;
        D_801A9E00[i].glyphs = (TextGlyph *)(uintptr_t)(i * 100 + 5);
    }
    descriptors[3].imageMeta = 0xAAAA; descriptors[3].imageAddr = 0x9999;
    for (supplied = 0; supplied < 2; supplied++) for (change = 0; change < 2; change++) {
        for (i = 0; i < 3; i++) D_801A9E00[i].sheet = &descriptors[i];
        for (i = 0; i < 8; i++) D_80096A2C[i] = D_800920B8[i] = 0xDEADBEEF;
        for (i = 0; i < 8; i++) D_80096340[i] = -1;
        D_8006D9A0 = 1; mutate = change; phase = supplied;
        if (supplied && mutate) D_801A9E00[1].sheet = &descriptors[3];
        if (supplied) func_8002FA7C(1, 0xABCD);
        else func_8002F9C8(1);
        assert(phase == 2);
        assert(D_8006D9A0 == (mutate ? 5 : 2));
        for (i = 0; i < 8; i++) {
            assert(D_80096A2C[i] == (i == ((!supplied && mutate) ? 2 : 1)
                   ? (supplied ? 0xABCDU : 0x1234U) : 0xDEADBEEF));
            assert(D_800920B8[i] == (i == (mutate ? 4 : 1)
                   ? (mutate ? 0x9999U : 0x5678U) : 0xDEADBEEF));
            assert(D_80096340[i] == (i == (mutate ? 4 : 1) ? 1 : -1));
        }
    }
    D_8006D9A0 = 3;
    for (i = 0; i < 3; i++) {
        D_80096340[i] = 2 - i; D_80096A2C[i] = i + 10; D_800920B8[i] = i + 20;
    }
    for (i = 0; i < 3; i++) for (j = 0; j < 2; j++) {
        FontDesc *row = &D_801A9E00[2 - i]; row->glyphs = j ? (TextGlyph *)(uintptr_t)0xFFFFFFFF : 0;
        D_801033E0 = D_8010220C = D_80096410 = 42; D_8006D9A8 = 8;
        func_8002FB10(i);
        assert(D_8006D9A4 == i && D_8012C228 == (u32)i + 10 && D_80102114 == (u32)i + 20);
        assert(D_8009617C == row->unk04 && (u32)D_8012C48C == row->glyphHeight && D_80105FA0 == row->cellWidth);
        assert(D_80096A90 == row->lineHeight && D_801037B8 == row->glyphs && D_80100130 == j);
        assert(D_800907C0 == 0x10800 && D_8006D9A8 == 1);
        assert(!D_801033E0 && !D_8010220C && !D_80096410);
    }
    for (i = -2; i <= 3; i++) {
        D_800907C0 = 0xF234ABCD;
        func_8002FC48(i);
        assert(D_800907C0 == (i == 1 ? 0xF235ABCDU : 0xF234ABCDU));
        func_8002FCC4(i); assert(D_80100130 == i);
    }
    for (i = 0; i < 16; i++) D_801A9DC0[i] = "0123456789ABCDEF"[i];
    for (i = 0; i < 10000; i++) {
        u32 value, expectedFlags, old;
        random = random * 1664525U + 1013904223U; value = random;
        if (i < 4) value = (u32[]){0, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF}[i];
        memset(out, 0xCC, sizeof(out));
        func_8002FCD4((s32)value, (char *)out + 1);
        snprintf(expected, sizeof(expected), "0X%08X", value);
        assert(!memcmp(out + 1, expected, 11) && out[0] == 0xCC && out[12] == 0xCC);
        old = random ^ 0x55AA55AA; D_800907C0 = old;
        expectedFlags = (old & 0x10000) | (value & 0x2C00);
        if (!(expectedFlags & 0x400)) expectedFlags |= 0x800;
        func_8002FC84(value); assert(D_800907C0 == expectedFlags);
    }
    for (i = 0; i < 16; i++) D_801A9DC0[i] = 'a' + i;
    func_8002FCD4(0x12345678, (char *)out);
    assert(!memcmp(out, "0Xbcdefghi", 11));
    return 0;
}
'''

RECORDS = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044EF0.c"
#include "src/c_targets/func_8004FEC4.c"
u32 D_800970B0[24], D_8010223C[24]; /* list sentinels, sized as SceneObjects */
GfxListSlot D_80105EB0[3]; /* five words each: start, unk04, length, free, parity */
Framebuffer D_800971A8[2];
#define SLOT_WORD(i, j) (((u32 *)D_80105EB0)[(i) * 5 + (j)])
volatile s32 D_8012C220;
u8 rspbootTextEnd[1], rspbootTextStart[1];
volatile OffroadDmaRequest *volatile D_800849E0;
OffroadOSTask D_80084A08;
static u32 records[5][24], saved[5][24], commands[3][6], tasks[3][5];
static u32 addr(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
int main(void) {
    int mask, i, j, current, slot, head;
    u32 cursor;
    for (mask = 0; mask < 256; mask++) {
        memset(records, 0x5A, sizeof(records));
        memset(D_800970B0, 0x66, sizeof(D_800970B0));
        memset(D_8010223C, 0x77, sizeof(D_8010223C));
        D_800970B0[1] = addr(records[0]); D_8010223C[1] = addr(records[4]);
        records[4][1] = 0;
        for (i = 0; i < 4; i++) {
            records[i][1] = i == 3 ? 0 : addr(records[i + 1]);
            records[i][2] = 0x1234 | ((mask >> (i * 2) & 1) ? 0x80000000U : 0);
            records[i][4] = 0x5678 | ((mask >> (i * 2 + 1) & 1) ? 0x80000000U : 0);
        }
        memcpy(saved, records, sizeof(saved)); func_80044EF0();
        cursor = D_800970B0[1]; head = 4;
        for (i = 0; i < 4; i++) {
            if ((mask >> (i * 2)) & 3) {
                assert(cursor == addr(records[i])); cursor = records[i][1];
            } else {
                assert(records[i][1] == addr(records[head])); head = i;
            }
            for (j = 0; j < 24; j++) if (j != 1) assert(records[i][j] == saved[i][j]);
        }
        assert(cursor == 0 && D_8010223C[1] == addr(records[head]));
        assert(!memcmp(records[4], saved[4], sizeof(records[4])));
        for (j = 0; j < 24; j++) if (j != 1) {
            assert(D_800970B0[j] == 0x66666666 && D_8010223C[j] == 0x77777777);
        }
    }
    D_800970B0[1] = 0; cursor = D_8010223C[1]; func_80044EF0();
    assert(D_8010223C[1] == cursor);
    D_800971A8[0].address = 0x803B5000; D_800971A8[1].address = 0x803DA800;
    for (current = 0; current < 2; current++) for (slot = 0; slot < 3; slot++) {
        memset(commands, 0xCD, sizeof(commands)); memset(D_80105EB0, 0xAB, sizeof(D_80105EB0));
        D_8012C220 = current; SLOT_WORD(slot, 0) = addr(commands[slot]);
        SLOT_WORD(slot, 2) = 0x1000 + slot;
        memcpy(tasks, D_80105EB0, sizeof(tasks)); func_8004FEC4(slot);
        for (i = 0; i < 3; i++) for (j = 0; j < 6; j++) {
            u32 expected = 0xCDCDCDCD;
            if (i == slot && j < 4) {
                if (!(j & 1)) expected = j == 0 ? 0xBC000406 : 0xBC000806;
                else expected = D_800971A8[current ^ (j == 3)].address - 0x80000000U;
            }
            assert(commands[i][j] == expected);
        }
        assert(!memcmp(tasks, D_80105EB0, sizeof(tasks)));
        assert(D_80084A08.ucodeBootSize == addr(rspbootTextEnd) - addr(rspbootTextStart));
        assert(addr(D_80084A08.dataPtr) == addr(commands[slot]));
        assert(addr(D_80084A08.outputBuffSize) == addr((void *)&D_800849E0));
        assert(D_80084A08.dataSize == (u32)0x1000 + slot); func_8004FF9C();
    }
    return 0;
}
'''

CALLBACK = r'''
#include <assert.h>
#include <setjmp.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048160.c"
/* The three empty functions after it start a new object (index split, 0x80048310). */
#include "src/c_targets/func_80048310.c"
s32 D_8006DA10, D_80103AF4, D_801038A4, D_800969AC;
u32 D_80100130;
u32 D_8012C33C, D_800817EC[7];
char *D_800817D0[7];
static int stage, plays, ticks, draws, ends, expectedIndex, total;
static int terminate, clearFlag;
static jmp_buf finish;
void func_80052B18(void) { assert(stage++ == 0); }
void func_80046E3C(void) { assert(stage++ == 1); }
void func_80054718(s32 n) { assert(n == 1 && stage++ == 0 && (D_8012C33C & 0x400)); }
void func_80043EBC(u32 callback, s32 n) { assert(callback == (u32)func_800481CC && n == 1 && stage++ == 1); }
void func_80043FF0(void) { ends++; if (terminate) longjmp(finish, 1); }
s32 func_80047458(u32 value) {
    assert(value == D_800817EC[expectedIndex] && D_801038A4 == expectedIndex);
    assert(plays++ == 0 && !D_80103AF4);
    return 0;
}
void func_80043FBC(s32 a, s32 b) {
    assert(a == 0 && b == 1 && D_80103AF4 == 1 && stage == 0);
    ticks++; assert(ticks < 100); stage = 1;
}
void func_8002FB10(s32 n) {
    if (n) { assert(stage == 1); stage = 2; D_80100130 = 0x120; }
    else {
        assert(stage == 3 && D_80100130 == (clearFlag ? 4 : 0)); stage = 0;
        total += D_800969AC;
    }
}
void func_8002FDD0(s32 x, s32 y, const char *text) {
    assert(stage == 2 && x == 0x100 && y == 0x15D && text == D_800817D0[expectedIndex]);
    assert(D_80100130 == 0x124); stage = 3; draws++;
    /* Exercise the observed complement-and-mask even if the callee changes flags. */
    if (clearFlag) D_80100130 = 0x80;
}
int main(void) {
    int i, step, mode, busy, clear;
    for (i = 0; i < 7; i++) { D_800817EC[i] = 100 + i; D_800817D0[i] = "ABCDEFG" + i; }
    func_80048160(); assert(stage == 2); stage = 0;
    D_8012C33C = 0x100001; func_80048188(); assert(stage == 2 && D_8012C33C == 0x100401);
    for (mode = 0; mode < 2; mode++) for (busy = 0; busy < 2; busy++)
    for (i = 0; i < 7; i++) for (step = 1; step <= 61; step += 10)
    for (clear = 0; clear < 2; clear++) {
        D_8006DA10 = mode ? 2 : 0; D_80103AF4 = busy ? 7 : 0;
        D_801038A4 = i; expectedIndex = (i + 1) % 7;
        D_800969AC = step; clearFlag = clear;
        stage = plays = ticks = draws = ends = total = 0;
        func_800481CC();
        assert(ends == 1 + mode && !stage);
        if (busy) assert(D_80103AF4 == 1 && !plays && !ticks && D_801038A4 == i);
        else {
            assert(!D_80103AF4 && plays == 1 && draws == ticks);
            assert(ticks == (60 + step - 1) / step && total >= 60);
            assert(D_801038A4 == expectedIndex);
        }
    }
    /* A scheduler termination need not return: no later work may precede it. */
    terminate = 1; ends = plays = ticks = 0; D_8006DA10 = 2;
    if (!setjmp(finish)) func_800481CC();
    assert(ends == 1 && !plays && !ticks);
    func_80048310(); func_80048318(); func_80048320();
    return 0;
}
'''

def main():
    with tempfile.TemporaryDirectory() as temporary:
        for name, source in (("text", TEXT), ("records", RECORDS), ("callback", CALLBACK)):
            harness = Path(temporary) / (name + ".c")
            executable = Path(temporary) / name
            harness.write_text(resolve_includes(source))
            # records: ObjChildrenUnresolve walks the shared SceneObject over
            # u32 words (32-bit layout), so it is built with -m32; callback
            # too, since RadioOpenTask passes TaskSetNext a u32 code address.
            subprocess.run(["gcc", *(["-m32"] if name in ("records", "callback") else []),
                            "-std=c99", "-O2", "-Wall", "-Werror", "-no-pie",
                            "-fsanitize=undefined", "-fno-sanitize-recover=all",
                            "-I", str(ROOT), "-I", str(ROOT / "include"), str(harness),
                            "-o", str(executable)], check=True)
            subprocess.run([str(executable)], check=True, timeout=10)
            if name == "text":
                try:
                    subprocess.run([str(executable), "invalid-index"], check=True, timeout=0.5)
                except subprocess.TimeoutExpired:
                    pass
                else:
                    raise AssertionError("out-of-range selector unexpectedly returned")
            print(f"PASS: {name} behavior and guards, UBSan")


if __name__ == "__main__":
    main()
