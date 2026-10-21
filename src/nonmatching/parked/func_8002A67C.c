/* Parked non-matching draft (2026-10-12): asm_diff penalty 4370, size differs.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known.
 * 2026-10-22 (pass 28): kscore 54 -> 30 of 67.
 * - The time loop is entered by a jump to its bottom test (retail j + bgezl);
 *   a plain while loop gets its exit test duplicated by jump.c
 *   (duplicate_loop_exit_test), so the draft enters a do-while with goto.
 *   time = context[6] + D_800969AC; context[6] = time; gives retail's v1.
 * - The three results are computed before one context[5] load and the three
 *   stores (stores through context[5] directly reload it each time).
 * - b is set up before a (b = base; b += 3; a = base), as in sibling
 *   8002A788: computing a first lets CSE express b as a + 12.
 * Left: retail increments each pointer once and reads the sums at -4/0/4;
 *   here a's later increments stay (sums at -12/-8/-4), and the sub/mul
 *   operand registers differ. */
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
    float *a;
    float *b;
    float dx;
    float dy;
    float dz;
    float x;
    float y;
    float z;
    float *obj;
    s32 over;

    time = context[6] + D_800969AC;
    context[6] = time;
    index = context[9];
    goto next;
    do {
        context[6] = time;
        index++;
    next:;
    } while ((time -= period) >= 0);
    if (index > (s32)context[8] - 2) {
        index = context[8] - 2;
    }
    context[9] = index;
    rate *= (float)(s32)context[6];
    b = (float *)context[7] + index * 3;
    b += 3;
    a = (float *)context[7] + index * 3;
    dx = *b++ - *a++;
    dx *= rate;
    dy = *b++ - *a++;
    dy *= rate;
    dz = *b++ - *a++;
    dz *= rate;
    dx += a[-3];
    dy += a[-2];
    dz += a[-1];
    obj = (float *)context[5];
    obj[12] = dx;
    obj[13] = dy;
    obj[14] = dz;
    over = context[9] - context[8] + 2;
    return over < 0 ? 0 : over;
}
