#!/usr/bin/env python3
"""Boundary tests for the byte-matched descriptor setup and state reset."""
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_80048430.c"
#include "src/c_targets/func_800487FC.c"

s32 D_80082788[2], D_800827AC[2];
TrackDesc *D_8006E124[2]; /* -m32: the descriptor's sheet pointer is a word */
u32 D_801001D8, D_80090430, D_8012C200;
TrackSection *D_80103AFC; /* -m32: a word */
s32 D_8006DA10;
s32 D_801067A4;
s32 D_80105978[16];
u32 D_80103AAC[16];
u32 D_80096338;
s32 D_800907EC;
ObjBehaviorEntry *D_80094B54; /* -m32: a word */
s32 D_80102058, D_800903E4, D_8012C250, D_8010205C, D_80094A68;
s32 D_800D52D4, D_8012C348, D_80096A8C;
TrackPath **D_80103BB0; /* -m32: a word */
s32 D_801001AC[4], D_801001BC[4], D_8010389C[4], D_8012C368[4];
u32 D_800CF60C[4];
TrackSection *D_80103AD8[4], *D_8009713C[4], *D_80096A48[4]; /* -m32: words */
s32 D_80102320[2];
s32 D_801021C4, D_80102284;
s32 D_800969B0;
u32 *D_80102060;
u32 D_80101F90[16], D_800D5520[16];
Camera *D_80100100;

static u32 description[40], asset_ids[16];
static u8 view[80];
static u32 loaded[16], resource_calls[2];
static unsigned loads, resources, completions, reset_step;
static s32 chosen;
#define SENTINEL 0xa5a5a5a5U
s32 func_8004DFE8(u32 id, u32 mode) {
    assert(mode == 0 && resources < 2 && loads == 0);
    resource_calls[resources++] = id;
    return 0;
}
u32 func_80040DE8(SheetDesc *sheet, u32 *destination) {
    u32 id = (u32)(uintptr_t)sheet;
    assert(destination == &D_801001D8 && loads < 16);
    assert(resources == (D_80082788[chosen] == -1 ? 1U : 2U));
    loaded[loads++] = id;
    return id ^ 0x13579bdf;
}
void func_8003CD20(u32 selection) {
    assert(selection == (u32)chosen);
    assert(D_80102060 == description + 18);
    completions++;
}
void func_80004160(void) { assert(reset_step++ == 0); }
void func_800440E8(u32 a, u32 b) {
    assert(reset_step++ == 1 && a == 0xa00 && b == 0xa00);
}
void func_80044300(void) { assert(reset_step++ == 2); }
void func_800489A8(void) { assert(reset_step++ == 3); }
void func_80042BD8(s32 *a, float *b, MtxF34 *c) {
    assert(reset_step++ == 4 && (u8 *)a == view && (u8 *)b == view + 60 && (u8 *)c == view + 12);
}
void func_80049210(u32 *value) {
    assert(reset_step++ == 5 && (u32)(uintptr_t)value == D_80096338);
    assert(D_801001AC[0] == 0 && D_801001BC[1] == 0);
}
void func_800489CC(void) { assert(reset_step++ == 6); }
s32 func_80045020(s32 axis) {
    assert(reset_step++ == 7 && axis == 0);
    return (s32)0x87654321;
}
void func_80044C14(s32 value, s32 axis) {
    assert(reset_step++ == 8 && (u32)value == 0x87654321 && axis == 0);
}
void func_80045124(s32 axis) { assert(reset_step++ == 9 && axis == 0); }

static void fill_tables(void) {
    void *tables[] = {D_801001AC, D_801001BC, D_800CF60C, D_8010389C,
                    D_8012C368, D_80103AD8, D_8009713C, D_80096A48};
    unsigned i;
    for (i = 0; i < 8; i++) memset(tables[i], 0xa5, 4 * sizeof(u32));
    memset(D_80103AAC, 0xa5, sizeof D_80103AAC);
    memset(D_80105978, 0xa5, sizeof D_80105978);
    memset(D_80101F90, 0xa5, sizeof D_80101F90);
    memset(D_800D5520, 0xa5, sizeof D_800D5520);
}
static void check_pairs(u32 slot, u32 base) {
    unsigned i;
    u32 address = base + (slot << 4);
    for (i = 0; i < 4; i++) {
        assert((u32)D_801001AC[i] == (i < 2 ? 0 : SENTINEL));
        assert((u32)D_801001BC[i] == (i < 2 ? 0 : SENTINEL));
        assert(D_800CF60C[i] == (i < 2 ? slot : SENTINEL));
        assert((u32)D_8010389C[i] == (i < 2 ? slot : SENTINEL));
        assert((u32)D_8012C368[i] == (i < 2 ? slot : SENTINEL));
        assert((u32)(uintptr_t)D_80103AD8[i] == (i < 2 ? address : SENTINEL));
        assert((u32)(uintptr_t)D_8009713C[i] == (i < 2 ? address : SENTINEL));
        assert((u32)(uintptr_t)D_80096A48[i] == (i < 2 ? address : SENTINEL));
    }
}
static s32 half_floor(s32 value) {
    return value / 2 - (value < 0 && value % 2 != 0);
}
int main(void) {
    s32 limits[] = {-32, -1, 0, 1, 31, 32, 63, 64, 255};
    s32 sizes[] = {-101, -2, -1, 0, 1, 2, 101};
    unsigned a, b, n, si, k, at, x, cases = 0;
    s32 copies, shared_count, slot;
    assert((uintptr_t)asset_ids <= UINT32_MAX);
    D_8006E124[0] = D_8006E124[1] = (TrackDesc *)description;
    D_80100100 = (Camera *)view;
    for (chosen = 0; chosen < 2; chosen++)
    for (a = 0; a < 4; a++) for (b = 0; b < 4; b++)
    for (n = 0; n < sizeof(limits) / sizeof(limits[0]); n++)
    for (si = 0; si < sizeof(sizes) / sizeof(sizes[0]); si++) {
        fill_tables();
        for (k = 0; k < 40; k++) description[k] = 0x1000 + k;
        description[1] = (u32)(uintptr_t)asset_ids;
        description[3] = 0xfffffff0U;
        copies = (s32)(n % 5) - 1;
        shared_count = (s32)(n % 4) - 1;
        description[6] = copies;
        description[8] = sizes[si];
        description[11] = si;
        description[17] = limits[n];
        D_8006DA10 = shared_count;
        D_801067A4 = (s32)0x81234560;
        D_80082788[chosen] = chosen ? 0x100 : -1;
        D_800827AC[chosen] = 0x200 + chosen;
        at = 0;
        asset_ids[at++] = a;
        for (k = 0; k < a; k++) asset_ids[at++] = 0x400 + k;
        asset_ids[at++] = b;
        for (k = 0; k < b; k++) asset_ids[at++] = 0x500 + k;
        loads = resources = completions = 0;
        D_80090430 = SENTINEL;
        func_80048430(chosen);
        assert(completions == 1 && loads == a + b);
        assert(resources == (chosen ? 2U : 1U));
        if (chosen) assert(resource_calls[0] == 0x100);
        assert(resource_calls[resources - 1] == (u32)(0x200 + chosen));
        for (k = 0; k < a; k++) assert(loaded[k] == 0x400 + k);
        for (k = 0; k < b; k++) assert(loaded[a + k] == 0x500 + k);
        assert(D_80090430 == (loads ? (loaded[loads - 1] ^ 0x13579bdf) : SENTINEL));
        assert(D_8012C200 == description[2] && (u32)(uintptr_t)D_80103AFC == description[3]);
        assert(D_80096338 == description[4] && (u32)(uintptr_t)D_80094B54 == description[5]);
        assert(D_80102058 == copies && (u32)D_800907EC == description[7]);
        assert(D_800903E4 == sizes[si] && D_8012C250 == -sizes[si]);
        assert(D_8010205C == half_floor(sizes[si]));
        assert(D_80094A68 == half_floor(-sizes[si]));
        assert((u32)D_800D52D4 == description[9] && (u32)(uintptr_t)D_80103BB0 == description[10]);
        assert((u32)D_8012C348 == description[11] && (u32)D_80096A8C == description[12]);
        assert((u32)D_80102320[0] == description[13] && (u32)D_80102320[1] == description[14]);
        assert((u32)D_801021C4 == description[15] && (u32)D_80102284 == description[16]);
        assert(D_800969B0 == limits[n]);
        check_pairs(description[11], description[3]);
        for (k = 0; k < 16; k++) {
            x = (s32)k < shared_count ? (u32)D_801067A4 : SENTINEL;
            assert(D_80103AAC[k] == x && (u32)D_80105978[k] == x);
            assert(D_80101F90[k] == (limits[n] > 0 && k < (u32)limits[n] / 32 ? 0 : SENTINEL));
            assert(D_800D5520[k] == ((s32)k < copies ? description[18 + k] : SENTINEL));
        }
        cases++;
    }
    for (n = 0; n < sizeof(limits) / sizeof(limits[0]); n++)
    for (copies = -2; copies <= 8; copies++) for (slot = -2; slot <= 3; slot++) {
        fill_tables();
        D_800969B0 = limits[n];
        D_80102058 = copies;
        D_80102060 = description + 18;
        description[3] = 0xfffffff0U;
        reset_step = 0;
        func_800487FC((TrackDesc *)description, slot);
        assert(reset_step == 10 && (u32)(uintptr_t)D_80103AFC == description[3]);
        check_pairs((u32)slot, description[3]);
        for (k = 0; k < 16; k++) {
            assert(D_80101F90[k] == (limits[n] > 0 && k < (u32)limits[n] / 32 ? 0 : SENTINEL));
            assert(D_800D5520[k] == ((s32)k <= copies ? description[18 + k] : SENTINEL));
        }
        cases++;
    }
    printf("descriptor setup/reset: %u cases passed\n", cases);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-descriptor-") as temp:
        source = Path(temp) / "test.c"
        executable = Path(temp) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run([
            "cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
            "-no-pie", "-fsanitize=undefined", "-fno-sanitize-recover=all",
            "-I", str(ROOT), "-I", str(ROOT / "include"),
            str(source), "-o", str(executable),
        ], check=True)
        subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
