/* Parked non-matching draft (2026-10-12): asm_diff penalty 120.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80096990;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003E5CC(float, float, s32 *, s32, s32 *);
extern void func_8003E69C(float, float, s32 *, s32, s32 *, s32);

void func_8003E550(float x, float y, s32 *record, s32 d)
{
    s32 flag = record[0];

    D_80096990 = d;
    D_8010337C = x;
    D_80097158 = y;
    if (flag & 1) {
        x = ((float *)record)[5] - x;
        y = ((float *)record)[7] - y;
        func_8003E69C(x, y, record, d, record, record[1]);
    } else {
        func_8003E5CC(x, y, record, d, record);
    }
}
