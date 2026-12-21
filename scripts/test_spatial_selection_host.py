#!/usr/bin/env python3
"""Check matching spatial selection against an independently indexed oracle."""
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
#include "src/c_targets/func_8004904C.c"
TrackSection *D_80103AFC, *D_8015E5CC; /* -m32: 16-byte sections */
static u32 records[5][4];
static s32 stream[40], saved[40];
static const s32 edges[][4] = {
    {0, -2, 0, 2}, {0, 2, 0, -2}, {-2, 0, 2, 0}, {2, 0, -2, 0},
    {-2, -2, 2, 2}, {2, 2, -2, -2}, {0, 0, 0, 0},
    {INT32_MAX, -1, INT32_MIN, 1}
};
static int accepts(const s32 *edge, s32 x, s32 z) {
    float dx = (float)(s32)((u32)x - (u32)edge[0]);
    float dz = (float)(s32)((u32)z - (u32)edge[1]);
    float ex = (float)(s32)((u32)edge[2] - (u32)edge[0]);
    float ez = (float)(s32)((u32)edge[1] - (u32)edge[3]);
    volatile float left = ez * dx;
    volatile float right = ex * dz;
    float result = right + left;
    return result >= 0.0f;
}
int main(void) {
    unsigned n, m, pattern, flags, i, at, cases = 0;
    s32 x, z;
    int expected;
    u32 *selected;
    assert((uintptr_t)stream <= UINT32_MAX);
    D_80103AFC = (TrackSection *)records[0];
    records[2][3] = (u32)(uintptr_t)stream;
    for (n = 0; n <= 3; n++) for (m = 0; m <= 3; m++)
    for (pattern = 0; pattern < 8; pattern++) for (flags = 0; flags < 4; flags++) {
        memset(stream, 0, sizeof stream);
        at = 0; stream[at++] = n;
        for (i = 0; i < n; i++) { memcpy(&stream[at], edges[(pattern + i) % 8], 16); at += 4; }
        stream[at++] = m;
        for (i = 0; i < m; i++) { memcpy(&stream[at], edges[(pattern + i + 3) % 8], 16); at += 4; }
        stream[at] = 0x1234;
        memcpy(saved, stream, sizeof stream);
        records[2][0] = (flags & 1) | ((flags & 2) ? 0x80000000U : 0);
        for (x = -3; x <= 3; x++) for (z = -3; z <= 3; z++) {
            expected = 0;
            for (i = 0; i < n; i++) if (accepts(edges[(pattern + i) % 8], x, z)) { expected = 1; break; }
            if (!expected) for (i = 0; i < m; i++)
                if (accepts(edges[(pattern + i + 3) % 8], x, z)) { expected = -1; break; }
            selected = records[2];
            if (expected == 1) selected = (flags & 2) ? records[0] : records[3];
            if (expected == -1) selected = (flags & 1) ? records[0] : records[1];
            D_8015E5CC = 0;
            assert(func_8004904C((TrackSection *)records[2], x, z) == expected);
            assert(D_8015E5CC == (TrackSection *)selected);
            assert(memcmp(saved, stream, sizeof stream) == 0);
            cases++;
        }
    }
    stream[0] = -1; stream[1] = 0;
    assert(func_8004904C((TrackSection *)records[2], 0, 0) == 0 && D_8015E5CC == (TrackSection *)records[2]);
    stream[0] = 0; stream[1] = -1;
    assert(func_8004904C((TrackSection *)records[2], 0, 0) == 0 && D_8015E5CC == (TrackSection *)records[2]);
    printf("spatial selection: %u oracle cases plus negative-count guards passed\n", cases);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-spatial-") as temp:
        source = Path(temp) / "test.c"
        output = Path(temp) / "test"
        source.write_text(resolve_includes(HARNESS))
        subprocess.run([
            "cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror", "-no-pie",
            # Retail subtracts edge coordinates with subu, which wraps; the
            # source uses plain s32 subtraction, so give C the same semantics.
            "-ffp-contract=off", "-fwrapv", "-fsanitize=undefined", "-fno-sanitize-recover=all",
            "-I", str(ROOT), "-I", str(ROOT / "include"), str(source), "-o", str(output),
        ], check=True)
        subprocess.run([str(output)], check=True)


if __name__ == "__main__":
    main()
