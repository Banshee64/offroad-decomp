#!/usr/bin/env python3
"""Behavioral oracles for the September 9 spatial/object ordering matches."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
SPATIAL = r'''
#include <assert.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048F2C.c"
s32 D_8006DA10, D_80105978[4];
RacerBody *D_80105F18[4];
TrackSection *D_80096A48[4], *D_8015E5CC;
static TrackSection records[4][8];
static RacerBody positions[4][2];
static int steps[4], calls[4], phase, marks, active, shrink;
s32 func_8004904C(TrackSection *record, s32 x, s32 z) {
    int i = active;
    assert(phase == 0 && i < D_8006DA10);
    assert(record == &records[i][calls[i]]);
    assert(x == (s32)positions[i][calls[i] & 1].pos.x);
    assert(z == (s32)positions[i][calls[i] & 1].pos.z);
    calls[i]++;
    D_8015E5CC = &records[i][calls[i]];
    D_80105F18[i] = &positions[i][calls[i] & 1];
    if (shrink && i == 0) D_8006DA10 = 2;
    if (calls[i] > steps[i]) { active++; return 0; }
    return calls[i] & 1 ? 1 : -1;
}
void func_80048A50(TrackSection *record, s32 slot, s32 mode) {
    assert(phase < 2 && slot == marks && active == D_8006DA10);
    phase = 1;
    assert(record == &records[slot][steps[slot] + 1]);
    assert(mode == (slot ? 100 + slot : -7));
    if (slot < 3) D_80105978[slot + 1] = 101 + slot;
    marks++;
}
void func_80048B88(void) { assert(phase < 2); phase = 2; }
void func_80048C14(void) { assert(phase == 2); phase = 3; }
int main(void) {
    int count, seed, i, j, cases = 0;
    for (count = -2; count <= 4; count++) for (seed = 0; seed < 128; seed++) {
        D_8006DA10 = count;
        shrink = count == 4 && (seed & 1);
        marks = phase = active = 0;
        for (i = 0; i < 4; i++) {
            steps[i] = (seed + i) % 5; calls[i] = 0;
            D_80096A48[i] = records[i];
            D_80105978[i] = -7;
            for (j = 0; j < 2; j++) {
                positions[i][j].pos.x = (i + seed * 2) * (j ? -1.25f : 0.75f);
                positions[i][j].pos.z = (i + seed * 3) * (j ? 0.5f : -0.25f);
            }
            D_80105F18[i] = &positions[i][0];
        }
        func_80048F2C();
        assert(phase == 3 && marks == (D_8006DA10 > 0 ? D_8006DA10 : 0));
        for (i = 0; i < 4; i++) {
            assert(calls[i] == (i < D_8006DA10 ? steps[i] + 1 : 0));
            assert(D_80096A48[i] == &records[i][calls[i]]);
        }
        cases++;
    }
    printf("spatial: %d lifecycle cases passed\n", cases);
    return 0;
}
'''

# func_80048CF8 types its records (TrackSection, SceneObject): built alone,
# -m32.
SPATIAL_WRAPPER = r'''
#include <assert.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048CF8.c"
TrackSection *D_8015E5CC, *D_80103AFC;
static u32 records[4][32];
static float object[24];
static s32 wrapper_x, wrapper_z;
static TrackSection *wrapper_record;
s32 func_8004904C(TrackSection *record, s32 x, s32 z) {
    assert(record == wrapper_record && x == wrapper_x && z == wrapper_z);
    D_8015E5CC = (TrackSection *)&records[0][4];
    return -1;
}
int main(void) {
    int i, j;
    D_80103AFC = (TrackSection *)records[0]; records[0][5] = 0x1234abcd;
    for (i = 0; i < 8; i++) for (j = -100; j <= 100; j++) {
        wrapper_record = (TrackSection *)&records[0][i * 4];
        object[12] = j * 1.25f;
        object[14] = j * -0.75f;
        wrapper_x = (s32)object[12]; wrapper_z = (s32)object[14];
        assert(func_80048CF8((SceneObject *)object, i) == 0x1234abcd);
    }
    printf("spatial: 1608 ID-wrapper cases passed\n");
    return 0;
}
'''

SORT = r'''
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
/* func_800451D0 and func_80045124 walk the nodes as SceneObjects (next at
   0x00, link (backup) at 0x0C, keys viewDepth[axis] at 0x28); this build is
   32-bit (-m32) so pointers fit a word, and drives axis 2 too, so UBSan's
   array-bounds check is off (-fno-sanitize=bounds). */
#include "offroad_object.h"
typedef struct SortNode {
    struct SortNode *next;
    u32 words1_2[2];
    struct SortNode *backup;
    u32 words4_9[6];
    s32 keys[3];
} SortNode;
#ifdef CALLER
#include "src/c_targets/func_800451D0.c"
SceneObject *D_8007F848;
u32 D_8007F830, D_8009599C;
s32 D_8015E5B4;
u32 D_80095988[13], D_801067B8[13], D_800970B0[13];
static int events, expected_axis;
void func_80045344(SceneObject *unused0, SceneObject *unused1, SceneObject *list, s32 axis) {
    (void)unused0; (void)unused1;
    assert(axis == expected_axis && events < 2);
    assert((u32 *)list == (events ? D_800970B0 : (D_8009599C ? D_801067B8 : D_80095988)));
    events++;
}
#define CALLBACK(name, event) void name(s32 axis) { \
    assert(axis == expected_axis && events == event); events++; }
CALLBACK(func_80045650, 2)
CALLBACK(func_800453FC, 3)
CALLBACK(func_800453D0, 4)
CALLBACK(func_80045454, 5)
CALLBACK(func_80045428, 6)
CALLBACK(func_80045480, 7)
#else
#include "src/c_targets/func_80045124.c"
#endif
SceneObject *D_8012C270;
#define LIST_HEAD (*(SortNode **)(void *)&D_8012C270)
static SortNode nodes[9];
int main(void) {
    int count, seed, axis, i, j, id, order[9], cases = 0;
    SortNode *cursor;
    for (count = 1; count <= 9; count++) for (seed = 0; seed < 256; seed++)
    for (axis = 0; axis < 3; axis++) {
        memset(nodes, 0, sizeof(nodes));
        for (i = 0; i < count; i++) {
            nodes[i].next = i + 1 < count ? &nodes[i + 1] : 0;
            nodes[i].backup = &nodes[i];
            nodes[i].words1_2[0] = i + 100;
            for (j = 0; j < 3; j++) nodes[i].keys[j] = (seed * (i + 1) + i * 7 + j) % 11 - 5;
            if (seed == 0) nodes[i].keys[axis] = i & 1 ? INT_MIN : INT_MAX;
            order[i] = i;
        }
        /* Stable insertion-sort oracle, independent of the linked-list bubble sort. */
        for (i = 1; i < count; i++) {
            id = order[i]; j = i;
            while (j && nodes[order[j - 1]].keys[axis] < nodes[id].keys[axis]) {
                order[j] = order[j - 1]; j--;
            }
            order[j] = id;
        }
        LIST_HEAD = nodes;
#ifdef CALLER
        D_8007F848 = (SceneObject *)(void *)&D_8012C270;
        D_8007F830 = 0; D_8009599C = seed & 1; D_8015E5B4 = seed & 2;
        events = 0; expected_axis = axis;
        func_800451D0(axis);
        assert(D_8007F830 == 1 && events == (D_8015E5B4 ? 2 : 8));
#else
        func_80045124(axis);
#endif
        cursor = LIST_HEAD;
        for (i = 0; i < count; i++) {
            assert(cursor == &nodes[order[i]]);
            assert(cursor->backup == cursor->next);
            assert(cursor->words1_2[0] == (u32)(order[i] + 100));
            cursor = cursor->next;
        }
        assert(!cursor); cases++;
    }
    printf("full sort: %d stable ordering and backup-link cases passed\n", cases);
    return 0;
}
'''

PASS = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "offroad_object.h"
/* func_80045344 walks the nodes as SceneObjects (listNext at 0x04, flags at
   0x14, keys viewDepth[axis] at 0x28); this build is 32-bit (-m32) so
   pointers fit a word, and drives axis 2 too (-fno-sanitize=bounds). */
typedef struct SortNode {
    u32 first;
    struct SortNode *next;
    u32 words2_4[3];
    u32 flags;
    u32 words6_9[4];
    s32 keys[3];
} SortNode;
#include "src/c_targets/func_80045344.c"
u32 D_8007F95C = 0x40000000;
static SortNode head, nodes[6];
int main(void) {
    int count, seed, bits, axis, i, pos, tmp, order[6], cases = 0;
    SortNode *cursor;
    for (count = 0; count <= 6; count++) for (seed = 0; seed < 32; seed++)
    for (bits = 0; bits < (1 << count); bits++) for (axis = 0; axis < 3; axis++) {
        memset(nodes, 0, sizeof(nodes));
        for (i = 0; i < count; i++) {
            nodes[i].next = i + 1 < count ? &nodes[i + 1] : 0;
            nodes[i].flags = (bits & (1 << i)) ? D_8007F95C : 0;
            nodes[i].keys[axis] = (seed * (i + 1) + i) % 9 - 4;
            order[i] = i;
        }
        for (pos = 0; pos + 1 < count; pos++) {
            if (nodes[order[pos + 1]].keys[axis] < nodes[order[pos]].keys[axis] &&
                nodes[order[pos]].flags) {
                tmp = order[pos]; order[pos] = order[pos + 1]; order[pos + 1] = tmp;
            }
        }
        head.next = count ? nodes : 0;
        func_80045344((SceneObject *)0xdead, (SceneObject *)0xbeef, (SceneObject *)(void *)&head, axis);
        cursor = head.next;
        for (i = 0; i < count; i++) {
            assert(cursor == &nodes[order[i]]); cursor = cursor->next;
        }
        assert(!cursor); cases++;
    }
    printf("conditional pass: %d cases passed\n", cases);
    return 0;
}
'''

REGISTRATION = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044A50.c"
u32 D_8007F970 = 4, D_8007F964 = 0x40, D_8007F9A0 = 0x80;
s32 D_800D52D0;
SceneObject *D_8007F864, *D_801020B0;
u32 D_8010223C[4], D_800970B0[4], D_8015E688[4], D_80095988[4];
u32 D_800970C4[4], D_80096140[4], D_80101F64[4], D_80103ABC[4];
static u32 object[24], special[4], *expected_list;
static int expected_kind, calls, callback_calls;
AnimState *func_800041AC(SceneObject *p, s32 *script) {
    assert((u32 *)p == object && script == (s32 *)0xaabbccdd);
    callback_calls++; object[5] ^= 0xffffffff;
    return (AnimState *)0x12345678;
}
void func_80044BE0(SceneObject *list, SceneObject *p) {
    assert(expected_kind == 1 && (u32 *)list == expected_list && (u32 *)p == object); calls++;
}
void func_80044BF4(ObjDListNode *list, ObjDListNode *p) {
    assert(expected_kind == 2 && (u32 *)list == expected_list && (u32 *)p == object); calls++;
}
int main(void) {
    u32 flags, *reference;
    int variant, cases = 0;
    reference = mmap((void *)0x90000000UL, 4096, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(reference != MAP_FAILED && (uintptr_t)reference == 0x90000000UL);
    assert((uintptr_t)object <= UINT32_MAX);
    D_8007F864 = (SceneObject *)special;
    for (flags = 0; flags < 0x8000; flags++) for (variant = 0; variant < 3; variant++) {
        memset(object, 0, sizeof(object));
        object[0] = 0xcccccccc; object[5] = flags; object[21] = 0xaabbccdd;
        object[2] = variant ? (u32)(uintptr_t)reference : 17;
        reference[5] = variant == 2 ? 0x80000000 : 0;
        D_801020B0 = (SceneObject *)0xabcdef; D_800D52D0 = -1;
        expected_list = 0; expected_kind = 1; calls = callback_calls = 0;
        if (flags & 0x400) expected_list = special;
        else if (flags & 0x800) expected_list = variant == 2 ? D_800970B0 : D_8010223C;
        else if (flags & 0x1000) expected_list = D_8015E688;
        else if (flags & 0x2000) expected_list = D_80095988;
        else if (flags & 0x4000) expected_list = D_800970C4;
        else {
            expected_kind = 2;
            if (flags & 0x40) { if (flags & 0x80) expected_list = D_80096140; }
            else if (flags & 0x100) expected_list = D_80101F64;
            else if (flags & 0x200) expected_list = D_80103ABC;
        }
        func_80044A50((SceneObject *)object);
        assert(calls == (expected_list != 0));
        assert(callback_calls == !!(flags & 4));
        assert(object[22] == ((flags & 4) ? 0x12345678U : 0));
        assert(object[5] == ((flags & 4) ? ~flags : flags));
        assert(D_800D52D0 == ((flags & 0x400) ? 0 : -1));
        if (!(flags & 0x7c00)) {
            assert(object[0] == 0xabcdef && D_801020B0 == (SceneObject *)object);
        } else assert(object[0] == 0xcccccccc && D_801020B0 == (SceneObject *)0xabcdef);
        cases++;
    }
    assert(!munmap(reference, 4096));
    printf("registration: %d routing/cached-flag/reference cases passed\n", cases);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-spatial-ordering-") as temp:
        for name, content, defines in [
            ("spatial", SPATIAL, []), ("spatial-wrapper", SPATIAL_WRAPPER, ["-m32"]),
            # The sort reads the list-head word as a SceneObject sentinel's
            # next field; GCC's array-bounds warning sizes the whole record.
            ("sort", SORT, ["-m32", "-fno-sanitize=bounds", "-Wno-array-bounds"]),
            ("sort-caller", SORT, ["-DCALLER", "-m32", "-fno-sanitize=bounds", "-Wno-array-bounds"]),
            ("pass", PASS, ["-m32", "-fno-sanitize=bounds"]),
            # ObjAddDormant reads the object through SceneObject fields: -m32.
            ("registration", REGISTRATION, ["-m32"]),
        ]:
            source = Path(temp) / (name + ".c")
            executable = Path(temp) / name
            source.write_text(resolve_includes(content))
            subprocess.run([
                "cc", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                "-no-pie", "-fno-strict-aliasing", "-ffp-contract=off",
                "-fsanitize=undefined", "-fno-sanitize-recover=all",
                "-I", str(ROOT), "-I", str(ROOT / "include"),
                *defines, str(source), "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
