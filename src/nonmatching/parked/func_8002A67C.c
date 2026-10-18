/* Parked non-matching draft (2026-10-12): asm_diff penalty 4370, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;

/* Advance along the point list in context word 7 (count in word 8, current
   index in word 9, time in word 6) and place the context object between
   points index and index + 1. Returns how far past the last segment it is. */
s32 func_8002A67C(s32 period, float rate)
{
    u32 *context = D_80106000;
    s32 time;
    s32 index;
    float t;
    float *p;
    s32 over;

    context[6] += D_800969AC;
    time = context[6];
    index = context[9];
    while ((time -= period) >= 0) {
        context[6] = time;
        index++;
    }
    if (index > (s32)context[8] - 2) {
        index = context[8] - 2;
    }
    context[9] = index;
    p = (float *)context[7] + index * 3;
    t = rate * (float)(s32)context[6];
    ((float *)context[5])[12] = p[0] + (p[3] - p[0]) * t;
    ((float *)context[5])[14] = p[2] + (p[5] - p[2]) * t;
    ((float *)context[5])[13] = p[1] + (p[4] - p[1]) * t;
    over = context[9] - context[8] + 2;
    return over < 0 ? 0 : over;
}
