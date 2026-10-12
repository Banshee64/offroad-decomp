/* Parked non-matching draft (2026-10-12): asm_diff penalty 268.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800969AC;
extern void func_80043FBC(s32, s32);
extern s32 func_800323F4(s32);
extern void func_8002AADC(u32 *);

/* Wait until func_800323F4(object word 8 - n * 32) succeeds, then each frame
   move the object by the velocity in context words 8..10 until the 40000
   countdown in word 6 (decreasing by elapsed * rate) runs out; release it. */
void func_800296DC(u32 *object, u32 *context, s32 n, float unused_a, float unused_b, float rate)
{
    s32 elapsed;
    float step;
    float next;
    s32 left;

    context[7] = n << 5;
    context[6] = 40000;
    do {
        func_80043FBC(0, 1);
    } while (func_800323F4(object[8] - context[7]) == 0);
    for (;;) {
        func_80043FBC(0, 1);
        elapsed = D_800969AC;
        step = elapsed;
        step *= rate;
        left = context[6];
        next = left;
        next -= step;
        if (left < 0) {
            break;
        }
        context[6] = (s32)next;
        step = elapsed;
        ((float *)object)[12] += step * (float)(s32)context[8];
        ((float *)object)[13] += step * (float)(s32)context[9];
        ((float *)object)[14] += step * (float)(s32)context[10];
    }
    func_8002AADC(object);
}
