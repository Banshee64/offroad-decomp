#!/usr/bin/env python3
"""Check frustum projection geometry and the real fixed-matrix conversion path."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include <math.h>
#include <string.h>
#include "offroad_types.h"
extern void func_8005D1A0(float [4][4], float, float, float, float, float, float, float);
extern void func_8005D2D0(u32 *, float, float, float, float, float, float, float);

static void close_to(double actual, double expected) {
    assert(fabs(actual - expected) < 0.00001 * (1.0 + fabs(expected)));
}

int main(void) {
    const float bounds[][6] = {
        {-1, 1, -1, 1, 1, 9},
        {-2, 6, -3, 1, 2, 18},
        {-0.25f, 0.5f, -0.125f, 0.375f, 0.5f, 32},
        {-8, 4, -2, 6, 4, 100}
    };
    const float scales[] = {1, 0.5f, 2, 0, -1};
    struct { u32 before; float m[4][4]; u32 after; } out;
    struct { u32 before, m[16], after; } packed;
    unsigned int b, s;
    int i, j;
    for (b = 0; b < sizeof(bounds)/sizeof(bounds[0]); b++) {
        const float *v = bounds[b];
        for (s = 0; s < sizeof(scales)/sizeof(scales[0]); s++) {
            double oracle[4][4] = {{0}};
            u32 fixed[16], expected[16];
            float k = scales[s];
            oracle[0][0] = 2.0*v[4]/(v[1]-v[0]);
            oracle[1][1] = 2.0*v[4]/(v[3]-v[2]);
            oracle[2][0] = (double)(v[1]+v[0])/(v[1]-v[0]);
            oracle[2][1] = (double)(v[3]+v[2])/(v[3]-v[2]);
            oracle[2][2] = -(double)(v[5]+v[4])/(v[5]-v[4]);
            oracle[2][3] = -1;
            oracle[3][2] = -2.0*v[5]*v[4]/(v[5]-v[4]);
            out.before = packed.before = 0x12345678;
            out.after = packed.after = 0xabcdef01;
            memset(out.m, 0xa5, sizeof(out.m));
            memset(packed.m, 0xa5, sizeof(packed.m));
            func_8005D1A0(out.m, v[0], v[1], v[2], v[3], v[4], v[5], k);
            for (i = 0; i < 4; i++)
                for (j = 0; j < 4; j++) {
                    close_to(out.m[i][j], oracle[i][j] * k);
                    fixed[i*4+j] = (u32)(s32)(out.m[i][j] * 65536.0f);
                }
            /* Geometric oracle: near-plane corners map to +/-1 in X/Y;
             * the near and far planes map to -1 and +1 in depth. */
            if (k != 0) {
                close_to((v[0]*out.m[0][0]-v[4]*out.m[2][0])/(v[4]*k), -1);
                close_to((v[1]*out.m[0][0]-v[4]*out.m[2][0])/(v[4]*k), 1);
                close_to((v[2]*out.m[1][1]-v[4]*out.m[2][1])/(v[4]*k), -1);
                close_to((v[3]*out.m[1][1]-v[4]*out.m[2][1])/(v[4]*k), 1);
                close_to((-v[4]*out.m[2][2]+out.m[3][2])/(v[4]*k), -1);
                close_to((-v[5]*out.m[2][2]+out.m[3][2])/(v[5]*k), 1);
            }
            for (i = 0; i < 8; i++) {
                expected[i] = (fixed[2*i] & 0xffff0000u) | (fixed[2*i+1] >> 16);
                expected[i+8] = (fixed[2*i] << 16) | (fixed[2*i+1] & 0xffffu);
            }
            func_8005D2D0(packed.m, v[0], v[1], v[2], v[3], v[4], v[5], k);
            assert(memcmp(packed.m, expected, sizeof(expected)) == 0);
            assert(out.before == 0x12345678 && out.after == 0xabcdef01);
            assert(packed.before == 0x12345678 && packed.after == 0xabcdef01);
        }
    }
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-frustum-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(HARNESS)
        for optimization in ("-O0", "-O2"):
            subprocess.run([
                "cc", "-std=c99", "-fgnu89-inline", optimization,
                "-fsanitize=undefined", "-fno-sanitize-recover=all",
                "-I", str(ROOT / "include"), str(source),
                *[str(function_source(name)) for name in
                  ("func_8005D1A0", "func_8005D420", "func_8005D560")],
                "-lm", "-o", str(binary)
            ], check=True)
            subprocess.run([str(binary)], check=True)
    print("Frustum matrices: 20 cases passed at O0/O2 with UBSan; geometry, packing and guards")


if __name__ == "__main__":
    main()
