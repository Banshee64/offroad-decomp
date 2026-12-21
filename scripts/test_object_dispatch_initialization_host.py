#!/usr/bin/env python3
"""Check object activation dispatch, state reset, and scheduler wrappers."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import resolve_includes  # functions merged into modules
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
@SOURCES@
s32 D_800D52D0;
u32 D_8009636C;
RewardTask *D_80101F84[2];
signed char D_800959A0[2];
u32 D_800928E0; /* gHudPaletteBase: an address word */
u8 *D_8015E640[4];
u32 D_80102228[8], D_800806E8[8];
s32 D_8012C594;
PickupEvent *D_801001A8;
u32 D_800970C4[8], D_80095988[8], D_8015E688[8], D_801067B8[8], D_800970B0[8], D_8007F994;
GameTask *D_80106000; s32 D_80101B28;
RacerBody *D_80105F18[4]; /* -m32: retail record layouts */
s32 D_8010227C[4], D_801067C4[4];
u32 D_8007F974;
s32 D_800D52D8[4];
u8 D_80094960;
DrawBlit *D_800827E0;
static u8 arena[1024];
static u32 contexts[8], objects[4][24], render_state[12];
static u32 seen_a, seen_b, seen_mask, *seen_head;
static s32 seen_axis;
static unsigned calls;
void func_80045A90(void) {}
void func_80043EBC(u32 entry, s32 flag) {
    assert(((u32 *)D_80106000)[5] == 0); seen_a = entry; seen_b = flag; calls++;
}
void func_800454B4(u32 mask, SceneObject *head, s32 axis) {
    seen_mask = mask; seen_head = (u32 *)head; seen_axis = axis; calls++;
}
void func_8004CFA4(u32 code, u32 value) {
    seen_a = code; seen_b = value; calls++;
    if (code == 4) assert((D_80094960 & 14) == 0);
}
void func_80015160(DrawBlit *state) {
    static const u32 expected[] = {0, 0, 0, 0, 0x1ff, 0, 0x1ff, 0x18f, 0, 0x18f};
    assert((u32 *)state == render_state);
    assert(!memcmp(state, expected, sizeof(expected)));
    calls++;
}
int main(void) {
    unsigned seed, slot, i, before, resets = 0, dispatches = 0, slots = 0;
    static const s32 axes[] = {0, 1, 2, -1, 0x7fffffff, (s32)0x80000000U};
    static void (*wrappers[])(s32) = {func_800453D0, func_800453FC,
        func_80045428, func_80045454, func_80045480};
    u32 *heads[] = {D_800970C4, D_80095988, D_8015E688, D_801067B8, D_800970B0};
    assert((uintptr_t)func_80045A90 <= UINT32_MAX);
    for (seed = 0; seed < 256; seed++) {
        D_800D52D0 = D_8009636C = seed + 1;
        D_80101F84[1] = D_80101F84[0] = (RewardTask *)(uintptr_t)(seed + 1);
        D_800959A0[1] = D_800959A0[0] = seed;
        D_800928E0 = (u32)(uintptr_t)(arena + seed);
        memset(D_80102228, 0xa5, sizeof(D_80102228));
        for (i = 0; i < 8; i++) D_800806E8[i] = (seed << 16) | i;
        D_8012C594 = seed % 8;
        func_80045980();
        assert(!D_800D52D0 && !D_8009636C && !D_80101F84[1] && !D_80101F84[0]);
        assert(!D_800959A0[1] && !D_800959A0[0]);
        assert(D_8015E640[0] == arena + seed + 0x1e0 && D_8015E640[1] == arena + seed + 0x240);
        assert(D_8015E640[2] == arena + seed + 0x200 && D_8015E640[3] == arena + seed + 0x260);
        for (i = 0; i < 8; i++) assert(!D_80102228[i]);
        assert((u32)(uintptr_t)D_801001A8 == ((seed << 16) | (seed % 8))); resets++;
        D_80106000 = (GameTask *)contexts; contexts[1] = 0x80001234 + seed;
        for (i = 0; i < 2; i++) {
            D_80101B28 = i ? seed + 1 : 0; contexts[5] = 0xffffffff;
            before = calls; func_80045A40(); assert(calls == before + 1);
            assert(seen_a == (i ? (u32)(uintptr_t)func_80045A90 : contexts[1]));
            assert(seen_b == !i); dispatches++;
        }
        D_8007F994 = 0x12340000 + seed;
        for (i = 0; i < 5; i++) for (slot = 0; slot < 6; slot++) {
            before = calls; wrappers[i](axes[slot]); assert(calls == before + 1);
            assert(seen_head == heads[i] && seen_axis == axes[slot]);
            assert(seen_mask == (i == 4 ? D_8007F994 : 0)); dispatches++;
        }
        contexts[5] = 0x87654321 + seed; D_80094960 = seed;
        before = calls; func_8004D088(); assert(calls == before + 1);
        assert(seen_a == 2 && seen_b == contexts[5] && D_80094960 == seed); dispatches++;
        before = calls; func_8004D0B4(); assert(calls == before + 1);
        assert(seen_a == 4 && seen_b == contexts[5] && D_80094960 == (seed & 0xf1)); dispatches++;
        for (slot = 0; slot < 4; slot++) {
            for (i = 0; i < 4; i++) {
                D_80105F18[i] = (RacerBody *)objects[i]; objects[i][5] = 0xffffffff;
                D_8010227C[i] = 101; D_800D52D8[i] = 102; D_801067C4[i] = 103;
            }
            D_8007F974 = 0x81000000 | seed; D_80094960 = seed;
            func_8004D0F4(slot);
            for (i = 0; i < 4; i++) {
                assert(D_8010227C[i] == (i == slot ? 4 : 101));
                assert(D_800D52D8[i] == (i == slot ? 4 : 102));
                assert(D_801067C4[i] == (i == slot ? 1 : 103));
                assert(objects[i][5] == (i == slot ? ~D_8007F974 : 0xffffffff));
            }
            assert(D_80094960 == (seed & 0xf1)); slots++;
        }
        D_800827E0 = (DrawBlit *)render_state;
        for (i = 0; i < 12; i++) render_state[i] = 0x76543210 + seed;
        before = calls; func_8004D160(); assert(calls == before + 1);
        assert(render_state[10] == 0x76543210 + seed && render_state[11] == 0x76543210 + seed);
        resets++;
    }
    printf("initialization: %u; dispatch: %u; slot reset: %u cases passed\n", resets, dispatches, slots);
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', action='store_true')
    args = parser.parse_args()
    directory = 'src/nonmatching/state' if args.candidates else 'src/c_targets'
    names = ('80045980', '80045A40', '800453D0', '800453FC', '80045428',
             '80045454', '80045480', '8004D088', '8004D0B4', '8004D0F4', '8004D160')
    includes = '\n'.join(f'#include "{directory}/func_{name}.c"' for name in names)
    with tempfile.TemporaryDirectory(prefix='object-dispatch-initialization-') as tmp:
        source, binary = Path(tmp) / 'test.c', Path(tmp) / 'test'
        source.write_text(resolve_includes(HARNESS.replace('@SOURCES@', includes)))
        subprocess.run(['cc', '-m32', '-std=gnu99', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-no-pie', '-fno-strict-aliasing', '-fsanitize=undefined',
                        '-fno-sanitize-recover=all', '-I', str(ROOT), '-I', str(ROOT / 'include'),
                        str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
