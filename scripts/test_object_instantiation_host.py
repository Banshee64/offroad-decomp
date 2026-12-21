#!/usr/bin/env python3
"""Validate both matching object-instantiation paths and task finalization."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
SDK_INC = ROOT / "sdk/os20i/extracted-20260903-1/usr/include"
SPAWN = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_800493CC.c"
#include "src/c_targets/func_80049210.c"
/* Placement words hold either integers or floats. */
typedef union { u32 word; float scalar; } SpawnWord;
u8 D_80105DA8[256];
u32 D_8007F964, D_8007F954, D_8007F980, D_8007F96C;
u32 D_80082780, D_8008708C[256];
static SpawnWord region[17 + 9 * 5], individual[5][9], objects[5][24];
static u32 stream[12], expected[5][24], ids[5], *sources[5];
static unsigned active_indices[5], wanted, allocated, configured, followups, final_calls;
static unsigned count, region_id, toggle, group_mode;
static u32 initial[5][24];
static unsigned object_index(u32 *object) {
    unsigned i;
    for (i = 0; i < allocated; i++) if (object == (u32 *)objects[i]) return i;
    assert(0); return 0;
}
SceneObject *func_80049568(TrackItem *placement) {
    u32 *source = (u32 *)placement;
    unsigned j, index;
    u32 encoded, refs, low;
    assert(allocated < wanted);
    index = active_indices[allocated];
    assert(source == sources[index]);
    if (group_mode) assert(D_80105DA8[region_id] & 1);
    for (j = 0; j < 24; j++) objects[allocated][j].word = 0x9abc0000U + j;
    objects[allocated][5].word = source[0];
    memcpy(initial[allocated], objects[allocated], sizeof initial[allocated]);
    memcpy(expected[allocated], objects[allocated], sizeof expected[allocated]);
    encoded = group_mode ? ((region_id << 16) | 0x8000 | ((count - 1 - index) << 24)) : ids[index];
    if (group_mode) expected[allocated][5] &= 0xdcffffff;
    expected[allocated][6] = encoded;
    expected[allocated][8] = source[2];
    expected[allocated][7] = source[3];
    refs = source[4]; low = refs & D_8007F954;
    if (low != 0xffff) {
        u32 namespace_bits = group_mode ? ((region_id << 16) | 0x8000) : (encoded & 0x00ff8000);
        expected[allocated][2] = ((low << 24) | namespace_bits) >> 16;
        if (!(refs & 0x80000000U))
            expected[allocated][4] = (((refs >> 16) << 24) | namespace_bits) >> 16;
    }
    for (j = 0; j < 3; j++) expected[allocated][12 + j] = source[5 + j];
    expected[allocated][15] = expected[allocated][17] = 0;
    expected[allocated][16] = source[8];
    return (SceneObject *)objects[allocated++];
}
void func_80044A50(SceneObject *placed) {
    u32 *object = (u32 *)placed;
    unsigned index = object_index(object);
    assert(index == configured++);
    assert(memcmp(object, expected[index], sizeof expected[index]) == 0);
    object[5] ^= toggle;
    expected[index][5] ^= toggle;
}
void func_80049620(SceneObject *placed) {
    u32 *object = (u32 *)placed;
    unsigned index = object_index(object);
    assert(!(object[5] & 0x1000) && (object[5] & D_8007F980));
    assert(configured == index + 1);
    followups++;
    object[5] ^= 0x10;
    expected[index][5] ^= 0x10;
}
s32 func_80028460(SceneObject *placed) {
    u32 *object = (u32 *)placed;
    unsigned index = object_index(object);
    assert(object[5] & D_8007F96C);
    assert(configured == index + 1);
    final_calls++;
    return 0;
}
int main(void) {
    static const u32 references[] = {0x0000ffff, 0x00010002, 0xffff0003, 0x007fff00, 0x8000ffff, 0};
    static const u32 flag_patterns[] = {0x23000000, 0x23000008, 0x23000010, 0x23000018, 0x23001018};
    static const u32 toggles[] = {0, 0x1000, 0x18};
    unsigned skip, reference, fl, t, override, i, j, expected_follow, expected_final, cases = 0;
    assert((uintptr_t)individual <= UINT32_MAX);
    D_8007F964 = 4; D_8007F954 = 0xffff; D_8007F980 = 8; D_8007F96C = 0x10;
    for (group_mode = 0; group_mode < 2; group_mode++)
    for (count = 0; count <= 5; count++) for (skip = 0; skip < 8; skip++)
    for (reference = 0; reference < 6; reference++) for (fl = 0; fl < 5; fl++)
    for (t = 0; t < 3; t++) for (override = 0; override < 2; override++) {
        toggle = toggles[t]; region_id = (cases * 37) & 255;
        D_80082780 = override;
        memset(D_80105DA8, 0xa4, sizeof D_80105DA8);
        memset(region, 0, sizeof region);
        region[16].word = count;
        stream[0] = count;
        allocated = configured = followups = final_calls = wanted = 0;
        for (i = 0; i < count; i++) {
            u32 *source = group_mode ? (u32 *)&region[17 + i * 9] : (u32 *)individual[i];
            sources[i] = source;
            for (j = 0; j < 9; j++) source[j] = 0x100 + i * 16 + j;
            source[0] = flag_patterns[fl] | ((skip & (1U << (i % 3))) ? 4 : 0);
            source[3] = i;
            source[4] = references[reference];
            source[5] = 0x3f800000 + i * 0x10000;
            source[6] = 0xc0200000 + i * 0x10000;
            source[7] = (i & 1) ? 0x80000000 : 0;
            ids[i] = 0xa0008000 | (i << 16) | 0x1234;
            stream[1 + i * 2] = (u32)(uintptr_t)source;
            stream[2 + i * 2] = ids[i];
            D_8008708C[i] = (skip & (1U << (i % 3))) != 0;
            if (group_mode ? !(source[0] & 4) : (override || !D_8008708C[i])) active_indices[wanted++] = i;
        }
        /* The world-list routine fetches one trailing descriptor word. */
        stream[1 + count * 2] = 0;
        if (group_mode) func_800493CC((TrackSectionData *)region, region_id);
        else func_80049210(stream);
        assert(allocated == wanted && configured == wanted);
        expected_follow = expected_final = 0;
        for (i = 0; i < wanted; i++) {
            u32 flags = initial[i][5];
            if (group_mode) flags &= 0xdcffffff;
            flags ^= toggle;
            if (!(flags & 0x1000) && (flags & 8)) { expected_follow++; flags ^= 0x10; }
            if (flags & 0x10) expected_final++;
            assert(memcmp(objects[i], expected[i], sizeof expected[i]) == 0);
        }
        assert(followups == expected_follow && final_calls == expected_final);
        for (i = 0; i < 256; i++) assert(D_80105DA8[i] == (group_mode && i == region_id ? 0xa5 : 0xa4));
        cases++;
    }
    printf("object instantiation: %u allocation/filter/reference/callback cases passed\n", cases);
    return 0;
}
'''

TASK = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004F600.c"
Gfx *D_80103894;
volatile s32 D_801001E8;
u32 D_80103AE0;
GfxListSlot D_80105EB0[2]; /* gGfxLists */
volatile s32 D_80096998;
static u32 commands[64], before[64], tables[2][5];
static unsigned calls, offset;
static s32 slot;
void func_8004FE60(void) {
    assert(D_801001E8 == -1 && D_80096998 == slot);
    assert(D_80103894 == (Gfx *)(commands + offset + 4));
    assert(D_80105EB0[slot].length == (offset + 4) * 4);
    calls++;
}
int main(void) {
    unsigned i, j, k, cases = 0;
    const u32 counts[] = {0, 1, 0x7fffffff, 0xffffffff};
    assert((uintptr_t)commands <= UINT32_MAX);
    for (slot = 0; slot < 2; slot++) for (offset = 0; offset <= 60; offset += 4)
    for (k = 0; k < 4; k++) {
        for (i = 0; i < 64; i++) commands[i] = before[i] = 0xface0000 + i;
        for (i = 0; i < 2; i++) for (j = 0; j < 5; j++) ((u32 *)&D_80105EB0[i])[j] = 0x100 + 8 * i + j;
        D_80105EB0[slot].start = (u32)(uintptr_t)commands;
        memcpy(tables, (void *)D_80105EB0, sizeof tables);
        D_80103894 = (Gfx *)(commands + offset); D_801001E8 = slot; D_80103AE0 = counts[k]; calls = 0;
        func_8004F600();
        assert(calls == 1 && D_80103AE0 == counts[k] + 1U);
        before[offset] = 0xe9000000; before[offset + 1] = 0;
        before[offset + 2] = 0xb8000000; before[offset + 3] = 0;
        tables[slot][2] = (offset + 4) * 4;
        assert(memcmp(before, commands, sizeof before) == 0);
        assert(memcmp(tables, (void *)D_80105EB0, sizeof tables) == 0);
        cases++;
    }
    printf("graphics task finalization: %u boundary/guard/counter cases passed\n", cases);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-instantiation-") as temp:
        for name, content in [("spawn", SPAWN), ("task", TASK)]:
            source = Path(temp) / (name + ".c")
            executable = Path(temp) / name
            source.write_text(resolve_includes(content))
            subprocess.run([
                "cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
                "-fno-strict-aliasing", "-ffp-contract=off", "-fsanitize=undefined",
                "-fno-sanitize-recover=all", "-I", str(ROOT), "-I", str(ROOT / "include"),
                "-I", str(SDK_INC), "-I", str(SDK_INC / "PR"),
                str(source), "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
