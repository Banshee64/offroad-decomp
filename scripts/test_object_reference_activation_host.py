#!/usr/bin/env python3
"""Independent synthetic-data checks for reference, membership and XYZ matches."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
REFERENCES = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044CE0.c"
#include "src/c_targets/func_80044DE0.c"
u32 D_8007F95C = 0x20;
SceneObject *D_8012C270;
s32 D_80102058 = 16, D_8010389C[4];
static u32 records[3][24], expected[3][24], head[24], dest[24]; /* sentinels sized as SceneObjects */
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
int main(void) {
    u32 (*pool)[24], options[12], original[3][24], expected_head, expected_dest;
    int seed, count, span, slot, i, field, previous, blocked, ce_cases = 0, de_cases = 0;
    pool = mmap((void *)0x91000000UL, 4096, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(pool != MAP_FAILED && (uintptr_t)pool == 0x91000000UL);
    for (i = 0; i < 4; i++) {
        pool[i][0] = i < 3 ? pointer(pool[i + 1]) : 0;
        pool[i][6] = ((u32)i << 16) | 0x8000;
    }
    D_8012C270 = (SceneObject *)pool;
    options[0] = 0; options[1] = 1; options[2] = 2; options[3] = 3;
    options[4] = 7; options[5] = 99; options[6] = 0xffffffff; options[7] = pointer(pool[1]);
    options[8] = 0x10000; options[9] = 0x10001;
    options[10] = 0x7fff0002; options[11] = 0x80000000;
    for (seed = 0; seed < 256; seed++) for (count = 0; count <= 4; count++) {
        memset(records, 0, sizeof(records)); memset(head, 0, sizeof(head));
        for (i = 0; i < 3; i++) {
            records[i][1] = i < 2 ? pointer(records[i + 1]) : 0;
            records[i][2] = options[(seed + i) % 12];
            records[i][4] = options[(seed / 12 + i) % 12];
            records[i][5] = ((seed >> i) & 1) ? D_8007F95C : 0;
            ((u8 *)records[i])[0x19] = (seed + i * 7) % 32;
        }
        memcpy(original, records, sizeof(records));
        slot = seed % 4; D_8010389C[slot] = seed % 24 - 4;
        for (span = -1; span <= 17; span++) {
            memcpy(records, original, sizeof(records)); memcpy(expected, records, sizeof(records));
            head[1] = pointer(records);
            for (i = 0; i < 3; i++) {
                int delta = ((u8 *)records[i])[0x19] - D_8010389C[slot];
                if (delta < 0) delta += 16;
                if ((records[i][5] & D_8007F95C) || delta > span) continue;
                for (field = 2; field <= 4; field += 2) {
                    u32 id = expected[i][field];
                    if ((s32)id >= 0 && (id & 0xffff) < (u32)count)
                        expected[i][field] = pointer(pool[id & 0xffff]);
                }
            }
            func_80044CE0((SceneObject *)head, count, span, slot);
            assert(!memcmp(records, expected, sizeof(records)));
            assert(head[1] == pointer(records)); ce_cases++;
        }
        memcpy(records, original, sizeof(records)); memcpy(expected, records, sizeof(records));
        head[1] = expected_head = pointer(records);
        dest[1] = expected_dest = 0xdeadbeef; previous = -1;
        for (i = 0; i < 3; i++) {
            blocked = 0;
            for (field = 2; field <= 4; field += 2) {
                u32 id = expected[i][field];
                if (id && id < 0x80000000U) {
                    if ((id & 0xffff) < (u32)count) expected[i][field] = pointer(pool[id & 0xffff]);
                    else if (field == 4) blocked = 1;
                }
            }
            if (!blocked && (expected[i][2] & 0x80000000U)) {
                if (previous < 0) expected_head = expected[i][1];
                else expected[previous][1] = expected[i][1];
                expected[i][1] = expected_dest; expected_dest = pointer(records[i]);
            } else previous = i;
        }
        func_80044DE0((SceneObject *)head, (SceneObject *)dest, count, 0x12345678);
        assert(!memcmp(records, expected, sizeof(records)));
        assert(head[1] == expected_head && dest[1] == expected_dest); de_cases++;
    }
    head[1] = 0;
    func_80044CE0((SceneObject *)head, 0, 0, -1);
    func_80044DE0((SceneObject *)head, (SceneObject *)dest, 0, 0);
    assert(!munmap(pool, 4096));
    printf("references: %d window-gated cases, %d transfer cases, empty guards passed\n", ce_cases, de_cases);
    return 0;
}
'''

ACTIVATION = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_800454B4.c"
u32 D_8007F95C = 0x20, D_8007F964 = 0x40;
static u32 record[24], expected[24], head[24]; /* sentinel sized as a SceneObject */
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
int main(void) {
    u32 (*pool)[24], saved[2][24], options[4];
    int r0, r1, active, managed, skip, order, axis, a, b, selected, initial_active, i, cases = 0;
    pool = mmap((void *)0x92000000UL, 4096, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(pool != MAP_FAILED && (uintptr_t)pool == 0x92000000UL);
    options[0] = 0; options[1] = 11; options[2] = pointer(pool[0]); options[3] = pointer(pool[1]);
    for (r0 = 0; r0 < 4; r0++) for (r1 = 0; r1 < 4; r1++)
    for (active = 0; active < 4; active++) for (managed = 0; managed < 2; managed++)
    for (skip = 0; skip < 2; skip++) for (order = -1; order <= 1; order++)
    for (axis = 0; axis < 3; axis++) for (initial_active = 0; initial_active < 2; initial_active++) {
        memset(record, 0, sizeof(record)); memset(pool, 0, 2 * sizeof(*pool));
        for (i = 0; i < 2; i++) {
            pool[i][0] = 0x12345678 + i;
            pool[i][5] = (active & (1 << i)) ? D_8007F95C : 0;
            pool[i][6] = ((u32)(i + 4) << 16) | 0x8000;
            pool[i][10 + axis] = i ? (u32)order : 0;
        }
        memcpy(saved, pool, sizeof(saved));
        record[0] = 0x87654321; record[2] = options[r0]; record[4] = options[r1];
        record[5] = (initial_active ? 0x20 : 0) | (managed ? 0x40 : 0) | (skip ? 0x80 : 0);
        memcpy(expected, record, sizeof(record)); head[1] = pointer(record);
        a = r0 >= 2 && (active & (1 << (r0 - 2)));
        b = r1 >= 2 && (active & (1 << (r1 - 2)));
        selected = -1;
        if (!skip) {
            if (managed && r0 >= 2 && !a) expected[2] = r0 + 2;
            if (managed && r1 >= 2 && !b) expected[4] = r1 + 2;
            if (a && b) {
                selected = r0 - 2;
                if ((s32)pool[r1 - 2][10 + axis] < (s32)pool[r0 - 2][10 + axis]) {
                    selected = r1 - 2; expected[2] = options[r1]; expected[4] = options[r0];
                }
            } else if (a) selected = r0 - 2;
            else if (b) selected = r1 - 2;
            if (selected < 0) expected[5] &= ~D_8007F95C;
            else { expected[0] = pool[selected][0]; expected[5] |= D_8007F95C; }
        }
        func_800454B4(0x80, (SceneObject *)head, axis);
        assert(!memcmp(record, expected, sizeof(record)));
        if (selected >= 0) saved[selected][0] = pointer(record);
        assert(!memcmp(pool, saved, sizeof(saved))); cases++;
    }
    head[1] = 0; func_800454B4(0, (SceneObject *)head, -1);
    assert(!munmap(pool, 4096));
    printf("activation: %d flag/reference/ordering cases and empty guard passed\n", cases);
    return 0;
}
'''

BOUNDS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80044F68.c"
#include "src/c_targets/func_80045020.c"
SceneObject *D_8007F848, *D_8007F84C;
s32 D_8007F88C, D_8007F890, D_8007F898, D_8007F894;
u32 D_8007F95C = 0x20;
SceneObject *D_801020B0, *D_8012C270;
static u32 nodes[6][24], expected[6][24], head[24], dest[24]; /* sentinels sized as SceneObjects */
static float radii[6];
static int calls, expected_axis;
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
s32 func_8004CCA4(SceneObject *record, s32 axis) {
    assert(axis == expected_axis && (u32 *)record == nodes[calls]);
    calls++; return (s32)((u32 *)record)[10 + axis];
}
int main(void) {
    int mode, seed, count, axis, i, previous, moved, cases = 0;
    u32 first, last, wanted_head, wanted_dest;
    for (mode = 0; mode < 2; mode++) for (seed = 0; seed < 128; seed++)
    for (count = 0; count <= 6; count++) for (axis = 0; axis < 3; axis++) {
        memset(nodes, 0, sizeof(nodes));
        memset(head, 0, sizeof(head)); memset(dest, 0, sizeof(dest));
        D_8007F88C = D_8007F894 = seed % 7;
        D_8007F890 = D_8007F898 = -(seed % 5);
        for (i = 0; i < count; i++) {
            nodes[i][0] = i + 1 < count ? pointer(nodes[i + 1]) : 0;
            nodes[i][3] = nodes[i][0]; nodes[i][5] = 0xabcdef20;
            nodes[i][10 + axis] = (u32)((seed * (i + 1) + i) % 31 - 15);
            radii[i] = (seed + i) % 8 * 0.75f;
            nodes[i][21] = pointer(&radii[i]);
        }
        memcpy(expected, nodes, sizeof(nodes));
        wanted_head = count ? pointer(nodes) : 0; wanted_dest = 0x13579bdf;
        previous = -1; moved = 0;
        for (i = 0; i < count; i++) {
            s32 key = (s32)nodes[i][10 + axis];
            s32 radius = (s32)radii[i];
            s32 edge = (s32)((u32)key + (key < 0 ? (u32)radius : 0U - (u32)radius));
            int transfer = mode ? (key < 0 ? edge >= D_8007F898 : edge <= D_8007F894)
                                : (key < 0 ? edge <= D_8007F890 : edge > D_8007F88C);
            if (transfer) {
                first = expected[i][0]; last = wanted_dest;
                if (previous < 0) { wanted_head = first; if (!mode) head[3] = first; }
                else { expected[previous][0] = first; if (!mode) expected[previous][3] = first; }
                expected[i][0] = last;
                if (mode) { expected[i][3] = last; expected[i][5] |= D_8007F95C; }
                else expected[i][5] &= ~D_8007F95C;
                wanted_dest = pointer(nodes[i]); moved++;
            } else previous = i;
        }
        first = head[3]; head[3] = 0;
        if (mode) {
            D_801020B0 = count ? (SceneObject *)nodes : 0; D_8012C270 = (SceneObject *)0x13579bdf;
            expected_axis = axis; calls = 0;
            assert(func_80045020(axis) == moved && calls == count);
            assert(pointer(D_801020B0) == wanted_head && pointer(D_8012C270) == wanted_dest);
        } else {
            head[0] = count ? pointer(nodes) : 0; dest[0] = 0x13579bdf;
            D_8007F848 = (SceneObject *)head; D_8007F84C = (SceneObject *)dest;
            func_80044F68(axis);
            assert(head[0] == wanted_head && dest[0] == wanted_dest && head[3] == first);
        }
        assert(!memcmp(nodes, expected, sizeof(nodes))); cases++;
    }
    printf("bounds: %d membership/flags/backup-link/count cases passed\n", cases);
    return 0;
}
'''

TRANSFORM = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80045808.c"
int main(void) {
    float actual[96], expected[96];
    int seed, count, layout, i, row, source, matrix, output, cases = 0;
    for (seed = 0; seed < 128; seed++) for (count = 0; count <= 8; count++)
    for (layout = 0; layout < 4; layout++) {
        source = 0; matrix = 32;
        output = layout == 0 ? 64 : layout == 1 ? 0 : layout == 2 ? 1 : 32;
        for (i = 0; i < 96; i++) actual[i] = ((seed * (i + 1) + i * 13) % 29 - 14) * 0.125f;
        memcpy(expected, actual, sizeof(actual));
        /* Sequential row writes deliberately model the ROM's alias-visible reloads. */
        for (i = 0; i < count; i++) for (row = 0; row < 3; row++) {
            float a = expected[matrix + row * 4] * expected[source + i * 3];
            float b = expected[matrix + row * 4 + 1] * expected[source + i * 3 + 1];
            float c = expected[matrix + row * 4 + 2] * expected[source + i * 3 + 2];
            expected[output + i * 3 + row] = (a + b) + c;
        }
        func_80045808((RacerVec3 *)(actual + source), actual + matrix, (RacerVec3 *)(actual + output), count);
        assert(!memcmp(actual, expected, sizeof(actual))); cases++;
    }
    func_80045808(0, 0, 0, 0);
    printf("XYZ transform: %d disjoint/overlap cases and zero-count null guard passed\n", cases);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-reference-activation-") as temp:
        for name, content in [
            ("references", REFERENCES), ("activation", ACTIVATION),
            ("bounds", BOUNDS), ("transform", TRANSFORM),
        ]:
            source = Path(temp) / (name + ".c")
            executable = Path(temp) / name
            source.write_text(resolve_includes(content))
            # The list walkers use the shared SceneObject over u32 records
            # (32-bit layout), so those harnesses are built with -m32. They
            # read the key as viewDepth[axis] (two views) and the harness
            # also drives axis 2, so UBSan's array-bounds check is off there.
            subprocess.run([
                "cc", *(["-m32"] if name in ("references", "activation", "bounds") else []),
                "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                "-no-pie", "-fno-strict-aliasing", "-ffp-contract=off",
                "-fsanitize=undefined", "-fno-sanitize-recover=all",
                *(["-fno-sanitize=bounds"] if name in ("activation", "bounds") else []),
                # The list heads are u32 words read as the next field of a
                # SceneObject sentinel; GCC's array-bounds warning sizes the
                # whole record.
                *(["-Wno-array-bounds"] if name == "bounds" else []),
                "-I", str(ROOT), "-I", str(ROOT / "include"),
                str(source), "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
