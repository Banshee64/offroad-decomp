#!/usr/bin/env python3
"""Synthetic-data oracles for the matched activation variant and release chain."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
ACTIVATION = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80045650.c"
u32 D_800970B0[24] /* sentinel sized as a SceneObject */, D_8007F994 = 0x80, D_8007F95C = 0x20, D_8007F964 = 0x40;
static u32 record[24], expected[24];
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
int main(void) {
    u32 (*pool)[24], saved[2][24], options[4];
    int r0, r1, active, managed, selected_flag, order, axis, initial, a, b, selected, i;
    int cases = 0, self_links = 0, self;
    pool = mmap((void *)0x93000000UL, 4096, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(pool != MAP_FAILED && (uintptr_t)pool == 0x93000000UL);
    options[0] = 0; options[1] = 11; options[2] = pointer(pool[0]); options[3] = pointer(pool[1]);
    for (r0 = 0; r0 < 4; r0++) for (r1 = 0; r1 < 4; r1++)
    for (active = 0; active < 4; active++) for (managed = 0; managed < 2; managed++)
    for (selected_flag = 0; selected_flag < 2; selected_flag++)
    for (order = -1; order <= 1; order++) for (axis = 0; axis < 3; axis++)
    for (initial = 0; initial < 2; initial++) {
        memset(record, 0, sizeof(record)); memset(pool, 0, 2 * sizeof(*pool));
        for (i = 0; i < 2; i++) {
            pool[i][0] = 0x12345678 + i;
            pool[i][5] = (active & (1 << i)) ? D_8007F95C : 0;
            pool[i][6] = ((u32)(i + 4) << 16) | 0x8000;
            pool[i][10 + axis] = i ? (u32)order : 0;
        }
        memcpy(saved, pool, sizeof(saved));
        record[0] = 0x87654321; record[2] = options[r0]; record[4] = options[r1];
        record[5] = (initial ? 0x20 : 0) | (managed ? 0x40 : 0) | (selected_flag ? 0x80 : 0);
        memcpy(expected, record, sizeof(record)); D_800970B0[1] = pointer(record);
        a = r0 >= 2 && (active & (1 << (r0 - 2)));
        b = r1 >= 2 && (active & (1 << (r1 - 2)));
        selected = -1; self = 0;
        if (selected_flag) {
            if (managed && r0 >= 2 && !a) expected[2] = r0 + 2;
            if (managed && r1 >= 2 && !b) expected[4] = r1 + 2;
            if (a && b) {
                selected = r0 - 2;
                if ((s32)pool[r1 - 2][10 + axis] < (s32)pool[r0 - 2][10 + axis]) {
                    expected[2] = options[r1]; expected[4] = options[r0]; self = 1;
                }
            } else if (a) selected = r0 - 2;
            else if (b) selected = r1 - 2;
            if (selected < 0) expected[5] &= ~D_8007F95C;
            else {
                expected[5] |= D_8007F95C;
                if (self) { expected[0] = pointer(record); self_links++; }
                else { expected[0] = pool[selected][0]; saved[selected][0] = pointer(record); }
            }
        }
        func_80045650(axis);
        assert(!memcmp(record, expected, sizeof(record)));
        assert(!memcmp(pool, saved, sizeof(saved))); cases++;
    }
    D_800970B0[1] = 0; func_80045650(-1);
    assert(self_links > 0 && !munmap(pool, 4096));
    printf("activation variant: %d cases, including %d retail self-links, passed\n", cases, self_links);
    return 0;
}
'''

SCANNERS = r'''
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004C83C.c"
#include "src/c_targets/func_8004CB80.c"
#include "src/c_targets/func_8004C954.c"
SceneObject *D_8007F848, *D_8007F84C, *D_8007F834; /* typed sentinels and free list (-m32) */
s32 *D_80082784;
u32 D_8007F964 = 0x40, D_8007F970 = 4, D_8007F96C = 8, D_8007F95C = 0x20;
static u32 nodes[6][24], expected[6][24], head[4], expected_head[4], counters[256], wanted_counters[256];
static int actual_events[32], wanted_events[32], actual_n, wanted_n, mutation;
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
static u32 mutate(u32 flags, int event) {
    if (event == 1) {
        if (mutation == 1) flags ^= 8 | 0x300;
        if (mutation == 2) flags ^= 0x20 | 0x40;
    }
    if (event == 2 && mutation == 3) flags ^= 0x300 | 0x20;
    if (event == 3) flags ^= 0x40000000;
    return flags;
}
static void callback(u32 *record, int event) {
    int i;
    for (i = 0; i < 6 && record != nodes[i]; i++) {}
    assert(i < 6 && actual_n < 32);
    actual_events[actual_n++] = i * 4 + event;
    record[5] = mutate(record[5], event);
    if (mutation == 4 && event == 1) D_8007F834 = (SceneObject *)(uintptr_t)(0xabc00000U + (u32)i);
}
AnimState *func_80004278(SceneObject *record) { callback((u32 *)record, 1); return 0; }
void func_800284F0(SceneObject *record) { callback((u32 *)record, 2); }
void func_8004CC7C(ObjDListNode *record) { callback((u32 *)record, 3); }
int main(void) {
    u32 (*refs)[24], values[4], id, mask, wanted_free;
    int mode, seed, count, i, j, link, previous, cases = 0;
    refs = mmap((void *)0x94000000UL, 4096, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    assert(refs != MAP_FAILED && (uintptr_t)refs == 0x94000000UL);
    refs[0][6] = 0x12348000; refs[1][6] = 0xabcd8000;
    values[0] = 0; values[1] = 123; values[2] = pointer(refs[0]); values[3] = pointer(refs[1]);
    D_8007F848 = D_8007F84C = (SceneObject *)head; D_80082784 = (s32 *)counters;
    for (mode = 0; mode < 3; mode++) for (seed = 0; seed < 256; seed++)
    for (count = 0; count <= 6; count++) for (mutation = 0; mutation < 5; mutation++) {
        memset(nodes, 0, sizeof(nodes)); memset(head, 0, sizeof(head));
        link = mode == 2 ? 1 : 0;
        mask = (seed & 1) ? 0x00ff8000 : 0;
        id = mask ? (((u32)(seed % 3) << 16) | 0x8000) : 0;
        if ((seed & 31) == 31) id |= 1; /* IDs are compared literally, not masked first. */
        for (i = 0; i < count; i++) {
            nodes[i][0] = 0x77777777; nodes[i][1] = 0x88888888;
            nodes[i][link] = i + 1 < count ? pointer(nodes[i + 1]) : 0;
            nodes[i][3] = 0x99999999;
            nodes[i][2] = values[(seed + i) % 4]; nodes[i][4] = values[(seed / 4 + i) % 4];
            nodes[i][5] = ((seed + i * 13) & 0x7f) | (((seed + i) & 3) << 8) | ((seed & 2) ? 0x1000 : 0);
            nodes[i][6] = ((u32)(i % 3) << 16) | 0x8000 | ((u32)(seed & 0xf0) << 24);
        }
        head[link] = count ? pointer(nodes) : 0; head[3] = 0x55555555;
        memcpy(expected, nodes, sizeof(nodes)); memcpy(expected_head, head, sizeof(head));
        for (i = 0; i < 256; i++) counters[i] = wanted_counters[i] = (seed + i) % 3;
        wanted_free = 0x12345678; D_8007F834 = (SceneObject *)(uintptr_t)wanted_free; previous = -1; actual_n = wanted_n = 0;
        for (i = 0; i < count; i++) {
            u32 *p = expected[i];
            if ((p[6] & mask) != id) { previous = i; continue; }
            if (p[5] & D_8007F964) {
                if (mode == 2) {
                    p[5] &= ~D_8007F95C;
                    for (j = 2; j <= 4; j += 2) {
                        if (p[j] == values[2]) p[j] = 0x1234;
                        else if (p[j] == values[3]) p[j] = 0xabcd;
                    }
                }
                previous = i; continue;
            }
            if (mode == 2 && (p[5] & 0x1000)) wanted_counters[(p[6] >> 16) & 255]--;
            for (j = 1; j <= (mode == 2 ? 2 : 3); j++) {
                u32 flag = j == 1 ? D_8007F970 : j == 2 ? D_8007F96C : 0x300;
                if (!(p[5] & flag)) continue;
                wanted_events[wanted_n++] = i * 4 + j;
                p[5] = mutate(p[5], j);
                if (mutation == 4 && j == 1) wanted_free = 0xabc00000U + (u32)i;
            }
            if (mode != 1) p[5] &= ~D_8007F95C;
            if (previous < 0) {
                expected_head[link] = p[link];
                if (mode == 0) expected_head[3] = p[link];
            } else {
                expected[previous][link] = p[link];
                if (mode == 0) expected[previous][3] = p[link];
            }
            p[0] = wanted_free; wanted_free = pointer(nodes[i]);
        }
        if (mode == 0) func_8004C83C(id, mask);
        else if (mode == 1) func_8004CB80(id, mask);
        else func_8004C954((SceneObject *)head, id, mask);
        assert(!memcmp(nodes, expected, sizeof(nodes)));
        assert(!memcmp(head, expected_head, sizeof(head)));
        assert(!memcmp(counters, wanted_counters, sizeof(counters)));
        assert(pointer(D_8007F834) == wanted_free && actual_n == wanted_n);
        assert(!memcmp(actual_events, wanted_events, actual_n * sizeof(int))); cases++;
    }
    assert(!munmap(refs, 4096));
    printf("cleanup scanners: %d cases of links, retained references, callbacks and counters passed\n", cases);
    return 0;
}
'''

DISPATCH = r'''
#include <assert.h>
#include <stdio.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8004C7E4.c"
#include "src/c_targets/func_8004CB28.c"
#include "src/c_targets/func_8004CAC8.c"
#include "src/c_targets/func_8004CAF8.c"
SceneObject *D_8007F868, *D_8007F86C, *D_8007F870, *D_8007F864;
#define HEAD(i) ((SceneObject *)heads[i])
static u32 heads[5][4], wanted_id, wanted_mask;
static int stage, direct;
void func_8004C954(SceneObject *head, u32 id, u32 mask) {
    assert(id == wanted_id && mask == wanted_mask);
    if (direct) { assert(head == HEAD(4)); stage++; return; }
    assert(stage < 3 && head == HEAD(stage));
    if (stage == 0) D_8007F86C = HEAD(1);
    if (stage == 1) D_8007F870 = HEAD(2);
    stage++;
}
void func_8004CB80(u32 id, u32 mask) { assert(stage == 3 && id == wanted_id && mask == wanted_mask); stage++; }
void func_8004C83C(u32 id, u32 mask) { assert(stage == 4 && id == wanted_id && mask == wanted_mask); stage++; }
int main(void) {
    unsigned seed;
    for (seed = 0; seed < 256; seed++) {
        wanted_id = seed * 0x1020304U; wanted_mask = ~wanted_id;
        D_8007F868 = HEAD(0); D_8007F86C = HEAD(3); D_8007F870 = HEAD(3);
        direct = stage = 0; func_8004C7E4(wanted_id, wanted_mask); assert(stage == 5);
        direct = 1; stage = 0; D_8007F864 = HEAD(4);
        func_8004CAF8(wanted_id, wanted_mask); assert(stage == 1);
    }
    puts("cleanup dispatch: 512 ordered-call and dynamic-list-head cases passed");
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-release-chain-") as temp:
        for name, content in [("activation", ACTIVATION), ("scanners", SCANNERS), ("dispatch", DISPATCH)]:
            source = Path(temp) / (name + ".c")
            executable = Path(temp) / name
            source.write_text(resolve_includes(content))
            subprocess.run([
                # activation walks the shared SceneObject (32-bit layout) and
                # reads viewDepth[axis] with the harness's axis 2 as well, so
                # UBSan's array-bounds check is off for it.
                "cc", *(["-m32"] if name in ("scanners", "activation") else []), "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                "-no-pie", "-fno-strict-aliasing", "-fsanitize=undefined", "-fno-sanitize-recover=all",
                *(["-fno-sanitize=bounds"] if name == "activation" else []),
                "-I", str(ROOT), "-I", str(ROOT / "include"),
                str(source), "-o", str(executable),
            ], check=True)
            subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
