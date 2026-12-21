#!/usr/bin/env python3
"""Exercise matching HUD, record-reset, and runtime-object C with boundary stubs."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
PRELUDE = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
static unsigned seed = 0x38129;
static unsigned random32(void) { seed = seed * 1664525u + 1013904223u; return seed; }
'''

HUD_SEPARATE = r'''
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8003A120.c"
'''
HUD = r'''
#include "src/c_targets/func_8003A5E4.c"
#include "src/c_targets/func_8003AE88.c"
#include "src/c_targets/func_80040404.c"
#include "src/c_targets/func_80040438.c"
/* func_8003A120 writes the blit command as a Blit struct; it is built as its
   own translation unit (as in the game) against the word view below. */
void func_8003A120(s32 flags, s32 x, s32 y, s32 width, s32 height);
/* The blit command D_800969F0..D_80096A28 is one 15-word block in the game. */
volatile u32 hud_blit[15];
extern volatile u32 D_800969F8, D_800969FC, D_80096A00, D_80096A04;
extern volatile u32 D_80096A08, D_80096A0C, D_80096A10, D_80096A14;
__asm__(".globl D_800969F0\n.set D_800969F0, hud_blit\n"
        ".globl D_800969F8\n.set D_800969F8, hud_blit+8\n"
        ".globl D_800969FC\n.set D_800969FC, hud_blit+12\n"
        ".globl D_80096A00\n.set D_80096A00, hud_blit+16\n"
        ".globl D_80096A04\n.set D_80096A04, hud_blit+20\n"
        ".globl D_80096A08\n.set D_80096A08, hud_blit+24\n"
        ".globl D_80096A0C\n.set D_80096A0C, hud_blit+28\n"
        ".globl D_80096A10\n.set D_80096A10, hud_blit+32\n"
        ".globl D_80096A14\n.set D_80096A14, hud_blit+36");
char D_80106788[16];
signed char D_8006E824[256];
u32 D_80100130;
s32 D_8010220C;
DrawSprite D_801ACC40[64];
s32 D_800903D8, D_800969AC;
u32 D_800CF618, D_800928E0, D_801BE8B0[6], D_8009714C;
s32 D_8015E5D4;
static u32 x, y, w, h, flags, cursor, texels, palettes, arg;
static int calls, cases, blink, bank, length;
static signed char expected[16];
void func_80015160(DrawBlit *p) {
    assert((volatile void *)p == (volatile void *)&D_800969F0 && hud_blit[0] == (u32)(flags ? flags : 0x2000));
    assert(D_800969F8 == x && D_80096A10 == x);
    assert(D_800969FC == y && D_80096A04 == y);
    assert(D_80096A00 == x + w && D_80096A08 == x + w);
    assert(D_80096A0C == y + h && D_80096A14 == y + h);
    calls++;
}
void func_8003AB20(volatile DrawSprite *d, u32 at_x, u32 at_y, u32 t, u32 p) {
    if (blink) {
        assert((volatile void *)d == (void *)D_801BE8B0 && at_x == x && at_y == y);
        assert(t == D_800928E0 && p == D_800CF618);
        D_800903D8 = -123;
    } else {
        assert(calls < length);
        int glyph = D_8006E824[bank + expected[calls]];
        assert(d == &D_801ACC40[glyph]);
        assert(at_x == cursor && at_y == y && t == texels && p == palettes);
        cursor += 17u + calls;
        D_8010220C = cursor;
        /* Later calls must retain the incoming texture arguments. */
        D_800928E0++; D_800CF618++;
    }
    calls++;
}
s32 func_80040554(SceneModel *a, s32 mode) {
    assert((u32)(uintptr_t)a == arg && mode == D_8015E5D4 && D_8009714C == flags); calls++;
    return 0;
}
static void number(s32 value, int centered) {
    signed char reverse[16];
    int n = value < 0 ? 0 : value;
    length = 0;
    do {
        /* Keep the retail float32 quotient, including its large-value quirks. */
        float product = (float)n * 0.1f;
        float biased = product + 0.01f;
        int q = (int)biased;
        int64_t digit = (int64_t)n - (int64_t)q * 10;
        assert(digit + '0' >= 0 && digit + '0' < 128);
        reverse[length++] = digit + '0';
        n = q;
    } while (n);
    assert(length < 16);
    int total = 0;
    for (int i = 0; i < length; i++) {
        expected[i] = reverse[length - i - 1];
        total += D_801ACC40[D_8006E824[bank + expected[i]]].width;
    }
    memset(D_80106788, 0x5a, sizeof D_80106788);
    D_80100130 = centered ? 4 : 0;
    cursor = x - (centered ? (u32)(total >> 1) : 0);
    calls = 0; blink = 0;
    func_8003A5E4(value, x, y, texels, palettes, bank);
    assert(calls == length && (u32)D_8010220C == cursor);
    assert(!memcmp(D_80106788 + 15 - length, expected, length));
    assert(D_80106788[15] == 0);
    for (int i = 0; i < 15 - length; i++) assert(D_80106788[i] == 0x5a);
    cases++;
}
int main(void) {
    for (int i = 0; i < 256; i++) D_8006E824[i] = i % 64;
    for (int i = 0; i < 64; i++) D_801ACC40[i].width = 1 + i % 15;
    for (int i = 0; i < 4096; i++) {
        x = random32(); y = random32(); w = random32(); h = random32();
        flags = (i & 1) ? random32() : 0; calls = 0;
        func_8003A120(flags, x, y, w, h); assert(calls == 1); cases++;
        bank = (i & 1) * 128; texels = random32(); palettes = random32();
        number((s32)(random32() % 1000000), i & 2);
        s32 value = (s32)random32(), delta = (s32)random32();
        s32 remaining = (u32)value - (u32)delta;
        D_800903D8 = value; D_800969AC = delta;
        D_800928E0 = texels; D_800CF618 = palettes; blink = 1; calls = 0;
        func_8003AE88(x, y);
        assert(calls == (remaining > 0));
        assert(D_800903D8 == (remaining > 0 ? -123 : remaining < -10 ? 20 : remaining));
        cases++;
        arg = random32(); D_8015E5D4 = (s32)random32(); calls = 0;
        flags = 28; func_80040404((SceneModel *)(uintptr_t)arg); flags = 24; func_80040438((SceneModel *)(uintptr_t)arg);
        assert(calls == 2); cases += 2;
    }
    const s32 values[] = {-2147483647-1, -1, 0, 1, 9, 10, 99, 100, 999999,
                         16777215, 16777216, 1000000000, 2147483647};
    for (unsigned i = 0; i < sizeof(values)/sizeof(*values); i++)
        for (int c = 0; c < 2; c++) number(values[i], c);
    for (int i = -11; i <= 1; i++) {
        D_800903D8 = i; D_800969AC = 0; blink = 1; calls = 0;
        func_8003AE88(x, y);
        assert(calls == (i > 0));
        assert(D_800903D8 == (i > 0 ? -123 : i < -10 ? 20 : i)); cases++;
    }
    printf("HUD glyph/draw/timer/wrappers: %d cases passed\n", cases);
}
'''

RESET = r'''
#include "src/c_targets/func_80031290.c"
#include "src/c_targets/func_8003B0AC.c"
s32 D_80101B1C, D_8006DA10;
/* Racer holds pointers: its retail 189-word layout needs the -m32 build. */
Racer D_80103BF0[4];
u32 D_8007F974;
_Static_assert(sizeof(Racer) == 189 * 4, "racer record size");
static u32 *const racer_words = (u32 *)D_80103BF0;
RacerBody *D_80096A50[4]; GameTask *D_80106000;
static u32 objects[4][24], allocated[4][16], context[16], original[4][24];
static u32 expected[4 * 189];
static int calls, cases, stop, grow;
void func_8003B138(void) { assert(0); }
void *func_80043E28(void (*callback)(void), u32 priority) {
    assert(callback == func_8003B138 && priority == 0xc00 && calls < 4);
    if (!calls && stop) D_8006DA10 = 0;
    if (!calls && grow) D_8006DA10 = 4;
    return (void *)allocated[calls++];
}
void func_80044894(SceneObject *object) {
    assert(calls < 4 && object == (SceneObject *)objects[calls]);
    original[calls][2] = 0; original[calls][8] = 0;
    original[calls][5] &= ~D_8007F974;
    assert(!memcmp(original[calls], object, sizeof objects[0]));
    unsigned offsets[] = {0x16c,0x170,0x1d4,0x1d8,0x23c,0x240,0x2a4,0x2a8};
    for (int j = 0; j < 8; j++) expected[calls * 189 + offsets[j]/4] = 0;
    for (int j = 0; j < 4; j++) expected[calls * 189 + (0x178+j*0x68)/4] = UINT32_MAX;
    expected[calls * 189] = 0;
    assert(!memcmp(expected, D_80103BF0, sizeof expected));
    if (!calls && stop) D_80101B1C = 0;
    if (!calls && grow) D_80101B1C = 4;
    D_8007F974 ^= 0x551199aa;
    calls++;
}
int main(void) {
    for (int trial = 0; trial < 4096; trial++) {
        int count = trial % 7 - 2;
        stop = (trial & 8) != 0; grow = !stop && (trial & 16);
        int want = count <= 0 ? 0 : stop ? 1 : grow ? 4 : count;
        for (int i = 0; i < 4; i++) {
            D_80096A50[i] = (RacerBody *)objects[i];
            for (int j = 0; j < 24; j++) original[i][j] = objects[i][j] = random32();
        }
        for (int i = 0; i < 4 * 189; i++) expected[i] = racer_words[i] = random32();
        D_8007F974 = random32(); D_80101B1C = count; calls = 0;
        func_80031290(); assert(calls == want);
        assert(!memcmp(expected, D_80103BF0, sizeof expected)); cases++;
        memset(allocated, 0x5a, sizeof allocated); memset(context, 0x5a, sizeof context);
        D_80106000 = (GameTask *)context; D_8006DA10 = count; calls = 0;
        func_8003B0AC(); assert(calls == want);
        for (int i = 0; i < 4; i++) for (int j = 0; j < 16; j++) {
            u32 want_word = 0x5a5a5a5a;
            if (i < want && j == 5) want_word = i;
            if (i < want && j >= 6 && j <= 12) want_word = 0;
            assert(allocated[i][j] == want_word);
        }
        for (int i = 0; i < 16; i++) assert(context[i] == (i == 9 || i == 12 ? 255u : 0x5a5a5a5a));
        cases++;
    }
    printf("Record reset and HUD allocation: %d cases passed\n", cases);
}
'''

SEARCH = r'''
#include "src/c_targets/func_8003E2C8.c"
s32 D_8006DA10;
s32 D_80102058, D_801001BC[4], D_801001AC[4], D_8010389C[4];
SceneObject *D_8012C270; /* -m32: nodes are u32 words */
static u32 nodes[5][8];
int main(void) {
    int cases = 0;
    assert((uintptr_t)nodes <= UINT32_MAX);
    for (int trial = 0; trial < 8192; trial++) {
        u32 id = random32(), now = random32();
        D_8006DA10 = trial % 7 - 2; D_80102058 = random32();
        int eligible = 0;
        for (int i = 0; i < 4; i++) {
            D_801001BC[i] = random32(); D_801001AC[i] = random32(); D_8010389C[i] = random32();
            u32 elapsed = now - D_8010389C[i];
            if (elapsed & 0x80000000) elapsed += D_80102058;
            elapsed -= D_801001AC[i];
            if (i < D_8006DA10 && (s32)elapsed <= (s32)D_801001BC[i]) eligible = 1;
        }
        if (D_8006DA10 > 0 && (trial & 4)) {
            D_8010389C[0] = now; D_801001AC[0] = 0; D_801001BC[0] = 0; eligible = 1;
        }
        int match = trial % 6;
        for (int i = 0; i < 5; i++) {
            nodes[i][0] = i == 4 ? 0 : (u32)(uintptr_t)nodes[i+1];
            nodes[i][6] = ((id << 16) | 0x8000) ^ (i == match ? 0 : 1);
        }
        D_8012C270 = (trial & 8) ? (SceneObject *)nodes[0] : 0;
        u32 want = eligible && D_8012C270 && match < 5 ? (u32)(uintptr_t)nodes[match] : id;
        assert(func_8003E2C8(id, now) == want); cases++;
    }
    printf("Timed object search: %d cases passed\n", cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="hud-object-batch-") as tmp:
        for name, harness in (("hud", HUD), ("reset", RESET), ("search", SEARCH)):
            source, binary = Path(tmp) / (name + ".c"), Path(tmp) / name
            source.write_text(resolve_includes(PRELUDE + harness))
            separate = []
            if name == "hud":
                separate = [Path(tmp) / "hud_separate.c"]
                separate[0].write_text(resolve_includes(HUD_SEPARATE))
            flags = ["-m32"] if name in ("reset", "search") else []
            subprocess.run(["cc", *flags, "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                            "-no-pie", "-fno-strict-aliasing", "-ffp-contract=off", "-fwrapv",
                            "-Wno-int-to-pointer-cast", "-Wno-pointer-to-int-cast",
                            "-fsanitize=undefined", "-fno-sanitize-recover=all",
                            "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source), *map(str, separate), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
