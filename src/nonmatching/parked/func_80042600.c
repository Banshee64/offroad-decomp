/* Parked non-matching draft (2026-10-12): asm_diff penalty 70.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern float D_8007EE5C[]; /* 257-entry table for [0, 1] */

/* Odd-symmetric table lookup with linear interpolation; x is clamped to
   [-1, 1] and scaled by 256. Returns the interpolated value as an int. */
s32 func_80042600(float x)
{
    float t;
    float whole;
    float v;
    float d;
    float *p;
    s32 i;

    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }
    p = D_8007EE5C;
    t = x * 256.0f;
    i = (s32)t;
    whole = (float)i;
    if (t < 0.0f) {
        p -= i;
        t -= whole;
        v = -p[0];
        d = v + p[-1];
        v -= d * t;
    } else {
        p += i;
        v = p[0];
        t -= whole;
        d = p[1] - v;
        v += d * t;
    }
    return (s32)v;
}
